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
        if($family -eq 'architecture'){
            $legacy=@(git -C $root ls-tree --full-tree -r --name-only 8eadf62cf0e189bd911f372ae8d81755816c8fd3 -- Art/Architecture Content/Art/Architecture Tools/Construction/Import.py Content/Art/Lakeside/M_WoodPaint.uasset |
                Where-Object {$_ -notlike '*/README.md'})
            $cuts=@('Art/Architecture/BraceCut.py','Art/Architecture/BraceCut.blend','Content/Art/Architecture/BraceCut.uasset')
            if($LASTEXITCODE -or $legacy.Count -ne 26 -or $files.Count -ne 29 -or
                (Compare-Object ($legacy+$cuts) $files -CaseSensitive)){
                throw 'Expected all 26 inherited architecture paths and three BraceCut additions'
            }
        }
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
        if($family -eq 'architecture'){
            foreach($file in @('Art/Architecture/Workshop.py','Art/Architecture/Workshop.blend','Content/Art/Architecture/Brace.uasset')+$cuts){
                $copy=Join-Path $stage $file
                foreach($damage in 'Drift','Absent'){
                    try{
                        if($damage -eq 'Absent'){Remove-Item -LiteralPath $copy}
                        else{Set-Content -LiteralPath $copy -Value 'deliberate drift in disposable copy'}
                        try{
                            & $checker -Family $family
                            throw "Verifier accepted $damage for $file"
                        }catch{
                            $expected=if($damage -eq 'Absent'){"Absent $copy"}else{"Drift in $file"}
                            if($_.Exception.Message -ne $expected){throw}
                            "PASS rejected $damage for $file"
                        }
                    }finally{
                        Copy-Item -LiteralPath "$root/$file" -Destination $copy -Force
                    }
                }
            }
        }
    }
}finally{
    if($stage.Parent.FullName -eq (Resolve-Path "$root/Intermediate").Path -and $stage.Name -like 'Accepted-*'){
        Remove-Item -LiteralPath $stage.FullName -Recurse -Force
    }
}
