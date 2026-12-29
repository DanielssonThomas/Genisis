# Lakeside clearing · graphics milestones 0 and 1

These are the original Milestone 1 notes. Use the [recovery handover](M1-Recovery.md) for the active Blender 5.3.1 workflow, baseline checks and known defects.

27 December 2026 · architectural-review at 2f8b1df0acb8030559b0bdea1ac400254f3d9206 plus the existing working tree. This checkout already had source, art, config, UI, tests and README work in progress. The comparison uses the running checkout with instrumentation before the new look, not HEAD, an old build or historical screenshots. No history or user changes were reset.

[Open the local review](../Saved/Lake/Review.html) · [Blender pipeline, provenance and rollback](../Art/Lakeside/README.md)

## Ownership and boundary

The player can follow a work proposal and the hare's escape at the water's edge, click subjects and pull back to see the village and the whole world. Only the opt-in scenario uses the new art family and finite bank. The shared observer now reaches 0.16 zoom and displays civil time from the 720-second day. Sun direction, camera-dependent shadow reach and near-ground detail falloff affect the shared renderer.

| Owner | Reuse and change | Failure check |
| --- | --- | --- |
| Storm, Community and Lakeside/Scenario.h | Existing delegation, work plans, flight, resource trip and site records. The scene seeds a real question, one known source and five delivered logs. The offline reply and animal movement use game rules. | WildlifeTest runs the exchange twice through a save, checks both jobs, movement, tool gate, final exhaustion and invalid stock. |
| Journal and VillageFiles | Schema 16 serializes bankStone. The older layout defaults to −1 for ordinary renewable stone. A separate Lakeside/Camp library avoids replacing campaign saves. | Schema 15 round trip, reload after each quarry take, disk save/read and snapshot equality, ordinary storage gate. |
| Grove, Atmosphere, Lakeside/Playback and Shore | Grove consumes carried stock, work, animal positions and dialogue turns. Single-node sequences, leader pose, instanced foliage, shadows and cover do no simulation work. | Snapshot guards around sync, same scene with an alternate cast and tree, graded zoom, daylight, contact and fit studies. |
| StormView, UI/WorldInspection and Lakeside/Review | Existing controller picking, inspector, camera and HUD. Review options script actual input and viewport capture. No new picking framework. | Direct click on resident 1 beside resident 0 and the hare, supply 2, site 0. Check selected ID and zero calls. |
| Decision layer | Existing rules and offline lock. No provider changes or gesture calls. | Live log goes from one line and jobs 2,0 to two lines and jobs 2,1. The hare moves from (−12.54, 3.97) via (−9.74, 8.11) to (−6.87, 12.20). |

The initial pose for still studies samples the gesture at 42%. Normal play and the moving films start at rest. The hare was moved from (−12.18, 3.92) in the baseline to (−12.54, 3.97) to put its escape beside the stone shelves. The comparison keeps the camera transforms and clock fixed. The regular site system still owns all deliveries and building progress. There is no new building phase or selection system.

## Reproduce

