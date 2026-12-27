# Pin the published objects. Never regenerate, reimport or modify the Git index here.
[CmdletBinding()]
param([ValidateSet('people','hare','shared','all')][string]$Family='all',[switch]$Restore)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$pin='8669a23ce7a2c272c78f61834ed3c60c74c55c59' # art/m1-cast-blender53
$groups=@{
    shared=@('Art/Lakeside/export.py','Art/Lakeside/forms.py','Tools/Lakeside/Import.py','Content/Art/Lakeside/M_Paint.uasset')
    people=@('Art/Lakeside/gestures.py','Art/Lakeside/settlers.py')
    hare=@('Art/Lakeside/hare.py','Art/Lakeside/Hare.blend')
}
$people='Mara','MaraWinter','Linn','Finn','FinnWinter','Birch'
$groups.people+=@($people|ForEach-Object {"Art/Lakeside/$_.blend"})
$groups.people+=@(($people+@('MaraCord','MaraWinterCord','LinnCord','Mara_Skeleton','Walk','Idle','Indicate','Hesitate','Answer','Reach'))|ForEach-Object {"Content/Art/Lakeside/$_.uasset"})
$groups.hare+=@('Hare','Hare_Skeleton','Listen','Crouch','Bound'|ForEach-Object {"Content/Art/Lakeside/$_.uasset"})
$paths=if($Family -eq 'all'){$groups.shared+$groups.people+$groups.hare}else{$groups[$Family]}
Push-Location $root
try {
    $expected=@{}
    foreach($line in git ls-tree -r $pin -- $paths){
        if($line -match '^100644 blob ([0-9a-f]{40})\t(.*)$'){$expected[$Matches[2]]=$Matches[1]}
    }
    if($LASTEXITCODE -or $expected.Count -ne $paths.Count){throw "Incomplete historical objects at $pin. Stop recovery."}
    function Test-BaselineFiles($folder){
        foreach($file in $paths){
            $src=Join-Path $folder $file
            if(!(Test-Path -LiteralPath $src -PathType Leaf)){throw "Absent $src"}
            $actual=git hash-object --no-filters -- $src
            if($LASTEXITCODE -or $actual -ne $expected[$file]){
                # Git's Windows checkout can convert LF to CRLF in Python files only.
                if(!$file.EndsWith('.py') -or (git hash-object --path=$file -- $src) -ne $expected[$file]){throw "Drift in $file"}
            }
        }
    }
    if($Restore){
        $stage=New-Item -ItemType Directory -Path "Saved/Lake/Restore-$([guid]::NewGuid())" -Force
        git -c core.autocrlf=false archive --format=tar --output="$stage/m1.tar" $pin -- $paths
        if($LASTEXITCODE){throw 'Historical extraction failed'}
        tar.exe -xf "$stage/m1.tar" -C $stage.FullName
        if($LASTEXITCODE){throw 'Historical archive failed'}
        Test-BaselineFiles $stage.FullName
        foreach($file in $paths){
            $target=Join-Path $root $file
            New-Item -Force -ItemType Directory -Path (Split-Path $target)|Out-Null
            Copy-Item -LiteralPath "$stage/$file" -Destination $target -Force
        }
    }
    Test-BaselineFiles $root
    "PASS $Family · $($paths.Count) approved objects from $pin"
} finally {Pop-Location}
