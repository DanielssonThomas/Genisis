# Pin the published objects. Never regenerate, reimport or modify the Git index here.
[CmdletBinding()]
param([ValidateSet('people','hare','shared','wildlife','expression','architecture','ecology','all')][string]$Family='all',[switch]$Restore,[switch]$List)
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
    if($Family -eq 'wildlife'){
        if($Restore){throw 'Wildlife is read-only. Recover the approved checkpoint in a separate worktree.'}
        $pin='a1624f7aeeef1badb784f8d959994abb0dd14084' # art/m3.2-wildlife
        # Discover from the accepted tree so deleting a local clip cannot shrink the inventory.
        $scope=@('Art/Wildlife','Content/Art/Wildlife/Bear','Content/Art/Wildlife/Boar',
            'Content/Art/Wildlife/Deer','Tools/Wildlife/Bake.py','Tools/Wildlife/Import.py',
            'Source/Genisis/Motion/Wildlife.inl')
        $paths=@(git ls-tree --full-tree -r --name-only $pin -- $scope |
            Where-Object {$_ -ne 'Art/Wildlife/README.md'})
        if($LASTEXITCODE -or $paths.Count -ne 70){throw "Incomplete wildlife inventory at $pin"}
    }
    # Resolve all additions from the immutable, reviewed commits, independent of HEAD.
    $added=[ordered]@{
        expression=@{
            commit='39beb136984b3d1c71dd9fc908335f489e1c5f22'
            count=48
            scope=@('Art/Motion','Content/Art/Motion','Content/Art/Expression','Tools/Motion/Bake.py','Tools/Motion/Import.py')
        }
        architecture=@{
            commit='8eadf62cf0e189bd911f372ae8d81755816c8fd3'
            count=26
            scope=@('Art/Architecture','Content/Art/Architecture','Tools/Construction/Import.py','Content/Art/Lakeside/M_WoodPaint.uasset')
        }
        ecology=@{
            commit='68c59d45341af45f0f8ff26673171fb5dcf788d0'
            count=32
            scope=@('Art/Ecology','Content/Art/Ecology','Content/Art/Wildlife/Fox','Tools/Ecology/Bake.py','Tools/Ecology/Import.py')
        }
    }
    if($added.Contains($Family)){
        if($Restore){throw 'Reviewed assets are read-only. Recover a clean worktree at the corresponding commit.'}
        $spec=$added[$Family]
        $pin=$spec.commit
        $paths=@(git ls-tree --full-tree -r --name-only $pin -- $spec.scope | Where-Object {$_ -notlike '*/README.md'})
        if($LASTEXITCODE -or $paths.Count -ne $spec.count){throw "Incomplete $Family inventory at $pin"}
    }
    if($List -and $Family -ne 'architecture'){return $paths}
    $expected=@{}
    foreach($line in git ls-tree --full-tree -r $pin -- $paths){
        if($line -match '^100644 blob ([0-9a-f]{40})\t(.*)$'){$expected[$Matches[2]]=$Matches[1]}
    }
    if($LASTEXITCODE -or $expected.Count -ne $paths.Count){throw "Incomplete historical objects at $pin. Stop recovery."}
    if($Family -eq 'architecture'){
        # Check the inherited objects before applying the six reviewed changes.
        $original=@{
            'Art/Architecture/Workshop.py'='797dd4fad4e0b47231e20c502382f10c6c9e0b85'
            'Art/Architecture/Workshop.blend'='eb1069bc183225c317dd4f600c6cb1ccfac00369'
            'Content/Art/Architecture/Brace.uasset'='87a2c99eae4723697db6b3587674b0cf8fa41e73'
        }
        foreach($file in $original.Keys){
            if($expected[$file] -ne $original[$file]){throw "Unexpected historical object for $file at $pin"}
        }
        $workshop='9417fae27042ae70281acc66a83950a62a8df6f3'
        $brace='3110ea2d706974818d53757bd19ba708f7687c22'
        $cutSource='955053c4be0976775567ce5785fd96e9e6942b5c'
        $cutExport='aa9b6231cf1e2323b87c8f108357c10cc6805e18'
        $reviewed=[ordered]@{
            'Art/Architecture/Workshop.py'=@($workshop,'34a04b3db26f05e70d7a7376b10c3bc838128874')
            'Art/Architecture/Workshop.blend'=@($workshop,'189364466b3695ad62b6979b6af216d99d544267')
            'Content/Art/Architecture/Brace.uasset'=@($brace,'5a0ca41a2505fbaeebbfa61e5e1c092dd8dc9e74')
            'Art/Architecture/BraceCut.py'=@($cutSource,'889d389b4f66ba63f75f2a9d70c88c3444e721c5')
            'Art/Architecture/BraceCut.blend'=@($cutExport,'7b948d5d5ea87a4884b8e31dcf99947948ccd423')
            'Content/Art/Architecture/BraceCut.uasset'=@($cutExport,'e120e9912cee06329e5609576cb5c8764e1fce9f')
        }
        foreach($file in $reviewed.Keys){
            $commit,$digest=$reviewed[$file]
            $entry=git ls-tree --full-tree $commit -- $file
            if($LASTEXITCODE -or $entry -cne "100644 blob $digest`t$file"){throw "Unverified $file at $commit"}
            if(!$original.ContainsKey($file)){
                if($expected.ContainsKey($file)){throw "Unexpected replacement of $file"}
                $paths+=$file
            }
            $expected[$file]=$digest
        }
        if($paths.Count -ne 29 -or $expected.Count -ne 29){throw 'Incomplete reviewed architecture inventory'}
        if($List){return $paths}
        $pin="$pin plus $workshop, $brace, $cutSource and $cutExport"
    }
    function Test-BaselineFiles($folder){
        foreach($file in $paths){
            $src=Join-Path $folder $file
            if(!(Test-Path -LiteralPath $src -PathType Leaf)){throw "Absent $src"}
            $actual=git hash-object --no-filters -- $src
            if($LASTEXITCODE -or $actual -ne $expected[$file]){
                # Only text sources may be checked out with CRLF. Always compare binary bytes.
                $textSource=$file.EndsWith('.py') -or ($Family -eq 'wildlife' -and $file.EndsWith('.inl'))
                if(!$textSource -or (git hash-object --path=$file -- $src) -ne $expected[$file]){throw "Drift in $file"}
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
    # Preserve the original M1-only restore operation. Default verification covers every pin.
    if($Family -eq 'all' -and !$Restore){
        & $PSCommandPath -Family wildlife
        foreach($review in $added.Keys){& $PSCommandPath -Family $review}
    }
} finally {Pop-Location}
