# Called with the protected checker and working copies in a disposable tree.
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$stage=New-Item -ItemType Directory -Path "$root/Intermediate/Accepted-$([guid]::NewGuid())"
try {
    $checker="$stage/Tools/Lakeside/Baseline.ps1"
    New-Item -ItemType Directory -Path (Split-Path $checker) -Force | Out-Null
    Copy-Item -LiteralPath "$root/Tools/Lakeside/Baseline.ps1" -Destination $checker
    $cases=[ordered]@{
        expression=@('Art/Motion/Handling/Mara.blend','Content/Art/Expression/Drive.uasset')
        architecture=@('Art/Architecture/Workshop.py','Content/Art/Architecture/CroftWall.uasset')
        ecology=@('Art/Ecology/Riverbank.blend','Content/Art/Wildlife/Fox/FoxWalk.uasset')
    }
    foreach($family in $cases.Keys){
        $files=& "$root/Tools/Lakeside/Baseline.ps1" -Family $family -List
        foreach($file in $files){
            $target=Join-Path $stage $file
            New-Item -ItemType Directory -Path (Split-Path $target) -Force | Out-Null
            Copy-Item -LiteralPath "$root/$file" -Destination $target
        }
        & $checker -Family $family
        foreach($file in $cases[$family]){
            $copy=Join-Path $stage $file
            if($file.EndsWith('.blend')){Remove-Item -LiteralPath $copy}
            else{Set-Content -LiteralPath $copy -Value 'deliberate drift in disposable copy'}
            try{
                & $checker -Family $family
                throw "Verifier accepted damaged copy of $file"
            }catch{
                if($_.Exception.Message -notin @("Absent $copy","Drift in $file")){throw}
                "PASS rejected $file"
            }
            Copy-Item -LiteralPath "$root/$file" -Destination $copy -Force
        }
    }
}finally{
    if($stage.Parent.FullName -eq (Resolve-Path "$root/Intermediate").Path -and $stage.Name -like 'Accepted-*'){
        Remove-Item -LiteralPath $stage.FullName -Recurse -Force
    }
}
