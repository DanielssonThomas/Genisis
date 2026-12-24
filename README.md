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

### Observer regression and demo results

For the in-game check, run the frame baseline command with -StormCheck instead of -StormTrace and StormGate.utrace as the trace name. Allow the game to control the pointer during this check. It sends key events through the player controller and clicks a helper at 600 seconds. Compare Saved/Screenshots/WindowsEditor/Observer12.png and Observer24.png for the paused pan and zoom. Observer10008.png should show the selected helper and their retained partner and delivery time. Weather180/360/540.png show the weather transitions.

Seed 731, eight autonomous settlers, no overrides. D accepted C's bed offer at 1s, reached the pole at 14s and finished the delivery at 25s. Trust rose from .50 to .65. D then chose berries and ate at 32s. At 600s, after drinking at 575s, D still reported helping C at 25s. C's roof was available, but D was exposed while seeking food. Only five roofs were complete by the end. Guest places can reduce the need for separate roofs.

The camera uses a top-down HUD over passable ground. The observer sees the whole clearing. Each settler discovers nearby sources independently. The helper keeps the latest successful haul, with no long-term event archive. The trace is an editor baseline at accelerated speed.
[2026.12.24-10.52.49:409][ 10]LogTemp: Display: Observer frame=12 t=0 rate=0 focus=0.00 zoom=14.00 selected=A target=-1 helped=-1 at=0 last=
[2026.12.24-10.52.49:504][ 22]LogTemp: Display: Observer frame=24 t=0 rate=0 focus=0.87 zoom=16.80 selected=A target=-1 helped=-1 at=0 last=
[2026.12.24-10.52.53:298][538]LogTemp: Display: Storm t=60 roofs=0 pairs=2 wetA=0.00
[2026.12.24-10.52.57:049][200]LogTemp: Display: Storm t=120 roofs=0 pairs=2 wetA=0.00
[2026.12.24-10.53.00:799][697]LogTemp: Display: Storm t=180 roofs=0 pairs=2 wetA=0.00
[2026.12.24-10.53.04:550][305]LogTemp: Display: Storm t=240 roofs=0 pairs=2 wetA=0.00
[2026.12.24-10.53.08:298][869]LogTemp: Display: Storm t=300 roofs=0 pairs=2 wetA=0.01
[2026.12.24-10.53.12:049][436]LogTemp: Display: Storm t=360 roofs=1 pairs=2 wetA=0.73
[2026.12.24-10.53.15:799][ 30]LogTemp: Display: Storm t=420 roofs=2 pairs=2 wetA=1.00
[2026.12.24-10.53.19:548][588]LogTemp: Display: Storm t=480 roofs=3 pairs=2 wetA=1.00
[2026.12.24-10.53.23:300][194]LogTemp: Display: Storm t=540 roofs=5 pairs=2 wetA=0.91
[2026.12.24-10.53.27:049][837]LogTemp: Display: Storm t=600 roofs=5 pairs=2 wetA=0.67
[2026.12.24-10.53.27:069][846]LogTemp: Display: Observer frame=10008 t=600 rate=0 focus=0.87 zoom=16.80 selected=D target=3 helped=2 at=25 last=drank
[2026.12.24-10.53.30:865][496]LogTemp: Display: Storm t=660 roofs=5 pairs=2 wetA=0.43
[2026.12.24-10.53.34:616][167]LogTemp: Display: Storm t=720 roofs=5 pairs=2 wetA=0.19
