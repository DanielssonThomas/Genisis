param([ValidateSet("before","after","matrix","extra","localtest","recheck")][string]$Mode="matrix",[int]$First=1)
$ErrorActionPreference="Stop"
$root=Split-Path $PSScriptRoot
$exe="$root/Saved/Package/Windows/Genisis/Binaries/Win64/Genisis.exe"
$dir="$root/Saved/Routes"
New-Item $dir -ItemType Directory -Force | Out-Null
function Measure-Clearing([string]$name,[int]$rate,[string]$flags) {
    $out="$dir/$name"
    $options="-windowed -ResX=1920 -ResY=1080 -ForceRes -NoVSync -NoSound -NoAnalytics -unattended -NoSplash -Route=$rate -Samples=`"$out.csv`" -abslog=`"$out.log`" $flags"
    Write-Output "$(Get-Date -Format o) $name"
    $start=[DateTime]::UtcNow
    $run=Start-Process $exe -ArgumentList $options -WindowStyle Hidden -PassThru
    $samples=@()
    while(!$run.WaitForExit(1000)){
        $memory=nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits -i 0
        $samples+="$([int]$memory)"
        if(((Get-Date)-$run.StartTime).TotalSeconds -gt 330){throw "Route timeout $name"}
    }
    $samples | Set-Content "$out.vram"
    if($run.ExitCode -or !(Test-Path "$out.csv") -or (Get-Item "$out.csv").LastWriteTimeUtc -lt $start -or
       !(Select-String 'Route 1920x1080 scale=100 vsync=0 shadows=1' "$out.log")){
        throw "Check $out.log"
    }
}
switch ($Mode) {
    "matrix" {
        $index=0
        foreach($type in "rules","local"){
            foreach($rate in 1,5){
                foreach($trial in 1..3){
                    if((++$index) -lt $First){continue}
                    $flags=if($type -eq "rules"){"-OfflineLock"}else{"-RouteLocal"}
                    Measure-Clearing "$type-$rate-$trial" $rate $flags
                }
            }
        }
    }
    "extra" {
        Measure-Clearing "stress" 25 "-OfflineLock"
        Measure-Clearing "strict" 5 "-RouteLocal -RouteStrict"
    }
    "recheck" {
        Measure-Clearing "strict" 5 "-RouteLocal -RouteStrict -RecordRun"
        & $PSCommandPath -Mode matrix -First 7
    }
    "localtest" {Measure-Clearing "test" 5 "-RouteLocal -QuickRoute -RecordRun"}
    default {Measure-Clearing $Mode 5 "-OfflineLock -QuickRoute -trace=cpu,frame,gpu -tracefile=`"$dir/$Mode.utrace`""}
}