PowerShell at the repository root with UE 5.7.4, Visual Studio 2022, Blender 4.3.2 and FFmpeg on PATH for video. Measured on Windows, MSVC 14.44, SDK 10.0.22621 and RTX 4070 SUPER. For a source run with manual controls see [Lakeside review](../docs/validation.md#visual-and-asset-review).

```powershell
$e = 'C:/Program Files/Epic Games/UE_5.7/Engine'
$p = "$pwd/Genisis.uproject"
./Tools/Check.ps1
& "$e/Build/BatchFiles/Build.bat" GenisisEditor Win64 Development "-Project=$p" -WaitMutex -NoHotReloadFromIDE
./Tools/Lakeside/Assets.ps1 -Family all
./Tools/Lakeside/Capture.ps1 -Mode All -Label Repeat
foreach ($tier in 0,1,2) { ./Tools/Lakeside/Capture.ps1 -Mode Stills -Tier $tier -Label "Test$tier" }
& "$e/Binaries/ThirdParty/Python3/Win64/python.exe" Tools/Lakeside/Measure.py Saved/Lake/BeforeBench Saved/Lake/RepeatBench
& "$e/Binaries/Win64/UnrealEditor.exe" $p -game -NoLiveCoding -OfflineLock -StorageCheck -unattended -NoSound
& "$e/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$p" -noP4 -platform=Win64 -clientconfig=Development -unattended -utf8output -map=/Game/Maps/Clearing -build -cook -stage -pak -archive "-archivedirectory=$pwd/Saved/Lake/RepeatPackage" -NoCompileEditor
$game = "$pwd/Saved/Lake/RepeatPackage/Windows/Genisis/Binaries/Win64/Genisis.exe"
foreach ($case in 'Stills','Live','Pilot','Quarry','Swap','Winter') {
    ./Tools/Lakeside/Capture.ps1 -Game $game -Mode $case -Label RepeatCook
}
```

Stills and Swap move the pointer for click tests. Run them sequentially. The label prefixes files under Saved/Lake. Use a fresh label to keep prior takes. Live writes raw samples before encoding, so allow several GB for a complete run. The review files use Before, Final and Pack. Keep the historical Before files for comparison. Regenerating the current renderer cannot recreate them.

## Capture protocol

Seed 731, clear weather, no provider, noon at tick 360, 02:42 at tick 81. Manual exposure, physical exposure disabled, −2.1 bias. Unlimited scenery distance for automated captures. Tier 3, effects 31. Baseline and final are 1920 × 1080 for stills. Motion is 1280 × 720 at 30 fps, with sound disabled.

| Shot | East, south in m | Zoom | Tilt | Yaw |
| --- | --- | ---: | ---: | ---: |
| Close and Night | −12.45, 3.20 | 69 | 26° | 0° |
| Village and NightVillage | −12, 2.70 | 14 | 47° | −28° |
| Valley and NightValley | 0, 0 | 0.16 | 81° | 0° |
| Exchange, additional low angle | −12.5, 3.30 | 70 | 18° | 7° |
| Study | −12.45, 3.20 | 5.4 | 55° | 0° |

Zoom is a cosine-eased round trip, logarithmic in distance. Film, Hare, Click and Zoom use fixed steps and synchronous readbacks. Live samples the real running viewport by wall clock. The source Live capture obtained 322 of 322 samples without repetition. Frame 92 of Hare is a useful airborne weight check. The real-time film ends as the hare passes under a tree. The tracking close-up keeps it in view.

## Measured result

Uncapped, same village camera and settings, 1× offline. First ten seconds excluded, then twenty seconds of frame data without screenshot readback. Wall intervals use consecutive HUD timestamps. CPU columns use Unreal game and render thread counters, GPU uses RHI frame cycles. These counters overlap. VRAM is the highest whole-device used memory reported by nvidia-smi sampled about once a second during the process including startup. These are single runs, so memory differences should not be attributed to individual assets.

| Milliseconds | Before p50 | p95 | p99 | After p50 | p95 | p99 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Frame | 4.675 | 5.475 | 5.942 | 3.733 | 4.634 | 5.017 |
| Game | 1.062 | 1.496 | 2.202 | 1.111 | 1.514 | 2.270 |
| Render | 4.655 | 5.398 | 5.824 | 3.689 | 4.608 | 4.918 |
| GPU | 4.404 | 5.032 | 5.384 | 3.386 | 4.285 | 4.580 |

Before had 4,232 samples and 3,960 MiB peak, after had 5,252 and 3,955 MiB. Both advanced at 1.000× with zero provider calls. Time spent in the game thread is similar and the longest median counter is the render thread. This is a measurement of one two-person shot.

## Why detail disappeared

- **Overview shadows.** Compare StudyB/Lit and StudyB/LongShadow at about 111 m. Increasing only the cascade distance scale restored cast shadows. Disabling them reproduced the ungrounded look. FinalStudy/Lit retains normal overview shadows by expanding the light range with the camera. The distant cap is 550 m on High and Ultra, 300 m on the other tiers. Full-map distance exceeds that range. Close ground contact is centred on the two settlers and hare, fades during flight and has no fixed sun direction. There is no second directional shadow layer.
- **Vertical bands.** FinalSampling/Valley puts the former high frequencies back on the four-metre grid. Thin stripes return. FinalUniform/Valley removes the pigment field and the stripes disappear. The fix attenuates fine pigment before coarse resampling. The ground material evaluates fine grain in world coordinates with screen derivative filtering. It does not depend on camera space or a tiled image mip chain.
- **Horizontal bands.** FinalRelief/Valley re-enables the short axial height waves and reproduces horizontal stripes even with the new pigment. Fading the short waves before coarse cells removes their repeating normal variation. The underlying Watershed regional gradient remains, including the regular spacing of the rocky uplands. The wide view still shows the square world boundary. A foreground canopy can obscure the conversation from some village angles, particularly from behind the oak.
- **Other controls.** Study captures base colour, unlit, world normals, full lighting, lighting only, no shadows, no fog, no postprocessing and +4 mip bias. Mip bias did not repair the original issue. Disabling postprocessing changed brightness considerably. The same ground edges meet on identical sampled coordinates across the 30, 75 and 400 cm steps. The mesh is contiguous. No crack was evident at those changes in the normal and moved views. The 12 m translation and 49° orbit keep the colour features attached to the ground.
- **Near to far.** Cover supplies trail wear, grass density and ground pigment. The same pigment drives roughness. Fine blades recede from 24 to 58 m and sprays from 46 to 102 m. Distance presets still act independently. The 960-pixel greyscale studies show distinct head, shoulder, ear, tree and boot shapes. The finer cord and small stones require closer inspection.
- **Zoom regression.** The observer cleared the spruce during a manual pullback while a conversation was still active. The original film in SprucePop.mp4 reproduces this at frames 56 and 307. The clearing now restricts that sightline adjustment to the near view. Tools/Lakeside/Continuity.py checks for unusual single-frame luma changes along this specific path and flags both old frames. Peak excess luma change dropped from 1.849 to 0.245. The spruce stayed visible through both directions in the new recording. I saw no abrupt pale ring or whole patch disappearing in this run. The check complements visual inspection and cannot rule out every kind of shimmer.

## Checks and boundaries

**Passed**

- Tools/Check.ps1 completed, including the extended WildlifeTest, save migration and soak. Replay compiled without a separate external replay file. The editor built from source. The offline storage gate logged PASS with zero provider calls.
- Pilot before bulk conversion, same-path reimport and cooked playback. The early proof used ProofB and CookedPilot. The final package uses Lakeside and Pack. The metre gauge, 17 bones, Head index 4, valid HandR attachment, separate cord and one-second cycle were verified in source and packaged logs. The Blender exporter checks planted boot positions within 0.02 cm. The two eye regions have explicit weight assertions.
- Source and packaged click and disk checks, matched daylight and night stills, gesture, movement, summer and winter fit, alternative builds, spruce replacement and quarry depletion. Four quality tiers passed all three inspector checks and disk equality. Source and swap began with the same snapshot checksum e1ce158e. In Quarry the driver exercises the extraction rule directly to isolate the five visual states. The portable test exercises study and live job completion.
- Full Win64 Development cook and execution from the archived game. The pilot ran with only the Windows and System32 directories on PATH. The package contains no Blender or FBX files, Python runtime or art scripts. It retains the pre-existing Config/Voice.py for optional speech, disabled here. The editor import reports mismatched relative matrices on Blender's initial bind poses. The FBX SDK reconstructed and validated all ten poses. This warning is still present on import.

**Failed during development and fixed**

An initial black skeletal material required explicitly assigning the updated material slot. An inherited mirrored hind foot weight displaced an eye during flight. The first wall-clock camera sampled correctly but reset its framing between samples. These were corrected before capture. The wide-view spruce issue is covered by the zoom regression check above.

**Blocked**

No required local tool was unavailable. Art direction approval remains with the player.

**Untested or outside this review**

A separate computer without the authoring applications installed, Shipping configuration and every possible camera angle were not tested. No model was invoked. This two-person fixture does not establish late-settlement performance. It uses existing procedural work, sleep and unclothed representations for activities beyond the opening. The optional pendant is fitted by weights and omitted on Low or at 18 m. The cord has no cloth simulation. The site uses existing delivered timber and stakes. The concept's partly constructed house, broad ecosystem redesign, new picking system and full activity library are later work.

