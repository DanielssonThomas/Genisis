# Invoked by the complete repository check, with MSVC already selected.
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
& "$PSScriptRoot/Legacy.ps1" -Root $root -Output "$root/Intermediate/Legacy"
$failed=@()
foreach($case in 'MigrationTest','Balance','Seams','Stock','Lifecycle','Marsh'){
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise /ISource/Genisis "Tools/Integration/$case.cpp" "/Fo:Intermediate/$case.obj" "/Fe:Intermediate/$case.exe"
    if($LASTEXITCODE){throw "$case compile failed"}
    & "Intermediate/$case.exe"
    if($LASTEXITCODE){$failed+=$case}
}
& "$PSScriptRoot/AssetCases.ps1"
if($failed.Count){throw "Integration failures in $($failed -join ', ')"}
