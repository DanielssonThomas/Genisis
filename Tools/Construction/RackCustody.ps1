param()
$ErrorActionPreference='Stop'
$root=Resolve-Path "$PSScriptRoot/../.."
Push-Location $root
try {
    $base='acd13f39c44989cf473c1cc7b593c63bf30816f9'
    $folder='Intermediate/Rack219'
    New-Item -ItemType Directory -Force $folder | Out-Null
    git archive --format=tar --output="$folder/source.tar" $base -- Source/Genisis
    if($LASTEXITCODE){throw 'Missing rack baseline'}
    tar.exe -xf "$folder/source.tar" -C $folder
    if($LASTEXITCODE){throw 'Cannot extract baseline headers'}
    # This source check covers the exterior board builder only. A future
    # quantity-aware mesh requires a new comparison with the historical one.
    $grove=Get-Content -Raw Source/Genisis/Grove.cpp
    $shape=[regex]::Match($grove,'(?s)Shape rack;.*?Batches.Add\(shelf,mesh\);')
    if(!$shape.Success -or !$shape.Value.Contains('p.furniture[Rack]') -or !$shape.Value.Contains('rack.Board(')){
        throw 'Review the rack draw path before using the exterior baseline'
    }
    $usesStock='\bp\s*\.\s*rack\b'
    if(('p.rack.sticks' -notmatch $usesStock) -or ($shape.Value -match $usesStock)){
        throw 'Exterior stock dependency changed'
    }
    Write-Host 'Exterior fixture boards read no rack counts. Compare both loads in the editor.'
    $flags='/nologo','/EHsc','/std:c++20','/O2','/fp:precise'
    $source='Tools/Construction/RackCustody.cpp'
    cl.exe @flags /DRACK_WRITER "/I$folder/Source/Genisis" $source "/Fo:$folder/Writer.obj" "/Fe:$folder/Writer.exe"
    if($LASTEXITCODE){throw 'Rack writer compile failed'}
    & "$folder/Writer.exe"
    if($LASTEXITCODE){throw 'Rack writer failed'}
    Get-FileHash -Algorithm SHA256 Intermediate/Rack219.camp
    cl.exe @flags /ISource/Genisis $source "/Fo:$folder/Reader.obj" "/Fe:$folder/Reader.exe"
    if($LASTEXITCODE){throw 'Rack reader compile failed'}
    & "$folder/Reader.exe"
    if($LASTEXITCODE){throw 'Rack reader failed'}
    Get-FileHash -Algorithm SHA256 Intermediate/Rack219.txt
} finally {
    Pop-Location
}
