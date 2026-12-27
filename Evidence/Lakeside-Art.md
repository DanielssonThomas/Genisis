# Milestone 1.5 · Lakeside art review

27 December 2026 · GenisisEditor from the working tree on `architectural-review`, based on `2f8b1df`. This is a local review candidate. The earlier published set remains at `lakeside-assets` commit `a42bc4d`. Milestone 2 has not started.

[Compare the in-game frames and recordings](../Saved/Lake/Art15.html) · [Rebuild the models](../Art/Lakeside/README.md) · [Previous milestone](Lakeside.md)

## What the player sees

The two speakers and the hare should read clearly in motion and at village distance. The same models, materials and planted ground should work at a generated fireside. The concept remains the art target. A successful export or passing frame-time check does not imply artistic approval.

| Owner | Changes and checks |
| --- | --- |
| Art/Lakeside | Native Blender 5.3.1 files, authored from original ring profiles, remeshed volumes, sculpted relief, vertex paint and hand-keyed pose functions. Six adult builds and garment variants share the 17-bone rig. The hare has 12 bones. Work and conversation rules are unchanged. |
| Tools/Lakeside | Export, validate, reimport and capture. The full import expects ten valid poses. Inspect.py reopens the files to check rig links, mesh paint, UVs and action slots. The surface test checks the hand and forearm against the other forearm, opposite upper sleeve and shirt front. It evaluates deformed triangles on every authored frame in 15 cases. |
| Grove, Lakeside/Playback and Shore | Shared material and mesh families for ordinary fireside runs and the clearing. Palette regions use existing style IDs. Hares come from the revealed animal list. Work plans and resource counts stay in Storm. Only the fixture adds the specific tree pair, stacked deliveries, rope rectangle and finite quarry. |
| Atmosphere and StormView | Warmer daylight with directional fill, softer shadow filtering, more contact shading and less sharpening. Review cameras measure the actual viewport. No new player controls or changes to decision providers, schema, offline fallback, pathfinding or time progression. |

## Comparison method

The paired stills were captured from source before the refinement pass and again on the current build. Both use 1920 × 1080 Ultra, unlimited draw distance and the same camera transforms, time and scenario data. The local comparison page opens the full frames. Its independent reference image is the user's supplied concept. No concept pixels were used on models or game surfaces.

* **Clearing** uses seed 731 at 12:00 and 02:42. The paused close-up samples the gesture at 42%. The real-time film starts with both speakers at rest. It records the offline reply, the change in assigned jobs and the hare leaving the site.
* **Generated camp** uses seed 473 with eight residents. It calls Storm, village definitions and settle, then fixes the initial time at 285. It leaves positions, sites, resources, cover and visibility as generated. Both captures had initial simulation checksum `49bf3f30`. The uncharted lake view retains the normal map veil. The short running clip ends during the second line of conversation with no provider calls. Dialogue holds world time at 285 in this sample.
* **Standard environment** uses the project's independent `-GroveReview -EnvironmentReview` path at seed 731 with eight settlers. The fixture reveals the map and samples three lighting states on every tier without the Lakeside flag. All four tiers produced identical state sequences.
* **Motion** uses 1280 × 720. Live records wall-clock samples at 30 Hz. Other clips use fixed simulation steps. Orbit isolates each subject for a full turn. Turn keeps both people in the frame and uses the original paired camera. Earlier videos labelled Final are historical Milestone 1 clips, while Start15 identifies fresh pre-edit captures. Review15 identifies the current source captures.

## Corrections during review

The earlier exporter wrote independently rounded local and world rest transforms. The FBX SDK rejected several limb matrices. bind.py now normalizes the rigid bases and derives matching cluster transforms in double precision before serialization. The SDK accepted all ten files before and after axis conversion. UE logged ten valid bind poses in the full import and nine on the final people-only reimport with no warnings or errors in either import log.

An early folded pose crossed the shirt. Staggering the forearms cleared both layers. The first sleeve weighting exposed a patch of arm through cloth. The redesigned curved sleeve moves with the cuff and slides over the shirt as the upper arm rises. The hare's folded sole initially pulled the belly on extension. The moving foot now follows the hock independently of the continuous sculpted haunch. A higher camera angle keeps the near reeds out of the hare's individual turn. The first water capture showed the lakebed alone during shader warm-up. The review driver waits again after the first visible draw. The water now uses translucent depth fade, four noise scales, a view-dependent tint and per-pixel lighting with screen-space reflections where enabled.

## Reproduce

Use the engine and Blender versions in [the art README](../Art/Lakeside/README.md). Run from the repository root in PowerShell. Use another label to preserve these review files.

```powershell
$e = 'C:/Program Files/Epic Games/UE_5.7/Engine'
./Tools/Check.ps1
& "$e/Build/BatchFiles/Build.bat" GenisisEditor Win64 Development "-Project=$pwd/Genisis.uproject" -WaitMutex -NoHotReloadFromIDE
./Tools/Lakeside/Assets.ps1 -Family all
foreach ($mode in 'Stills','Garden','Field','Orbit','Turn','Live','Hare','FieldRun','Zoom','Fit','Winter','Swap','Pilot','Quarry','Angles','Click','Study','Bench') {
    ./Tools/Lakeside/Capture.ps1 -Mode $mode -Label Repeat15
}
./Tools/Lakeside/Capture.ps1 -Mode FieldBench -Tier 2 -Label Repeat15
foreach ($tier in 0,1,2) {
    foreach ($mode in 'Stills','Field') {
        ./Tools/Lakeside/Capture.ps1 -Mode $mode -Tier $tier -Label "RepeatTier$tier"
    }
}
./Tools/Captures.ps1 -Environment
```

