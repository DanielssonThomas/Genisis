# Shipping builds do not normally emit logs. Require receipts from the same
# gameplay assertions. Keep each launch under a unique, disposable user root.
param([Parameter(Mandatory)][string]$Game,
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Label)
$ErrorActionPreference='Stop'
$root=(Get-Location).Path
$folder="$root/Saved/Validation/$Label"
if(!(Test-Path "$root/Genisis.uproject") -or (Test-Path $folder)){throw 'Launch from the project root with a fresh label'}
if(@(Get-ChildItem "$root/Intermediate/Legacy" -Filter '*.txt').Count -lt 18){throw 'Run the full portable suite first'}
foreach($mode in 'Storage','WorldLibrary','Tick','Observer'){
    $profile="$folder/$mode"
    New-Item -ItemType Directory -Path $profile | Out-Null
    $argsList=@('-OfflineLock','-NoVSync','-NoSound','-NoSplash','-NoAnalytics','-unattended','-windowed',
        '-ForceRes','-ResX=1920','-ResY=1080',("-"+$mode+"Check"),"-UserDir=`"$profile`"","-abslog=`"$profile/run.log`"",
        '-Receipt',"-LegacyProof=`"$root/Intermediate/Legacy`"")
    if($mode -eq 'Tick'){$argsList+='-CheckpointDelay=250'}
    if($mode -eq 'Observer'){$argsList+=@('-RateCheck','-UseFixedTimeStep','-fps=30')}
    $p=Start-Process $Game -ArgumentList $argsList -PassThru -WindowStyle Hidden
    if(!$p.WaitForExit(180000)){
        if(!$p.HasExited){$p.Kill();$p.WaitForExit()}
        throw "$mode timed out"
    }
    $result="$profile/Saved/Acceptance.txt"
    if($p.ExitCode -or !(Test-Path $result)){throw "$mode exit $($p.ExitCode), missing receipt"}
    $actual=@(Get-Content $result)
    $actual
    $expected=if($mode -eq 'Observer'){'Observer,Rate1,Rate5,Rate25,Pause'}else{$mode}
    if(($actual -join ',') -cne $expected){throw "Check $mode in $folder"}
}
Write-Output "PASS $Label storage, legacy recovery, library, queued reload, observer controls, rates and pause"
