# Run from a freshly built checkout under the shared HeavyWork lock.
param(
    [string]$Blender="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe",
    [string]$Engine='C:/Program Files/Epic Games/UE_5.7/Engine'
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../../..").Path
$trial="$root/Saved/Stages/$([guid]::NewGuid())"
$fbx="$trial/Saved/Stages"
New-Item -ItemType Directory -Force $fbx,"$trial/Binaries/Win64"|Out-Null
Write-Output "Stage trial $trial"
Copy-Item "$root/Genisis.uproject","$root/Config","$root/Content" $trial -Recurse
Copy-Item "$root/Binaries/Win64/UnrealEditor-Genisis.dll","$root/Binaries/Win64/UnrealEditor.modules" "$trial/Binaries/Win64"
& $Blender -b --factory-startup --python-exit-code 1 --python "$PSScriptRoot/Export.py" -- $fbx
if($LASTEXITCODE){throw 'Stage export failed'}
$project="`"$trial/Genisis.uproject`""
foreach($pass in 'Import','Reopen'){
    $log="$trial/$pass.log"
    $options=@($project,'-run=pythonscript',"-script=`"$PSScriptRoot/Import.py`"","-Stage$pass",
        '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False','-unattended',
        '-NoSound','-NoSplash','-NoLiveCoding','-NullRHI',"-abslog=`"$log`"")
    $proc=Start-Process "$Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
    if($proc.ExitCode -or !(Select-String -Quiet 'Stage assets verified' $log)){throw "Stage $pass failed in $log"}
}
$out="$trial/Views"
$options=@($project,'-game','-Lakeside','-OfflineLock','-NoSound','-NoSplash','-NoLiveCoding','-unattended',
    '-windowed','-ForceRes','-RenderOffscreen','-ResX=1920','-ResY=1080','-UseFixedTimeStep','-fps=30',
    '-Fidelity=3','-LakeStages',"-LakeOutput=`"$out`"","-abslog=`"$trial/Views.log`"")
$proc=Start-Process "$Engine/Binaries/Win64/UnrealEditor.exe" -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
if($proc.ExitCode -or (Get-ChildItem "$out/*.png").Count -ne 24 -or
   (Select-String -Pattern 'bones=17 grip=1 leader=1 clip=' "$trial/Views.log").Count -ne 24){
    throw "Check stage views in $trial"
}
Write-Output "Stage views verified $out"
