# Genisis

Run PowerShell from the repository root with UE 5.7.4 and Visual Studio 2022 C++ installed. Close any Genisis editor before rebuilding.

```powershell
$engine = (Get-ItemProperty 'HKCU:/Software/Epic Games/Unreal Engine/Builds').'5.7' + '/Engine'
& "$engine/Build/BatchFiles/Build.bat" -ProjectFiles "-Project=$pwd/Genisis.uproject" -Game -Engine
& "$engine/Build/BatchFiles/Build.bat" GenisisEditor Win64 Development "-Project=$pwd/Genisis.uproject" -WaitMutex -NoHotReloadFromIDE
& "$engine/Binaries/Win64/UnrealEditor.exe" "$pwd/Genisis.uproject" -NoLiveCoding
```

Press Alt+P in Clearing. Check Saved/Logs/Genisis.log for UEDPIE_0_Clearing and the world entering play.

## Setup record

Axiom Core v2 d15781e31eddd539d9e4401082613640931a6444. Empty master renamed main. UE 5.7.4 CL 51494982, MSVC 14.44.35217 and SDK 10.0.22621.0. Project generation passed. Live Coding blocked the first build. Disabling IDE hot reload for this build passed.
[2026.12.24-10.39.50:283][  2]LogWorld: Bringing World /Game/Maps/UEDPIE_0_Clearing.Clearing up for play (max tick rate 0) at 2026.12.24-12.39.50
[2026.12.24-10.39.50:304][  2]PIE: Server logged in
[2026.12.24-10.39.50:305][  2]PIE: Play in editor total start time 0.137 seconds.

## First Storm

Launch with the editor command above plus -game -windowed -ResX=1280 -ResY=720. Click a letter to inspect. Use arrows to pan, scroll to zoom, Space to pause, 1/2/3 for 1x/4x/16x. D immediately resets to seed 731 and R starts random weather and terrain. Gold counts show loose wood. Six units and 180 work seconds finish a roof. A pole counts for three units.

Run from a VS 2022 x64 developer prompt after building:

    cl /nologo /EHsc /std:c++20 Tools\StormTest.cpp /Fo:Intermediate\StormTest.obj /Fe:Intermediate\StormTest.exe
    Intermediate\StormTest.exe

### Frame baseline

Run once from project root in PowerShell with the editor closed. Open Saved/Storm.utrace in Unreal Insights and select the game frames between storm seconds 300 and 540. The run exits after 720 simulated seconds.

    & 'C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe' "$pwd/Genisis.uproject" -game -windowed -ResX=1280 -ResY=720 -StormTrace '-trace=cpu,frame,gpu' "-tracefile=$pwd/Saved/Storm.utrace" -NoLiveCoding -unattended

The first run used the top-down HUD at 16x. Inspect Saved/Logs/Genisis.log for Storm t= lines. Solo and willing fixtures set social preference to zero and one respectively. Interruption forces helper exhaustion mid-haul.

Limitations: the view uses flat symbols and the simulation uses direct travel over open ground. Resource search is local and has no persistent terrain discovery. Memory tracks totals and the latest successful joint haul as helper. A helper can build a separate roof despite a reservation. Next check: inspect a helper after a later meal and compare their retained haul time against the feed.

[2026.12.24-10.43.41:483][317]LogTemp: Display: Storm t=60 roofs=0 pairs=2 wetA=0.00
[2026.12.24-10.43.45:526][550]LogTemp: Display: Storm t=120 roofs=0 pairs=2 wetA=0.00
[2026.12.24-10.43.49:276][871]LogTemp: Display: Storm t=180 roofs=0 pairs=2 wetA=0.00
[2026.12.24-10.43.53:821][998]LogTemp: Display: Storm t=240 roofs=0 pairs=2 wetA=0.00
[2026.12.24-10.43.57:569][310]LogTemp: Display: Storm t=300 roofs=0 pairs=2 wetA=0.01
[2026.12.24-10.44.01:318][687]LogTemp: Display: Storm t=360 roofs=2 pairs=2 wetA=0.70
[2026.12.24-10.44.05:070][ 30]LogTemp: Display: Storm t=420 roofs=2 pairs=2 wetA=0.89
[2026.12.24-10.44.08:819][375]LogTemp: Display: Storm t=480 roofs=3 pairs=2 wetA=0.83
[2026.12.24-10.44.12:570][746]LogTemp: Display: Storm t=540 roofs=5 pairs=2 wetA=0.59
[2026.12.24-10.44.16:320][ 97]LogTemp: Display: Storm t=600 roofs=5 pairs=2 wetA=0.35
[2026.12.24-10.44.20:071][470]LogTemp: Display: Storm t=660 roofs=6 pairs=2 wetA=0.11
[2026.12.24-10.44.23:819][908]LogTemp: Display: Storm t=720 roofs=7 pairs=2 wetA=0.00
