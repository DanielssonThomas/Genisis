# Use a private project for each source. The engine, lighting, skeleton and
# movement tracks stay fixed while the characters and the hare change.
param([ValidateSet("One","Rejected","Candidate")][string[]]$Sources=@("One","Rejected","Candidate"),
      [string]$Baseline="checkpoint/art-1.5",
      [string]$Original="a42bc4d",
      [string[]]$Modes=@("Proof"))
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$base="$root/Saved/Lake/Controls"
$art='Content/Art/Lakeside'
$actors='Mara','MaraCord','Finn','Hare','MaraWinter','MaraWinterCord','FinnWinter','Birch','Linn','LinnCord'
$fixed='Answer','Idle','Hesitate','Indicate','Listen','Bound','Crouch','Walk','Reach'
foreach($label in $Sources){
    $folder="$base/$label"
    New-Item -ItemType Directory -Force "$folder/Binaries/Win64"|Out-Null
    Copy-Item "$root/Genisis.uproject" $folder -Force
    Copy-Item "$root/Config","$root/Content" $folder -Recurse -Force
    Copy-Item "$root/Binaries/Win64/UnrealEditor-Genisis.dll","$root/Binaries/Win64/UnrealEditor.modules" "$folder/Binaries/Win64" -Force
    function Copy-RevisionAssets($rev,$names){
        $files=$names|ForEach-Object {"$art/$_.uasset"}
        git -C $root archive --format=tar --output="$base/$label.tar" $rev -- $files
        if($LASTEXITCODE){throw "Missing source data at $rev"}
        tar.exe -xf "$base/$label.tar" -C $folder
        if($LASTEXITCODE){throw "Cannot stage $label"}
    }
    if($label -ne 'Candidate'){
        $source=if($label -eq 'One'){$Original}else{$Baseline}
        Copy-RevisionAssets $source $actors
    }
    foreach($mode in $Modes){
        if($mode -in 'Proof','Field','Garden'){Copy-RevisionAssets $Baseline $fixed}
        elseif($label -ne 'Candidate'){Copy-RevisionAssets $source $fixed}
        else{foreach($name in $fixed){Copy-Item "$root/$art/$name.uasset" "$folder/$art" -Force}}
        $legacy=$label -ne 'Candidate'
        & "$PSScriptRoot/Capture.ps1" -Mode $mode -LegacyAtlas:$legacy -Layers -Label $label -Project "$folder/Genisis.uproject"
    }
}