All local logs and media are under `Saved/Lake` except the standard environment logs in `Saved/Environment`. The art archive contains the editable models, UE assets and generators. Use the working tree for the game integration. The comparison page needs the adjacent media folders.

### Windows playback

```powershell
& "$e/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$pwd/Genisis.uproject" -noP4 -platform=Win64 -clientconfig=Development -unattended -utf8output -map=/Game/Maps/Clearing -build -cook -stage -pak -archive "-archivedirectory=$pwd/Saved/Lake/Handmade" -NoCompileEditor
$game = "$pwd/Saved/Lake/Handmade/Windows/Genisis/Binaries/Win64/Genisis.exe"
foreach ($mode in 'Stills','Garden','Pilot','Field','Live') {
    ./Tools/Lakeside/Capture.ps1 -Game $game -Mode $mode -Label RepeatCook15
}
```

## Verification

* **Passed** · Tools/Check.ps1, GenisisEditor Win64 Development, the Blender reopen and clearance checks, the SDK and UE bind-pose checks, the 100 cm gauge, grip, skeleton and walk duration. Both the full and people-only imports logged zero warnings or errors. The portable check suite compiled Replay without a replay file.
* **Passed** · Fresh offline launches and matches on all 28 clearing and 13 generated-camp simulation checkpoints per tier. Resident 1, supply 2 and site 0 opened the correct inspector on Low through Ultra and in the variant swap. Each of these runs saved, read back and matched the snapshot in the isolated review library.
* **Passed** · All five quarry states, winter and summer fit sequences, alternate builds, character orbits, the 16-angle sweep, click recording, light isolation and full-zoom return. The 361-frame continuity check peaked at 0.372 excess luma at frame 46 against the existing threshold of 1.0. The wall-clock clip captured all 322 samples without repetition. The portable decision layer assigned the second job and the hare moved to (−6.87, 12.20).
* **Passed** · The fresh source storage check completed with zero provider calls. Both import logs are clean. The editor game logs contain the engine's two missing VisionOS launcher icon warnings.
* **Passed** · The Windows Development cook reported zero warnings and errors and contained all 42 Lakeside assets. Stills, Garden, Pilot, Field and Live launched from the new archive. All three selections and the disk check passed. The packaged film reached the same jobs and hare position with 322 of 322 samples. The standalone game has sharper shadows than the editor. Both ran the Ultra game preset. The editor log also applied engine ShadowQuality@1 after @3, while the package logged @3.
* **Miss** · One generated-camp frame exceeded the proposed 16.7 ms High target. The long frame occurred at 20.878 seconds of the run with a game-thread counter of 13.292 ms. These counters do not establish its cause.
* **Blocked** · No technical blocker remains for review. The aesthetic decision is pending.

## Performance

RTX 4070 SUPER, 1920 × 1080, uncapped DX12, offline. The fixed camera observes 1× play for 30 seconds. The first ten seconds warm the renderer. Timing columns list p50 / p95 / p99 / maximum milliseconds from the last 20 seconds. Speed is the world clock change divided by elapsed time, including conversation holds. Peak VRAM is device-wide and includes startup. The thread and GPU numbers overlap and should not be added.

| Scene | Frames | Peak MiB | Speed | Frame | Game thread | Render thread | GPU |
| --- | ---: | ---: | ---: | --- | --- | --- | --- |
| Clearing · Ultra · before | 5151 | 4102 | 1.0 | 3.796 / 4.958 / 5.432 / 6.709 | 1.144 / 1.794 / 2.391 / 4.088 | 3.76 / 4.966 / 5.376 / 6.304 | 3.384 / 4.603 / 4.988 / 5.972 |
| Clearing · Ultra · after | 4753 | 4000 | 1.0 | 4.124 / 5.065 / 5.437 / 6.498 | 1.198 / 1.599 / 2.325 / 3.185 | 4.049 / 5.011 / 5.324 / 6.028 | 3.658 / 4.745 / 5.016 / 5.465 |
| Camp · High · after | 6340 | 3879 | 0.55 | 3.101 / 3.964 / 4.338 / 21.104 | 1.153 / 1.653 / 3.518 / 13.292 | 3.021 / 3.921 / 4.188 / 4.885 | 2.702 / 3.672 / 3.902 / 4.257 |

The Ultra clearing cost an extra 0.328 ms at the median (+8.6%) and 0.107 ms at p95 (+2.2%). Both runs sustained the requested 1× simulation rate. The generated camp uses High and a different camera. Read its results as a separate sample. The camp clock stayed at 285 for the first 3,090 samples during the opening exchange, then advanced to 296. That averages 0.55×. Its worst frame was 21.104 ms, above 16.7 ms.

## Artistic review still required

The strongest visible changes are the separate fingers, continuous hare silhouette, rounded boughs and the transparent bank. The concept still has greater variation in the oak crown, denser edge planting and a softer transition from cheek to beard. Compare the close views at native size, especially at the sleeve seam, hair part and moss edge. The finite quarry repeats a rotated ledge mesh. The distant crowns are simplified. Low omits the necklace and has lighter ground cover. Reflections depend on the tier and what is in view.

The surface test covers the specified regions and sampled animations. Other garment interactions and transitions may still clip. Existing specialized work, load, sleep, combat and unclothed poses retain the procedural rendering path where the new skeleton has no corresponding clip. The ordinary recording covers the conversation at an early camp. Expanded task choreography, new selection mechanics and new construction phases are outside this review.

No artistic approval is implied. Testing did not cover long sessions, every generated seed, an active local language model, late-settlement rendering or other hardware. The comparison uses a single run per configuration. Numbers include no model load. Do not extrapolate the performance of the eight-person camp to a 30-person settlement.

