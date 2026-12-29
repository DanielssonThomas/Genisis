# Gameplay gallery

[![Settlers in teal and yellow stand along paths between timber homes around a campfire.](village.jpg)](village.jpg)

A clearing connects the homes in a 30-settler village. [Full village view](village.jpg)

[![A settler in a yellow tunic holds a small cup beside a grassy path. A log lies beside a wooden platform in the background.](street.jpg)](street.jpg)

A settler holds a cup near a building site before the first roof goes up. [Full street view](street.jpg)

[![A green outline marks Anika between two beds. The Chronicle is on the left and her Body panel is on the right.](chronicle.jpg)](chronicle.jpg)

The Chronicle lists the village’s choices from Day 1. At 00:02 on Day 2, Anika’s Body panel shows 37% hunger and 8% fatigue. [Read the panels at full size](chronicle.jpg)

## Capture notes

[Source revision acd13f3](https://github.com/DanielssonThomas/Genisis/commit/acd13f39c44989cf473c1cc7b593c63bf30816f9) · Unreal Engine 5.7 · GenisisEditor Win64 Development · 29 December 2026 (UTC)

All three offline, offscreen captures at a fixed 30 fps retain the full 1920 × 1080 frame. JPEG quality is 90 for the village and street and 94 for the interface. All names and events come from the simulation.

- **Day · Village** at 15:37:02 UTC. PNG 3,808,476 bytes, JPEG 527,946 bytes.
- **Early · Street** at 15:50:03 UTC. PNG 3,177,709 bytes, JPEG 337,791 bytes.
- **ObserverCheck · Chronicle** at 15:46:22 UTC. PNG 2,290,060 bytes, JPEG 336,918 bytes.

The [album camera](../../Source/Genisis/Release/FieldTrial.inl) pauses the simulation after the lead-in.

- **Village** · Seed 44, 7,650 steps. Frame 236 looks at the center with zoom 10, pitch 51° and yaw −15°. An independent repeat at 15:39:20 showed the same homes, paths, settlers and fire. Both runs reported 30 settlers, 30 roofs, t=6941 and save checksum 2477ab90.
- **Street** · Seed 473, 260 steps. Frame 180 follows the first settler with zoom 65, pitch 26° and yaw −15°. The scene has eight settlers and zero roofs at t=237.
- **Chronicle** · The [observer check](../../Source/Genisis/StormView.cpp) advances eight settlers on seed 731 for 720 steps, selects the third settler and presses period, F, K and Tab. It filters the previous day’s choices and captures frame 235 at t=721 with follow, inspector and timeline active.

### Reproduce

From the repository root in PowerShell 7, use fresh [capture](../../Tools/Release/Capture.ps1) labels and a new observer profile.

~~~powershell
./Tools/Release/Capture.ps1 -Label Gallery198Day -Scene Day -Camera Village -Rate 1 -Tier 2 -Album
./Tools/Release/Capture.ps1 -Label Gallery198Repeat -Scene Day -Camera Village -Rate 1 -Tier 2 -Album
./Tools/Release/Capture.ps1 -Label Gallery198Early -Scene Early -Camera Village -Rate 1 -Tier 2 -Album

$editor = 'C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe'
$out = New-Item -ItemType Directory -Path "./Saved/Validation/ObserverCheck"
& $editor "$PWD/Genisis.uproject" -game -NoLiveCoding -OfflineLock -NoVSync -NoSound -NoSplash -NoAnalytics `
    -unattended -windowed -RenderOffscreen -ForceRes -ResX=1920 -ResY=1080 -ObserverCheck -RateCheck `
    -UseFixedTimeStep -fps=30 "-UserDir=$out/Profile" "-abslog=$out/ObserverCheck.log"
~~~
