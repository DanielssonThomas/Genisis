param(
    [ValidateSet('pilot','people','hare','woodland','all')] [string]$Family='all',
    [string]$Blender="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe",
    [string]$Engine='C:/Program Files/Epic Games/UE_5.7/Engine'
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
Push-Location $root
try {
    $out=New-Item -ItemType Directory -Force Saved/Lake
    $families=if($Family -eq 'all'){'pilot','people','hare','woodland'}else{$Family}
    foreach($part in $families){
        & $Blender -b --factory-startup --python-exit-code 1 --python Art/Lakeside/export.py -- $part
        if($LASTEXITCODE){throw "Blender failed exporting $part"}
    }
    if($families -contains 'people'){
        $poses='Finn/Hesitate','FinnWinter/Hesitate','Birch/Hesitate','Mara/Indicate','MaraWinter/Indicate','Linn/Indicate','Finn/Reach','Mara/Reach',
            'Finn/Indicate','Birch/Indicate','FinnWinter/Indicate','Mara/Answer','Finn/Answer','Mara/Walk','Finn/Walk'
        $poses+=@('Finn/Hesitate/Build+Torso+Shoulders+Bearing+CurlL+CurlR','FinnWinter/Hesitate/Build+Torso+Shoulders+Bearing+CurlL+CurlR','FinnWinter/Hesitate/Build+CurlL+CurlR')
        & $Blender -b --factory-startup --python-exit-code 1 --python Art/Lakeside/clearance.py -- @poses
        if($LASTEXITCODE){throw 'Arm clearance failed'}
        & $Blender -b --factory-startup --python-exit-code 1 --python Tools/Lakeside/Exchange.py
        if($LASTEXITCODE){throw 'Two-person clearance failed'}
    }
    if($Family -eq 'all'){
        & $Blender -b --factory-startup --python-exit-code 1 --python Tools/Lakeside/Inspect.py
        if($LASTEXITCODE){throw 'Blender source validation failed'}
    }
    $mode="-Lake$Family"
    $log="$out/import.log"
    $options=@("`"$root/Genisis.uproject`"",$mode,'-run=pythonscript',"-script=`"$root/Tools/Lakeside/Import.py`"",
        '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False','-unattended',
        '-NoSound','-NoSplash','-NoLiveCoding','-NullRHI',"-abslog=`"$log`"")
    $proc=Start-Process "$Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
    if($proc.ExitCode -or !(Select-String -Quiet 'LAKE import complete' $log)){
        Select-String 'Error:|LAKE imported' $log | Select-Object -Last 12
        throw "Unreal import failed. See $log"
    }
    if(Select-String -Quiet 'Not valid bind pose|Recreating bind pose|relative matrices do not match' $log){
        throw "FBX bind validation failed. See $log"
    }
    if($Family -eq 'all' -and (Select-String 'Valid bind pose for Pose' $log).Count -ne 10){
        throw "Expected ten verified skins. See $log"
    }
    Select-String 'LAKE imported|LAKE gauge|LAKE length|Valid bind pose for Pose' $log
} finally {Pop-Location}
