# Exercise the published verifier on a disposable copy. No changes to the index or cast.
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$stage=New-Item -ItemType Directory -Path "$root/Intermediate/WildlifeTest-$([guid]::NewGuid())"
try {
    $checker="$stage/Tools/Lakeside/Baseline.ps1"
    New-Item -ItemType Directory -Path (Split-Path $checker) -Force | Out-Null
    Copy-Item -LiteralPath "$root/Tools/Lakeside/Baseline.ps1" -Destination $checker
    $files=git -C $root ls-files -- Art/Wildlife Content/Art/Wildlife Tools/Wildlife Source/Genisis/Motion/Wildlife.inl
    if($LASTEXITCODE){throw 'Cannot enumerate wildlife fixture'}
    foreach($file in $files){
        $destination=Join-Path $stage $file
        New-Item -ItemType Directory -Path (Split-Path $destination) -Force | Out-Null
        Copy-Item -LiteralPath "$root/$file" -Destination $destination
    }
    & $checker -Family wildlife
    foreach($relative in 'Art/Wildlife/Bear.blend','Art/Wildlife/movement.py',
                          'Content/Art/Wildlife/Boar/BoarWalk.uasset',
                          'Content/Art/Wildlife/Deer/Deer_Skeleton.uasset'){
        $copy=Join-Path $stage $relative
        if($relative.EndsWith('.blend')){Remove-Item -LiteralPath $copy}
        else {Set-Content -LiteralPath $copy -Value 'test drift'}
        try {
            & $checker -Family wildlife
            throw "Verifier accepted damaged copy of $relative"
        } catch {
            if($_.Exception.Message -notin @("Absent $copy","Drift in $relative")){throw}
            "PASS rejected $relative"
        }
        Copy-Item -LiteralPath "$root/$relative" -Destination $copy -Force
    }
} finally {
    if($stage.Parent.FullName -eq (Resolve-Path "$root/Intermediate").Path -and $stage.Name -like 'WildlifeTest-*'){
        Remove-Item -LiteralPath $stage.FullName -Recurse -Force
    }
}
