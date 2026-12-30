# Return the qualified Engine directory. GENISIS_UE_ROOT points to its parent.
$ErrorActionPreference='Stop'
$project=Get-Content -Raw -LiteralPath "$PSScriptRoot/../Genisis.uproject" | ConvertFrom-Json
$series=$project.EngineAssociation
if($series -ne '5.9'){throw "Unexpected Genisis engine association: $series"}
$roots=if($env:GENISIS_UE_ROOT){
    $env:GENISIS_UE_ROOT
}else{
    $builds=Get-ItemProperty 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue
    $installed=Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$series" -ErrorAction SilentlyContinue
    $builds.$series
    $installed.InstalledDirectory
    "$env:ProgramFiles/Epic Games/UE_$series"
    "D:/Epic Games/UE_$series"
}
foreach($rootPath in $roots){
    if(!$rootPath){continue}
    $dir="$rootPath/Engine"
    if(!(Test-Path -LiteralPath "$dir/Build/Build.version" -PathType Leaf)){continue}
    $build=Get-Content -Raw -LiteralPath "$dir/Build/Build.version" | ConvertFrom-Json
    if("$($build.MajorVersion).$($build.MinorVersion).$($build.PatchVersion)" -eq '5.9.0' -and
       $build.Changelist -eq 61469031 -and (Test-Path -LiteralPath "$dir/Binaries/Win64/UnrealEditor.exe" -PathType Leaf)){
        return (Resolve-Path -LiteralPath $dir).Path
    }
}
throw 'Install Unreal Engine 5.9.0 CL 61469031 or set GENISIS_UE_ROOT to its UE_5.9 folder.'
