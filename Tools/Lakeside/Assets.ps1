# Generate only in an isolated project. Baseline.ps1 restores the approved binaries.
param(
    [ValidateSet('pilot','people','hare','woodland','all')][string]$Family='all',
    [string]$Blender="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe",
    [string]$Engine='C:/Program Files/Epic Games/UE_5.7/Engine'
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$trial="$root/Saved/Lake/Trials/$([guid]::NewGuid())"
$fbx="$trial/Saved/Lake/FBX"
New-Item -ItemType Directory -Force $fbx,"$trial/Binaries/Win64","$trial/Art/Lakeside"|Out-Null
Copy-Item "$root/Genisis.uproject","$root/Config","$root/Content" $trial -Recurse
Copy-Item "$root/Binaries/Win64/UnrealEditor-Genisis.dll","$root/Binaries/Win64/UnrealEditor.modules" "$trial/Binaries/Win64"
Write-Output "Isolated project $trial"
$parts=if($Family -eq 'all'){'pilot','people','hare','woodland'}else{$Family}
foreach($part in $parts){
    if($part -eq 'woodland'){
        $src="$root/Art/Lakeside"
        Copy-Item "$src/export.py","$src/woodland.py","$src/leaves.py","$src/gestures.py","$src/settlers.py" "$trial/Art/Lakeside"
        Copy-Item "$src/woodland_forms.py" "$trial/Art/Lakeside/forms.py"
        & $Blender -b --factory-startup --python-exit-code 1 --python "$trial/Art/Lakeside/export.py" -- woodland
    }else{
        & $Blender -b --factory-startup --python-exit-code 1 --python "$PSScriptRoot/ExportCast.py" -- $part $fbx
    }
    if($LASTEXITCODE){throw "Export failed for $part"}
}
foreach($kind in 'cast','woodland'){
    if($kind -eq 'cast' -and $Family -eq 'woodland'){continue}
    if($kind -eq 'woodland' -and $parts -notcontains 'woodland'){continue}
    $script=if($kind -eq 'cast'){'Import.py'}else{'Woodland.py'}
    $log="$trial/$kind.log"
    $options=@("`"$trial/Genisis.uproject`"",'-run=pythonscript',"-script=`"$PSScriptRoot/$script`"",
        '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False','-unattended',
        '-NoSound','-NoSplash','-NoLiveCoding','-AllowCommandletRendering','-RenderOffscreen',"-abslog=`"$log`"")
    if($kind -eq 'cast'){foreach($p in $parts){if($p -ne 'woodland'){$options+="-Lake$p"}}}
    $proc=Start-Process "$Engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
    if($proc.ExitCode -or !(Select-String -Quiet 'LAKE import complete' $log)){throw "Import failed in $log"}
    Select-String 'LAKE imported|Recreating bind pose|relative matrices do not match|Valid bind pose for Pose' $log
}
Write-Output "Trial only. No project assets replaced. Logs in $trial"
