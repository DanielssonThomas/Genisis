# Run inside ./Tools/Construction/Exclusive.ps1 rooms { ./Tools/Construction/Rooms.ps1 -Generate -Import }
# Use no switches for read-only inspection. -Generate replaces Rooms.blend.
param([switch]$Generate,[switch]$Import)
$ErrorActionPreference='Stop'
if(!$blender -or !$project){throw 'Use Tools/Construction/Exclusive.ps1 from the project root'}
$fbx="$pwd/Saved/M4/FBX"
if(($Generate -or $Import) -and (Test-Path $fbx)){
    if(Get-ChildItem $fbx -Filter *.fbx | Where-Object Name -NotLike 'Room*'){
        throw 'Use an isolated Saved/M4/FBX folder. Legacy modules must not be reimported.'
    }
}
if($Generate){
    & $blender -b --factory-startup --python-exit-code 1 --python "$pwd/Art/Architecture/Rooms.py" *> "Saved/M4/$label-generate.txt"
    if($LASTEXITCODE){throw "Generation failed in Saved/M4/$label-generate.txt"}
}
$options=if($Generate -or $Import){@("--","--fbx")}else{@()}
& $blender -b --factory-startup --python-exit-code 1 --python "$PSScriptRoot/Rooms.py" @options
if($LASTEXITCODE){throw 'Room checks failed'}
if($Import){
    & "$PSScriptRoot/Assets.ps1" -Reimport
}
