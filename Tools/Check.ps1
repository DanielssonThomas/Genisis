param([string]$Replay,[string]$Python=((& "$PSScriptRoot/Engine.ps1") + '/Binaries/ThirdParty/Python3/3.13/Win64/python.exe'),
      [string]$ReleaseFrames,[string[]]$Overview,[switch]$DistanceMeshes,[string]$ReceiptGame,
      [string]$Editor=((& "$PSScriptRoot/Engine.ps1") + '/Binaries/Win64/UnrealEditor-Cmd.exe'))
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
    & "$PSScriptRoot/Lakeside/Baseline.ps1"
    $blender="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe"
    if(Test-Path $blender){
        & $blender -b --factory-startup --python-exit-code 1 --python "$PSScriptRoot/Motion/Verify.py"
        if($LASTEXITCODE){throw 'Animation variant integrity failed'}
    } else {Write-Warning 'Blender unavailable. Run Tools/Motion/Verify.py before visual sign-off.'}
    foreach($test in 'SelectionTest','SilhouetteTest','WatershedTest','WildlifeTest','FiresideTest','StormTest','VillageTest','HouseholdTest','DecisionTest','CampTrial','StorageTest','FurnishingTest','FireTest','Contracts','Soak','CareTest','NutritionTest','Replay','MotionTest','EnglishTest','CharterTest','CivicProjectTest'){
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
    & "$PSScriptRoot/Wildlife/BaselineTest.ps1"
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/ConstructionTest.cpp /Fo:Intermediate/ConstructionTest.obj /Fe:Intermediate/ConstructionTest.exe
    if($LASTEXITCODE){throw 'ConstructionTest compile failed'}
    & ./Intermediate/ConstructionTest.exe
    if($LASTEXITCODE){throw 'ConstructionTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/ShelterTitleTest.cpp /Fo:Intermediate/ShelterTitleTest.obj /Fe:Intermediate/ShelterTitleTest.exe
    if($LASTEXITCODE){throw 'ShelterTitleTest compile failed'}
    & ./Intermediate/ShelterTitleTest.exe
    if($LASTEXITCODE){throw 'ShelterTitleTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/InventoryTest.cpp /Fo:Intermediate/InventoryTest.obj /Fe:Intermediate/InventoryTest.exe
    if($LASTEXITCODE){throw 'InventoryTest compile failed'}
    & ./Intermediate/InventoryTest.exe
    if($LASTEXITCODE){throw 'InventoryTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/EcologyTest.cpp /Fo:Intermediate/EcologyTest.obj /Fe:Intermediate/EcologyTest.exe
    if($LASTEXITCODE){throw 'EcologyTest compile failed'}
    & "Intermediate/EcologyTest.exe"
    if($LASTEXITCODE){throw 'EcologyTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/ResourceRegionsTest.cpp /Fo:Intermediate/ResourceRegionsTest.obj /Fe:Intermediate/ResourceRegionsTest.exe
    if($LASTEXITCODE){throw 'ResourceRegionsTest compile failed'}
    & "Intermediate/ResourceRegionsTest.exe"
    if($LASTEXITCODE){throw 'ResourceRegionsTest failed'}
    & "$PSScriptRoot/Integration/Verify.ps1"
    & "$PSScriptRoot/Package.ps1" -CheckOnly
    & "$PSScriptRoot/Release/Population.ps1" -Quick
    if(!(Test-Path -LiteralPath $Python)){throw 'Supply a Python 3 interpreter with -Python for the release report tests'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/Routing/Scenario.cpp /Fo:Intermediate/Scenario.obj /Fe:Intermediate/Scenario.exe
    if($LASTEXITCODE){throw 'Routing scenario compile failed'}
    & $Python -B "$PSScriptRoot/Routing/CompareTest.py"
    if($LASTEXITCODE){throw 'Offline routing comparison tests failed'}
    & $Python -B "$PSScriptRoot/Release/FrameReportTest.py"
    if($LASTEXITCODE){throw 'Frame report tests failed'}
    & $Python -B "$PSScriptRoot/Release/ReportTest.py"
    if($LASTEXITCODE){throw 'Route report tests failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/Release/SchedulingTest.cpp /Fo:Intermediate/SchedulingTest.obj /Fe:Intermediate/SchedulingTest.exe
    if($LASTEXITCODE){throw 'SchedulingTest compile failed'}
    & ./Intermediate/SchedulingTest.exe
    if($LASTEXITCODE){throw 'SchedulingTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/Release/RosterTest.cpp /Fo:Intermediate/RosterTest.obj /Fe:Intermediate/RosterTest.exe
    if($LASTEXITCODE){throw 'RosterTest compile failed'}
    & ./Intermediate/RosterTest.exe
    if($LASTEXITCODE){throw 'RosterTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/Release/SoundRouteTest.cpp /Fo:Intermediate/SoundRouteTest.obj /Fe:Intermediate/SoundRouteTest.exe
    if($LASTEXITCODE){throw 'SoundRouteTest compile failed'}
    & ./Intermediate/SoundRouteTest.exe
    if($LASTEXITCODE){throw 'SoundRouteTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/CampPartitionTest.cpp /Fo:Intermediate/CampPartitionTest.obj /Fe:Intermediate/CampPartitionTest.exe
    if($LASTEXITCODE){throw 'CampPartitionTest compile failed'}
    & ./Intermediate/CampPartitionTest.exe
    if($LASTEXITCODE){throw 'CampPartitionTest failed'}
    if($ReleaseFrames){& "$PSScriptRoot/Release/Playback.ps1" -Frames $ReleaseFrames}
    if($DistanceMeshes){
        & $Editor "$root/Genisis.uproject" "-ExecutePythonScript=$PSScriptRoot/Release/Distance.py" -NullRHI -NoLiveCoding -Unattended -NoP4 -NoSound -NoSplash -NoAnalytics -stdout
        if($LASTEXITCODE){throw 'Static mesh readback failed'}
    }
    if($Overview){
        & $Python -B "$PSScriptRoot/Release/Overview.py" @Overview
        if($LASTEXITCODE){throw 'Maximum overview regression failed'}
    }
    if($ReceiptGame){
        & "$PSScriptRoot/Release/Receipts.ps1" -Game $ReceiptGame -Label ("Receipts_"+[DateTime]::UtcNow.ToString('yyyyMMdd_HHmmss'))
    }
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/NamesTest.cpp /Fo:Intermediate/NamesTest.obj /Fe:Intermediate/NamesTest.exe
    if($LASTEXITCODE){throw 'NamesTest compile failed'}
    & ./Intermediate/NamesTest.exe
    if($LASTEXITCODE){throw 'NamesTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/BarterTest.cpp /Fo:Intermediate/BarterTest.obj /Fe:Intermediate/BarterTest.exe
    if($LASTEXITCODE){throw "BarterTest compile failed"}
    & ./Intermediate/BarterTest.exe
    if($LASTEXITCODE){throw "BarterTest failed"}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/DisputeTest.cpp /Fo:Intermediate/DisputeTest.obj /Fe:Intermediate/DisputeTest.exe
    if($LASTEXITCODE){throw "DisputeTest compile failed"}
    & ./Intermediate/DisputeTest.exe
    if($LASTEXITCODE){throw "DisputeTest failed"}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/CohortTest.cpp /Fo:Intermediate/CohortTest.obj /Fe:Intermediate/CohortTest.exe
    if($LASTEXITCODE){throw "CohortTest compile failed"}
    & ./Intermediate/CohortTest.exe
    if($LASTEXITCODE){throw "CohortTest failed"}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/GestationTest.cpp /Fo:Intermediate/GestationTest.obj /Fe:Intermediate/GestationTest.exe
    if($LASTEXITCODE){throw 'GestationTest compile failed'}
    & ./Intermediate/GestationTest.exe
    if($LASTEXITCODE){throw 'GestationTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/GriefTest.cpp /Fo:Intermediate/GriefTest.obj /Fe:Intermediate/GriefTest.exe
    if($LASTEXITCODE){throw 'GriefTest compile failed'}
    & ./Intermediate/GriefTest.exe
    if($LASTEXITCODE){throw 'GriefTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/ProfessionTest.cpp /Fo:Intermediate/ProfessionTest.obj /Fe:Intermediate/ProfessionTest.exe
    if($LASTEXITCODE){throw 'ProfessionTest compile failed'}
    & ./Intermediate/ProfessionTest.exe
    if($LASTEXITCODE){throw 'ProfessionTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/BronzeTest.cpp /Fo:Intermediate/BronzeTest.obj /Fe:Intermediate/BronzeTest.exe
    if($LASTEXITCODE){throw 'BronzeTest compile failed'}
    & ./Intermediate/BronzeTest.exe
    if($LASTEXITCODE){throw 'BronzeTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/SanitationTest.cpp /Fo:Intermediate/SanitationTest.obj /Fe:Intermediate/SanitationTest.exe
    if($LASTEXITCODE){throw 'SanitationTest compile failed'}
    & ./Intermediate/SanitationTest.exe
    if($LASTEXITCODE){throw 'SanitationTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/MasonryTest.cpp /Fo:Intermediate/MasonryTest.obj /Fe:Intermediate/MasonryTest.exe
    if($LASTEXITCODE){throw 'MasonryTest compile failed'}
    & ./Intermediate/MasonryTest.exe
    if($LASTEXITCODE){throw 'MasonryTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/HistoryTest.cpp /Fo:Intermediate/HistoryTest.obj /Fe:Intermediate/HistoryTest.exe
    if($LASTEXITCODE){throw 'HistoryTest compile failed'}
    & ./Intermediate/HistoryTest.exe
    if($LASTEXITCODE){throw 'HistoryTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/BirthTest.cpp /Fo:Intermediate/BirthTest.obj /Fe:Intermediate/BirthTest.exe
    if($LASTEXITCODE){throw 'BirthTest compile failed'}
    & ./Intermediate/BirthTest.exe
    if($LASTEXITCODE){throw 'BirthTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/CheckpointTest.cpp /Fo:Intermediate/CheckpointTest.obj /Fe:Intermediate/CheckpointTest.exe
    if($LASTEXITCODE){throw 'CheckpointTest compile failed'}
    & ./Intermediate/CheckpointTest.exe
    if($LASTEXITCODE){throw 'CheckpointTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/HydrationTest.cpp /Fo:Intermediate/HydrationTest.obj /Fe:Intermediate/HydrationTest.exe
    if($LASTEXITCODE){throw 'HydrationTest compile failed'}
    & ./Intermediate/HydrationTest.exe
    if($LASTEXITCODE){throw 'HydrationTest failed'}
    if(Test-Path $blender){
        & $blender -b --factory-startup --python-exit-code 1 --python "$PSScriptRoot/Lakeside/Stages/Verify.py"
        if($LASTEXITCODE){throw 'Mara stage fit failed'}
    }
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/CurrencyTest.cpp /Fo:Intermediate/CurrencyTest.obj /Fe:Intermediate/CurrencyTest.exe
    if($LASTEXITCODE){throw "CurrencyTest compile failed"}
    & ./Intermediate/CurrencyTest.exe
    if($LASTEXITCODE){throw "CurrencyTest failed"}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/OpeningSeedsTest.cpp /Fo:Intermediate/OpeningSeedsTest.obj /Fe:Intermediate/OpeningSeedsTest.exe
    if($LASTEXITCODE){throw "OpeningSeedsTest compile failed"}
    & ./Intermediate/OpeningSeedsTest.exe
    if($LASTEXITCODE){throw "OpeningSeedsTest failed"}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/FamilyMotionTest.cpp /Fo:Intermediate/FamilyMotionTest.obj /Fe:Intermediate/FamilyMotionTest.exe
    if($LASTEXITCODE){throw "FamilyMotionTest compile failed"}
    & ./Intermediate/FamilyMotionTest.exe
    if($LASTEXITCODE){throw "FamilyMotionTest failed"}
    if(Test-Path $blender){
        & $blender -b --factory-startup --python-exit-code 1 --python "$PSScriptRoot/Lakeside/Stages/VerifyGrowth.py"
        if($LASTEXITCODE){throw "Family variant integrity failed"}
    } else {Write-Warning 'Blender unavailable. Run Tools/Lakeside/Stages/VerifyGrowth.py before visual sign-off.'}
    & "$PSScriptRoot/Release/RouteLogTest.ps1" -Engine (Split-Path (Split-Path (Split-Path $Editor)))
    & "$PSScriptRoot/Lakeside/ImportTest.ps1"
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/LivelihoodTest.cpp /Fo:Intermediate/LivelihoodTest.obj /Fe:Intermediate/LivelihoodTest.exe
    if($LASTEXITCODE){throw 'LivelihoodTest compile failed'}
    & ./Intermediate/LivelihoodTest.exe
    if($LASTEXITCODE){throw 'LivelihoodTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/TerritoryTest.cpp /Fo:Intermediate/TerritoryTest.obj /Fe:Intermediate/TerritoryTest.exe
    if($LASTEXITCODE){throw 'TerritoryTest compile failed'}
    & ./Intermediate/TerritoryTest.exe
    if($LASTEXITCODE){throw 'TerritoryTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/FirstContactTest.cpp /Fo:Intermediate/FirstContactTest.obj /Fe:Intermediate/FirstContactTest.exe
    if($LASTEXITCODE){throw 'FirstContactTest compile failed'}
    & ./Intermediate/FirstContactTest.exe
    if($LASTEXITCODE){throw 'FirstContactTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/SatelliteTest.cpp /Fo:Intermediate/SatelliteTest.obj /Fe:Intermediate/SatelliteTest.exe
    if($LASTEXITCODE){throw 'SatelliteTest compile failed'}
    & ./Intermediate/SatelliteTest.exe
    if($LASTEXITCODE){throw 'SatelliteTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/TreatyTest.cpp /Fo:Intermediate/TreatyTest.obj /Fe:Intermediate/TreatyTest.exe
    if($LASTEXITCODE){throw 'TreatyTest compile failed'}
    & ./Intermediate/TreatyTest.exe
    if($LASTEXITCODE){throw 'TreatyTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/AssociationTest.cpp /Fo:Intermediate/AssociationTest.obj /Fe:Intermediate/AssociationTest.exe
    if($LASTEXITCODE){throw 'AssociationTest compile failed'}
    & ./Intermediate/AssociationTest.exe
    if($LASTEXITCODE){throw 'AssociationTest failed'}
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/DoorwayTest.cpp /Fo:Intermediate/DoorwayTest.obj /Fe:Intermediate/DoorwayTest.exe
    if($LASTEXITCODE){throw 'DoorwayTest compile failed'}
    & ./Intermediate/DoorwayTest.exe
    if($LASTEXITCODE){throw 'DoorwayTest failed'}
} finally {
    Pop-Location
}
