# Invoke one step per machine lock. Imports refuse to replace any package.
param(
    [Parameter(Mandatory)][ValidateSet('Generate','Verify','Export','Import','Reopen')][string]$Step,
    [string]$Blender="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe",
    [string]$Engine=(& "$PSScriptRoot/../../Engine.ps1")
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../../..").Path
$fbx="$root/Saved/FamilyFBX"
if($Step -in 'Generate','Verify','Export'){
    $script=@{Generate='Grow';Verify='VerifyGrowth';Export='Export'}[$Step]
    if($Step -eq 'Export'){New-Item -ItemType Directory -Force $fbx | Out-Null}
    & $Blender -b --factory-startup --python-exit-code 1 --python "$PSScriptRoot/$script.py" -- $fbx growth
    if($LASTEXITCODE){throw "Growth $Step failed"}
    return
}
$log="$fbx/$Step.log"
$options=@("`"$root/Genisis.uproject`"",'-run=pythonscript',"-script=`"$PSScriptRoot/Import.py`"","-Stage$Step",'-StageGrowth',
    '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False','-unattended',
    '-NoSound','-NoSplash','-NoLiveCoding','-AllowCommandletRendering','-RenderOffscreen',"-abslog=`"$log`"")
$proc=Start-Process "$Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
if($proc.ExitCode -or !(Select-String -Quiet 'Stage assets verified' $log) -or
   (Select-String -Pattern 'Stage skin /Game/Art/Stages/' $log).Count -ne 9){throw "Growth $Step failed in $log"}
Write-Output "Growth $Step verified in $log"
