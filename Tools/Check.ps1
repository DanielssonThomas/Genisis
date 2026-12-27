param([string]$Replay)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$vswhere="${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe"
$tools = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$tools) { throw 'MSVC x64 tools missing' }
Import-Module "$tools/Common7/Tools/Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $tools -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
Push-Location $root
try {
    New-Item Intermediate -ItemType Directory -Force | Out-Null
    foreach($test in 'SilhouetteTest','WatershedTest','WildlifeTest','FiresideTest','StormTest','VillageTest','DecisionTest','CampTrial','StorageTest','Contracts','Soak','Replay'){
        cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise "Tools/$test.cpp" "/Fo:Intermediate/$test.obj" "/Fe:Intermediate/$test.exe"
        if ($LASTEXITCODE){throw "$test compile failed"}
        if ($test -eq 'Replay'){
            if (!$Replay){continue}
            & "Intermediate/$test.exe" $Replay
        } else {
            & "Intermediate/$test.exe"
        }
        if ($LASTEXITCODE){throw "$test failed"}
    }
} finally {
    Pop-Location
}
