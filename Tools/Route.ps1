param(
    [ValidateSet("before","after","matrix","extra","localtest","recheck","population")]
    [string]$Mode="matrix", [int]$First=1,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Label='M6',
    [ValidateSet('offline','continuous','strict')][string[]]$Policy=@('offline','continuous','strict'),
    [ValidateSet(1,5,25)][int]$Speed=1,
    [ValidateSet(1,2)][int]$Camps,
    [switch]$FiniteRoute,
    [int]$CallsPerDay=0,
    [switch]$MatchWindow,
    [string]$Engine=(& "$PSScriptRoot/Engine.ps1")
)
$ErrorActionPreference="Stop"
if($CallsPerDay -lt 0 -or ($CallsPerDay -gt 0 -and ($Mode -ne "population" -or $Policy.Count -ne 1 -or $Policy[0] -ne "continuous"))){
    throw 'CallsPerDay requires a positive population run in continuous mode'
}
if($MatchWindow -and ($Mode -ne 'population' -or $Speed -ne 1 -or $Policy.Count -ne 1 -or $Policy[0] -ne 'offline')){
    throw 'Matched windows require population -Policy offline -Speed 1'
}
if($Camps -and ($Mode -ne 'population' -or $Speed -ne 1)){throw 'Paired camps require population at 1x'}
if($FiniteRoute -and !$Camps){throw 'Finite routes require an explicit camp count'}
. "$PSScriptRoot/Integration/UnrealLog.ps1"
$root=Split-Path $PSScriptRoot
$exe="$root/Saved/Package/Windows/Genisis/Binaries/Win64/Genisis.exe"
$dir="$root/Saved/Routes"
$monitor=Get-Command nvidia-smi -ErrorAction Ignore
New-Item $dir -ItemType Directory -Force | Out-Null
function Measure-Clearing([string]$name,[int]$rate,[string]$flags) {
    $out="$dir/$name"
    $options="-windowed -ResX=1920 -ResY=1080 -ForceRes -NoVSync -NoSound -NoAnalytics -unattended -NoSplash -Route=$rate -Samples=`"$out.csv`" -abslog=`"$out.log`" $flags"
    if($Mode -eq 'population'){
        $options="`"$root/Genisis.uproject`" -game -NoLiveCoding -RenderOffscreen -UserDir=`"$out-profile`" -RecordRun $options"
    }
    Write-Output "$(Get-Date -Format o) $name"
    $start=[DateTime]::UtcNow
    $run=Start-Process $exe -ArgumentList $options -WindowStyle Hidden -PassThru
    $samples=@()
    try {
        while(!$run.WaitForExit(1000)){
            if($monitor){
                $memory=nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits -i 0
                if(!$LASTEXITCODE -and $memory -match '^\d+$'){$samples+=[int]$memory}
            }
            if(((Get-Date)-$run.StartTime).TotalSeconds -gt 420){throw "Route timeout $name"}
        }
    } finally {
        if(!$run.HasExited){$run.Kill();$run.WaitForExit()}
    }
    $samples | Set-Content "$out.vram"
    foreach($file in "$out.csv","$out.log"){
        if($run.ExitCode -or !(Test-Path $file) -or (Get-Item $file).LastWriteTimeUtc -lt $start){
            throw "Check $out.log"
        }
    }
    $python="$Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe"
    if($Mode -eq 'population'){
        & $python -B "$PSScriptRoot/Report.py" --check-population "$out.log" $rate
    } else {
        & $python -B "$PSScriptRoot/Report.py" --check-package $name
    }
    if($LASTEXITCODE){throw "Check $out.log"}
}
switch ($Mode) {
    'population' {
        $exe=(Resolve-Path "$Engine/Binaries/Win64/UnrealEditor.exe").Path
        $dir="$dir/$Label"
        New-Item $dir -ItemType Directory | Out-Null
        $cpu=(Get-CimInstance Win32_Processor | Select-Object -First 1).Name.Trim()
        $system=Get-CimInstance Win32_OperatingSystem
        $gpu='NA'
        if($monitor){
            $gpu=nvidia-smi --query-gpu=name,driver_version,memory.total --format=csv,noheader,nounits -i 0
            if($LASTEXITCODE){$gpu='NA'}
        }
        foreach($type in $Policy){
            $model='NA'
            $quant='NA'
            $digest='NA'
            $flags='-OfflineLock'
            if($MatchWindow){$flags+=' -MatchRouteWindow'}
            if($type -ne 'offline'){
                $server='http://127.0.0.1:11434'
                if((Invoke-RestMethod "$server/api/status" -NoProxy).cloud.disabled -ne $true){throw 'Disable cloud first'}
                $models=(Invoke-RestMethod "$server/api/tags" -NoProxy).models
                $installed=$models | Where-Object { $_.details.format -eq 'gguf' -and $_.details.quantization_level -and
                    !$_.remote_host -and $_.name -notmatch 'cloud' } | Select-Object -First 1
                if(!$installed){throw 'Missing installed local model'}
                $model=$installed.name
                $quant=$installed.details.quantization_level
                $digest=$installed.digest
                $flags='-RouteLocal'
                if($type -eq 'strict'){$flags+=' -RouteStrict'}
            }
            $meta=@{mode=$type;rate=$Speed;adults=30;cpu=$cpu;gpu=$gpu;model=$model;utc=[DateTime]::UtcNow.ToString('o')
                quant=$quant;digest=$digest;ram_mib=[math]::Floor($system.TotalVisibleMemorySize/1024)
                os=$system.Version;revision=(git -C $root rev-parse HEAD)}
            if($Camps){
                $flags+=" -RouteCamps=$Camps"
                $meta.camps=$Camps
                if($FiniteRoute){$flags+=' -FiniteRoute'}
            }
            if($CallsPerDay){
                $flags+=" -CallsPerDay=$CallsPerDay"
                $meta.callsPerDay=$CallsPerDay
            }
            Measure-Clearing $type $Speed $flags
            if($MatchWindow){
                $rows=Import-Csv -LiteralPath "$dir/$type.csv"
                $starts=@($rows | Group-Object leg | Sort-Object Name | ForEach-Object {$_.Group[0].time})
                if(($starts -join ',') -ne '226,262,298,334,370' -or $rows[-1].time -ne '406'){
                    throw "Mismatched simulation window: $starts to $($rows[-1].time)"
                }
                $meta.matchedWindow=$true
            }
            $out="$dir/$type"
            $log=Get-Content "$out.log" -Raw
            if($FiniteRoute){
                if($log -notmatch 'LogTemp: Display: Finite route terrain=4\b'){throw "Missing finite route identity in $out.log"}
                $meta.terrain=4
            }
            if($model -ne 'NA' -and $log -notmatch "shadows=3 rate=$Speed $([regex]::Escape($model)) "){throw "Model mismatch in $out.log"}
            $failure=Find-UnrealLogError $log
            if($failure){throw "Route error in $out.log -- $failure"}
            if($log -match 'LogTemp: Display: Replay (.+\.txt)'){
                Copy-Item -LiteralPath $Matches[1] -Destination "$out.replay"
            }
            $meta | ConvertTo-Json | Set-Content "$out.json" -Encoding UTF8
        }
    }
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
        & $PSCommandPath -Mode matrix -First 7 -Engine $Engine
    }
    "localtest" {Measure-Clearing "test" 5 "-RouteLocal -QuickRoute -RecordRun"}
    default {Measure-Clearing $Mode 5 "-OfflineLock -QuickRoute -trace=cpu,frame,gpu -tracefile=`"$dir/$Mode.utrace`""}
}
