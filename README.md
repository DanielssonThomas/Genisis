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

Launch with the editor command above plus -game -windowed -ResX=1280 -ResY=720. Click a person to inspect. Use arrows to pan, scroll to zoom, Space to pause, 1/2/3 for 1x/4x/16x. D immediately resets to seed 731 and R starts random weather and terrain. F3 shows the detailed work and material counts. Six units and 180 work seconds finish a roof. A pole counts for three units.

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

## Visual review · Milestone 1.5

Play in the editor or launch from the repository root with the PowerShell engine variable above.

    & "$engine/Binaries/Win64/UnrealEditor.exe" "$pwd/Genisis.uproject" -game -windowed -ResX=1280 -ResY=800 -NoLiveCoding

Use the arrows to pan, Q/E to orbit, Page Up/Down to tilt and the wheel to zoom. Hover or click a person to inspect them. Click open ground to clear the selection. Space pauses. H hides everything, including the inspector. F3 toggles the detailed observer. D and R still restart the world.

### Recreate the visual review

Append -GroveReview to the launch command. The game advances a fresh seed 731 simulation to 595 seconds for daylight and 361 seconds for rain, pauses and captures three distances for each, then the HUD and debug views. Look in Saved/Screenshots/WindowsEditor for GroveSun and GroveRain numbered 0 (close), 1 (middle), 2 (wide), plus GroveHUD.png and GroveDebug.png. The two weather states have different shelter progress. Use -StormCheck instead for continuous play with scripted pause, pan, zoom and helper selection.

The runtime generates flat-shaded meshes from Source/Genisis/Facets.h and Grove.cpp. The material lives in Content/Art/Meadow.uasset. Tools/Meadow.py regenerates this asset in the Unreal Python editor. Keep the material in the cook when packaging. Vegetation uses instanced meshes with distance culling. The eight settlers share a boot mesh and use individual clothing and hair. The pond is visual geometry. Movement still uses the original open-ground simulation, so scenery can intersect travel routes.

### Review notes

The six 1280 × 800 game captures use the same simulation code as regular play. Compare the pale clearing, faceted green crowns, teal water, soft shadows and charcoal/mint controls with the supplied town image. Here there is a small woodland camp with fewer human-made landmarks. Distant shelter silhouettes repeat. Character joints and eye shapes look angular up close. The pond has a stone bank and static highlights. Rain streaks are more legible from above than at face height. Tree crowns automatically clear the central sightline at close zoom and can pop back into view.

The Win64 Development Editor build and standalone StormTest passed. At 1920 × 1080 the eight-settler -StormCheck run selected D at 600s, retained the haul with C at 25s and ended with five roofs and two pairs at 720s. The local CSV profile (13,209 positive frame samples, 100% requested screen percentage, VSync off, 16x play with pauses) averaged 291 FPS, p95 4.21 ms, p99 4.67 ms, maximum 237.47 ms. Frames over 100 ms included screenshot readbacks. This short editor smoke predates close-camera tree clearance. The packaged 30-person controlled inference benchmark remains outstanding. Do not extrapolate these figures to that workload.

Visual review is the gate for Milestone 2.

## Milestone 2 · Village

Use the editor build and standalone game command at the top. The new clearing screen opens before time starts. Pick a biome with B, roll the seed with R or change it with Left/Right. Press 1, 2 or 3 for one, eight or thirty adults. The +/- keys change the count one at a time. E selects identical starting stat ranges. Choose a settler with brackets. Use Up/Down to select a field and comma/period to cycle values. L locks the selected profile, V rerolls it. F6 saves the preset and F7 restores it. Enter launches the current roster. D loads the original eight-person demo with its preserved behavior. Use a new roster to exercise the full village rules.

### Play and inspect

- Space pauses. 1 / 2 / 3 choose 1× / 4× / 16×. N returns to setup. D and R restart immediately. Save an important camp first.
- F2 opens the observer. Brackets change the person. F centers the camera and Tab chooses the second participant. Pause and press F4 in the panel for the personal editor. Edits record an event. Press L to unlock a locked row.
- T calls a storm. C cycles clear, rain, wind and cold. I changes intensity. The observer sees the next change. The experimental context and personal graph remain disabled.
- Select nearby participants with brackets and Tab. Y attempts a lesson with actual trial supplies. J starts joint design if the first knows joinery and the second knows masonry. X interrupts. A offers an apology, O invites, P proposes a site, G offers food. Consent, distance, current activity and materials still matter.
- Shelter parameters are in Config/Shelters.txt. The columns are ID, sticks, stone, fibre, capacity, footprint in metres, protection, comfort and taste tag. Retain the IDs and order. The initial gathering loop assumes six wooden units. Templates affect upgrades. Use safe finite numbers and positive room capacities.

### Saves

F5 saves to Saved/Worlds/Camp. F9 restores a paused world. The versioned world.txt checkpoint owns simulation state and references. Per-person state, techniques, ties and memory are exported beneath the seed and stable ID. SOUL.md is read on reload. Preserve [offline] and [/offline] and all five keys. Giving, forgiveness and sociability are in [0,1], colour is in [-1,1], and consent is 0 or 1. Follow the lowercase keys in the file. The loader reports invalid entries and keeps the running world. Saving preserves an existing SOUL.md. Back up the entire Camp folder to keep multiple worlds. A reused seed and ID in this slot shares that editable file.

### Reproduce the checks

From the VS 2022 x64 developer prompt at the repo root, after building:

    cl /nologo /EHsc /std:c++20 Tools\VillageTest.cpp /Fo:Intermediate\Village.obj /Fe:Intermediate\Village.exe
    Intermediate\Village.exe

Use -RosterCheck with the standalone editor command to reproduce the new-world screenshot. Use -VillageCheck to repeat the joint-design disk test in Saved/Worlds/Regression, then start a 30-person seed 731 wetland trial in heavy rain at 16×. Read the Village gate and Village totals lines in Saved/Logs/Genisis.log. The game writes VillageCheck.png in Saved/Screenshots/WindowsEditor and quits at 1200 simulated seconds. The disk test intentionally edits and repairs a test personality in the Regression slot.

At second 1,200 the 30-person run finished with 27 roofs and nine joint hauls. The 134 flood diversions include repeat diversions. There were 92 personal technique unlocks, six improvements, 121 recorded interactions or commitments and three active jobs. Three roofs were unfinished. The first resident got soaked, changed course twice, completed a roof and ended at 30% wetness. Event 20 records person 2 carrying with person 1 at second 11. The helper retained that time after other events filled the ring. The scripted test separately proved a blocked route redirected a hungry settler to forage.

Tools/CampTrial.cpp can be compiled with the same command as VillageTest using CampTrial as the output name. It simulates the same weather for 1, 8 and 30 people and checks a checkpoint at second 600. The one-person run had a roof and six personal unlocks at 1200 seconds. The eight-person run had seven roofs, three joint hauls and 17 unlocks. VillageTest separately runs the solo scenario to second 4800, checking cooked food, a dry hut, recovery and an independent path through the six essential discoveries.

Scope of this check: eight-person regression, selected social and save cases, a solo survival run, initial supply access for twelve seeds per biome with thirty adults, and one live wetland run. Travel uses direct local steering with a wetland detour. The wider terrain is available to the camera. Most autonomous trips stay close to the starting area. The inspector displays the observer's social record. The simulation has no connected model. This check is separate from the packaged performance and long-run verification in Milestone 4.
