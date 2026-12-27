param(
    [ValidateSet('pilot','people','hare','woodland','all')] [string]$Family='all',
    [string]$Blender='C:/Program Files/Blender Foundation/Blender 4.3/blender.exe',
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
    Select-String 'LAKE imported|LAKE gauge|LAKE length|Recreating bind pose' $log
} finally {Pop-Location}
