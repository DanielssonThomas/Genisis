# Run inside the single heavy-work lock. Use a disposable checkout or fresh package.
param([string]$Game='', [string]$Label='Combined', [string[]]$Checks=@('Storage','WorldLibrary','Decision','Tick','Inspection','Interior','Observer','Desktop','Village'),
    [string]$Engine='')
$ErrorActionPreference='Stop'
. "$PSScriptRoot/UnrealLog.ps1"
$root=(Get-Location).Path
if(!(Test-Path -LiteralPath "$root/Genisis.uproject")){throw 'Launch from the project root'}
$source=!$Game
if($source -and !$Engine){$Engine=(& "$PSScriptRoot/../Engine.ps1")}
if($source){$Game="$Engine/Binaries/Win64/UnrealEditor.exe"}
$folder="$root/Saved/Validation/$Label"
New-Item -ItemType Directory -Force $folder | Out-Null
if(!(Test-Path -LiteralPath $Game)){throw "Game not found at $Game"}
$failures=@()
foreach($mode in $Checks){
    $log="$folder/$mode.log"
    $options=@('-OfflineLock','-NoVSync','-NoSound','-NoSplash','-NoAnalytics','-unattended','-windowed','-ForceRes','-ResX=1920','-ResY=1080',"-${mode}Check","-abslog=`"$log`"")
    if($source){$options=@("`"$root/Genisis.uproject`"",'-game','-NoLiveCoding')+$options}
    if($mode -eq 'Interior'){$options+=@('-UseFixedTimeStep','-fps=30')}
    if($mode -eq 'Tick'){$options+='-CheckpointDelay=250'}
    if($mode -eq 'Observer'){$options+=@('-RateCheck','-UseFixedTimeStep','-fps=30')}
    if($mode -eq 'Storage'){$options+="-LegacyProof=`"$root/Intermediate/Legacy`""}
    $pattern=switch($mode){
        'WorldLibrary' {'Library gate: PASS'}
        'Decision' {'Decision fixtures: PASS'}
        'Village' {'Village gate: disk reload, story, ownership, SOUL validation and design passed'}
        default {"$mode gate: PASS"}
    }
    $start=Get-Date
    Write-Output "Running $Label $mode"
    $p=Start-Process -FilePath $Game -ArgumentList $options -PassThru -WindowStyle Hidden
    if(!$p.WaitForExit(240000)){
        # A timeout must not leave the just-launched test consuming the shared GPU.
        if(!$p.HasExited){$p.Kill();$p.WaitForExit()}
        $failures+="$mode timed out"
        continue
    }
    $ok=$p.ExitCode -eq 0 -and (Test-Path -LiteralPath $log) -and (Get-Item -LiteralPath $log).LastWriteTime -ge $start
    if($ok){
        $failure=Find-UnrealLogError (Get-Content -LiteralPath $log -Raw)
        if($failure){Write-Output $failure}
        Select-String -Path $log -Pattern 'gate: |Decision fixtures: |Failed to find object' | Select-Object -Last 5 -ExpandProperty Line
        $ok= !$failure -and (Select-String -Path $log -Quiet -Pattern $pattern) -and !(Select-String -Path $log -Quiet -Pattern 'gate: FAIL|Failed to compile Material|Failed to find object .*/Game/')
    }
    if($ok -and $mode -eq 'Storage'){
        $ok=@(Select-String 'Migration PASS m.*\.txt ' $log).Count -eq 18
    }
    if($ok -and $mode -eq 'Village'){$ok=Select-String -Quiet 'Village totals: people=30 ' $log}
    if($ok -and $mode -eq 'Observer'){
        $ok=@(Select-String 'Rate key PASS requested=\d+ actual=\d+ advanced=[1-9]\d* calls=0' $log).Count -eq 3 -and (Select-String -Quiet 'Pause key PASS .*calls=0' $log)
    }
    if(!$ok){$failures+="$mode exit $($p.ExitCode) at $log"}
}
if($failures.Count){throw ($failures -join [Environment]::NewLine)}
Write-Output "PASS $Label, $($Checks.Count) offline gates"
