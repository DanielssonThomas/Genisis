param([string]$Blender="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe",
      [string]$Engine='C:/Program Files/Epic Games/UE_5.7/Engine',
      [ValidateSet('Generated','Dialogue','Handling')][string]$Batch='Generated')
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
& "$root/Tools/Lakeside/Baseline.ps1"
& $Blender -b --factory-startup --python-exit-code 1 --python "$PSScriptRoot/Bake.py" -- $Batch
if($LASTEXITCODE){throw 'Action export failed'}
$log=if($Batch -eq 'Generated'){"$root/Saved/Motion/Import.log"}else{"$root/Saved/Motion/$Batch.log"}
$options=@("`"$root/Genisis.uproject`"",'-run=pythonscript',"-script=`"$PSScriptRoot/Import.py`"",
    '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False','-unattended',
    '-NoSound','-NoSplash','-NoLiveCoding','-NullRHI',"-abslog=`"$log`"")
$p=Start-Process "$Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
if($p.ExitCode -or !(Select-String -Quiet 'MOTION ready' $log)){throw "Import failed in $log"}
& "$root/Tools/Lakeside/Baseline.ps1"
