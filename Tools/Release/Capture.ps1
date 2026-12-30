# Run inside the single heavy-work lock. Use the actual binary, not a packaged bootstrap.
param(
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Label,
    [ValidateSet('Early','Building','Town','Day')][string]$Scene='Town',
    [ValidateSet('Close','Village','Overview','Travel')][string]$Camera='Village',
    [ValidateSet(1,5,25)][int]$Rate=1, [ValidateRange(0,3)][int]$Tier=2,
    [ValidateRange(2,7200)][int]$Seconds=30, [ValidateRange(1,120)][int]$Warmup=6,
    [string]$Game='', [switch]$Board, [switch]$Local, [switch]$PaceDialogue, [switch]$Album,
    [string]$Engine=''
)
. "$PSScriptRoot/../Integration/UnrealLog.ps1"
$ErrorActionPreference='Stop'
$root=(Get-Location).Path
if(!(Test-Path -LiteralPath "$root/Genisis.uproject")){throw 'Launch from the project root'}
$source=!$Game
if($source -and !$Engine){$Engine=(& "$PSScriptRoot/../Engine.ps1")}
if($source){$Game="$Engine/Binaries/Win64/UnrealEditor.exe"}
$Game=(Resolve-Path -LiteralPath $Game).Path
$folder="$root/Saved/Release/$Label"
if(Test-Path -LiteralPath $folder){throw "Choose a fresh label. $folder exists"}
New-Item $folder -ItemType Directory | Out-Null
$profilePath="$folder/Profile"
$csv="$folder/frames.csv"
$log="$folder/run.log"
$options=@('-NoVSync','-NoSound','-NoSplash','-NoAnalytics','-unattended','-windowed','-RenderOffscreen',
    '-ForceRes','-ResX=1920','-ResY=1080',"-Fidelity=$Tier","-Route=$Rate",'-FieldTrial',"-Scene=$Scene",
    "-Viewpoint=$Camera","-TrialSeconds=$Seconds","-Warmup=$Warmup","-Samples=`"$csv`"",
    "-UserDir=`"$profilePath`"","-abslog=`"$log`"")
if($source){$options=@("`"$root/Genisis.uproject`"",'-game','-NoLiveCoding')+$options}
if($Local){$options+='-TrialLocal'}else{$options+='-OfflineLock'}
if($PaceDialogue){$options+='-PaceDialogue'}
if($Album){
    if($Local -or $Board -or $PaceDialogue){throw 'Use a separate run for offline stills'}
    $options+=@('-TrialAlbum','-UseFixedTimeStep','-fps=30')
}
$started=[DateTime]::UtcNow
$meta=@{utc=$started.ToString('o');offset=[DateTimeOffset]::Now.Offset.TotalMinutes;game=$Game;arguments=$options;git=(git rev-parse HEAD);dirty=[bool](git status --porcelain)}
if(!$source){
    $build=Join-Path (Split-Path $Game) '../../../../Build.json'
    if(Test-Path -LiteralPath $build){
        $manifest=Get-Content -LiteralPath $build -Raw | ConvertFrom-Json
        $exe=@($manifest.files | Where-Object { (Split-Path $_.path -Leaf) -eq (Split-Path $Game -Leaf) -and $_.path -match 'Binaries' })
        if($exe.Count -ne 1 -or (Get-FileHash $Game -Algorithm SHA256).Hash -ne $exe[0].sha256){throw 'Executable differs from package receipt'}
        $meta.build=$manifest.head
        $meta.sha256=$exe[0].sha256
    }
}
$meta |
    ConvertTo-Json | Set-Content -LiteralPath "$folder/run.json" -Encoding UTF8
$watch=$null
try{
    if($Board){
        $query='--query-gpu=timestamp,index,name,driver_version,memory.used,memory.free,utilization.gpu,temperature.gpu,clocks.gr'
        $watch=Start-Process -FilePath 'nvidia-smi.exe' -WindowStyle Hidden -PassThru -ArgumentList "$query --format=csv,nounits -lms 500" -RedirectStandardOutput "$folder/board.csv"
    }
    $process=Start-Process -FilePath $Game -ArgumentList $options -PassThru -WindowStyle Hidden
    if(!$process.WaitForExit(1000*($Warmup+$Seconds+180))){
        if(!$process.HasExited){$process.Kill();$process.WaitForExit()}
        throw "Timed out running $Label"
    }
    if($process.ExitCode){throw "Game exited with code $($process.ExitCode). Inspect $log"}
}finally{
    if($watch -and !$watch.HasExited){$watch.Kill();$watch.WaitForExit()}
}
if((Test-Path -LiteralPath $log) -and (Find-UnrealLogError (Get-Content -Raw -LiteralPath $log) -AdditionalPattern 'Failed to compile Material|Failed to find object .*/Game/')){
    throw "Runtime failure in $log"
}
if($Album){
    $receipt=Get-Content -LiteralPath "$folder/album.txt" -Raw
    foreach($name in 'Street','Village','Woodland','Valley','Overview','Locator','Boundary'){
        if(!(Test-Path -LiteralPath "$folder/$name.png")){throw "Missing still $name"}
    }
    if($receipt -notmatch "^PASS .+tier=$Tier "){throw "Album failed. $receipt"}
    Write-Output "$Label $receipt"
    return
}
if($Board -and (!(Test-Path -LiteralPath "$folder/board.csv") -or @(Get-Content "$folder/board.csv" -TotalCount 3).Count -lt 3)){
    throw 'Missing NVIDIA board samples'
}
if(!(Test-Path -LiteralPath $csv)){throw "No frame stream in $folder"}
$header=Get-Content -LiteralPath $csv -TotalCount 1
if(!$header.StartsWith('phase,wall_s,world_s,calls,decisions,accepted,requests,errors,speed,frame_ms,game_ms,render_ms,gpu_ms,rss_mib,ram_free_mib,vram_mib,vram_free_mib,sim_ms,visual_ms,actor_ms,loads,')){throw "Missing simulation, thread or memory measurements in $csv"}
$final=Get-Content -LiteralPath $csv -Tail 1 | ConvertFrom-Csv -Header ($header -split ',')
if($final.phase -ne 'sample' -or [int]$final.speed -ne $Rate -or [double]$final.wall_s -lt ($Seconds+$Warmup-.01) -or
   [int]$final.width -ne 1920 -or [int]$final.height -ne 1080 -or [int]$final.tier -ne $Tier -or
   [int]$final.people -ne $(if($Scene -eq 'Early'){8}else{30}) -or [bool][int]$final.requests -ne [bool]$Local){
    throw "Incomplete sample, invalid display or model mismatch. Inspect $csv"
}
Write-Output "PASS $Label $Scene $Camera $Rate x tier $Tier, $($final.wall_s)s, $($final.calls) steps, world t=$($final.world_s), $($final.requests) requests"
