param([Parameter(Mandatory)][string]$Root,[Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
# Generate fixtures using the historical writers, independently of the current reader.
$origins=[ordered]@{
    '79'='26fc70eaf139614e70c5da20fdd3e2b28d6daaeb'
    '32'='1a239b74135a5c5e3230f2f5f724262c824555c1'
    '31'='39beb136984b3d1c71dd9fc908335f489e1c5f22'
    '4'='8eadf62cf0e189bd911f372ae8d81755816c8fd3'
    '5'='68c59d45341af45f0f8ff26673171fb5dcf788d0'
}
New-Item -ItemType Directory -Force $Output | Out-Null
foreach($version in $origins.Keys){
    $folder="$Output/m$version"
    New-Item -ItemType Directory -Force $folder | Out-Null
    $rev=$origins[$version]
    $exe="$folder/Writer.exe"
    $stamp=(Get-FileHash -LiteralPath "$PSScriptRoot/LegacyWriter.cpp" -Algorithm SHA256).Hash
    $key="$stamp $rev $env:VCToolsVersion"
    if(!(Test-Path -LiteralPath $exe) -or !(Test-Path -LiteralPath "$folder/key") -or (Get-Content "$folder/key") -ne $key){
        git -C $Root archive --format=tar --output="$folder/headers.tar" $rev -- Source/Genisis
        if($LASTEXITCODE){throw "Missing historical source $rev"}
        tar.exe -xf "$folder/headers.tar" -C $folder
        if($LASTEXITCODE){throw 'Cannot extract writer source'}
        cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise "/DORIGIN=$version" "/I$folder/Source/Genisis" "$PSScriptRoot/LegacyWriter.cpp" "/Fo:$folder/Writer.obj" "/Fe:$exe"
        if($LASTEXITCODE){throw "Historical schema writer failed to compile for $rev"}
        $key | Set-Content "$folder/key"
    }
    & $exe "$Output/m$version-"
    if($LASTEXITCODE){throw "Historical schema writer failed for $rev"}
}
