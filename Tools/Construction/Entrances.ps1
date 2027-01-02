# Use within Exclusive.ps1 after Build-Editor, in an isolated worktree.
param([switch]$Generate,[switch]$Import)
$ErrorActionPreference='Stop'
if(!$blender -or !$project){throw 'Use Tools/Construction/Exclusive.ps1'}
$folder="$pwd/Saved/M4/FBX"
if(($Generate -or $Import) -and (Test-Path $folder) -and
   (Get-ChildItem $folder -Filter *.fbx | Where-Object Name -NotLike 'Entry*')){
    throw 'Keep other FBX kits in their own worktree'
}
if($Generate){
    & $blender -b --factory-startup --python-exit-code 1 --python "$pwd/Art/Architecture/Entrances.py"
    if($LASTEXITCODE){throw 'Entrance generation failed'}
}
& $blender -b --factory-startup --python-exit-code 1 --python "$PSScriptRoot/Entrances.py"
if($LASTEXITCODE){throw 'Entrance checks failed'}
if($Import){& "$PSScriptRoot/Assets.ps1" -Reimport}
