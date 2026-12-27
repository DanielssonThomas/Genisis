# Wildlife 3.2 · Bear, boar and deer

**Independent review passed.** The owner approved all three designs and current animation implementations. The accepted wildlife is frozen at `art/m3.2-wildlife` (`a1624f7`). See the [protected inventory and recovery procedure](../Art/Wildlife/README.md) and [Craft 3D handover with approved frames](Wildlife-lessons.md).

## Deferred engineering

The following work is recorded for future planning. None is part of the freeze.

- Physical separation and collision between wildlife and nearby actors.
- Interaction distances and attack reach.
- Synchronous asset loading on first discovery.
- Reduced geometry LODs.
- Investigation of the remaining bear FBX bind-pose warning.
- Future deer ecology and hunting integration.

## Original review record

[Open the fieldbook](../../Genisis-M32/Saved/Wildlife/Review/index.html) · [Watch the 2:18 film](../../Genisis-M32/Saved/Wildlife/Review/Wildlife.mp4) · [Launch Windows Development](../../Genisis-M32/Saved/Wildlife/Windows/Genisis.exe) · [Authoring guide](../Art/Wildlife/README.md) · [Craft 3D handover](Wildlife-lessons.md)

The Saved links require the original sibling `Genisis-M32` checkout and its local review outputs. The seven approved stills in the handover are tracked in Git. Keep Windows intact. For offline play launch `./Saved/Wildlife/Windows/Genisis.exe -OfflineLock`. Start a new Campfire world to see the new deer population. Hover for gold, click for mint, cycle targets with Z and press F to follow. No Milestone 3.1 or 4 work.

## What to inspect

- The opening six seconds and seconds 30–36 are archived M3 comparisons. The bear, boar and deer studies start at 6, 36 and 60 seconds. Each begins with an orbit. At +8 s watch loading, walking, stalking and turning. At +12 s look at travel, escape, takeoff and landing. At +16 s check muzzle height. At +19 s watch the rest, rise, threat and defense sequence. The last second is a rush or escape preview. These controlled takes use the playable renderer and forced poses.
- At 84 and 96 seconds compare the cast at Ultra and Low. At 108 seconds follow real wildlife from a seed 473 settlement with four people. At 123 seconds follow a settler in that camp. These two chapters use generated actors, unchanged sim decisions, ordinary lighting and automatic camera directions. The [field log](../../Genisis-M32/Saved/Lake/Game16/log.txt) shows bear 4 attacking, fleeing and charging, boar 9 roaming then fleeing, and deer 31 fleeing then roaming. Time can hold during encounters.
- The HTML review also has 48 independently rendered angles per Blender model, actual game stills, original comparisons, hover and selected screens, frame stepping, clip loops and 24 poses per species. The deer orbit passes behind a tree briefly. The Blender scrubber gives an unobstructed view.

**Artistic judgment.** The most successful change is the outline at village zoom. The boar carries its weight forward and the doe's pale throat, ears and flag remain legible. The bear has a recognizable head and a much more convincing weight-bearing stance. Its upper-leg join and the boar's cheek locks still look more constructed than the hare. The reviewer accepted these designs and motions as delivered.

## Ownership and preservation

The clean review/motion-3 baseline was 69526a7. The original architectural-review worktree had unrelated edits. Both worktrees were left intact. Local checkpoints include fa84b6a for the failing regression and matched cameras, 087a0e2 for the first experimental bear, and 571b047 for the complete runtime and assets. The experimental bear lacks a saved UE skeleton and is useful only for source comparison. The reviewed work was subsequently bundled on main at a1624f7.

Axiom doctor found enabled 1.0.1-win.1, a matching Core v2 prompt and cache, AX-01 through AX-09 and all six skills. Context, design, verify, diagnose and knowledge were loaded. No worker was used. Trusted SessionStart and PreToolUse handlers were listed. The doctor returned enforcement not_run. Craft 3D's index, checks, delivery, Blender, motion, Unreal, presentation, intake, Genisis style, cases and recovery were read. Visual anchors included the supplied sheet, animals, settlers, baseline, bound and shoulders references plus earlier game captures. No changes were made to either installation.

The portable simulation appends deer to the existing species IDs, using a deterministic subset of slots previously assigned to hares. Bear and boar spawn slots, trap rules, yields and encounter resolution are unchanged. Deer avoid people and bears without entering combat, trappers cannot tame them and they have no provision yield. Player saves were not used. Neither the schema nor the decision layer changed.

The new skeletal path uses Grove's existing pose buffer, LOD evaluation intervals, close foot alignment and interruption blending. It creates skins only for revealed animals. On species changes it releases the old component and pose. The prior rigid fallback remains for unavailable boar and bear meshes. Selection reads joint positions and uses the existing stencil path. Rendering does not change the simulation. The graphics presets use one mesh per species, a single shared material, no new texture packs, distance-based pose throttling and view-cone rejection. There is no separate reduced triangle LOD. Newly revealed species can incur a synchronous first load.

## Verification

| Result | Evidence |
| --- | --- |
| Passed | [Full suite](../../Genisis-M32/Saved/Wildlife/Final.log) including 35 pinned objects, Mara and Hare variant checks, deer spawning, flight from a trapper, no taming, reload, motion, selection and 29 soak scenarios. Replay compiled. The new test [first failed](../../Genisis-M32/Saved/Wildlife/Red.log) on absence of deer. |
| Passed | [Editor and fresh Development package](../../Genisis-M32/Saved/Wildlife/Deliver.out), UE 5.7.4 Win64, zero cook warnings and errors. [Source](../../Genisis-M32/Saved/Wildlife/Inputs.out) and [package](../../Genisis-M32/Saved/Wildlife/Production.out) inspection, offline tick and storage gates passed. High stills passed three selections and disk reload in [source](../../Genisis-M32/Saved/Lake/CurrentStills/log.txt) and [package](../../Genisis-M32/Saved/Lake/PackageStills/log.txt). |
| Passed | 22 controller assertions on each of Low, Medium, High and Ultra in source, Low and Ultra in package. This includes the original overlap and reorder cases plus deer selection and three F checks. The moving boar panel was exercised in Inspection. |
| Passed | [Prior-save compatibility](../../Genisis-M32/Saved/Wildlife/Continuity.out) used temporary portable programs compiled against M3 and this branch. Seed 473, tick 1200, 4, 8 and 30 people. Each original snapshot restored byte-for-byte, advanced 100 calls and reloaded again. |
| Passed | 3 editable scenes, 3 skeletal meshes, 3 saved skeletons and 53 sequences. Separate commandlets checked [bear](../../Genisis-M32/Saved/Wildlife/RestoreCheck.log), [boar](../../Genisis-M32/Saved/Wildlife/TuskCheck.log) and [deer](../../Genisis-M32/Saved/Wildlife/DoeFinalCheck.log) after shutdown. Frame audits were active on packaged motion recordings. |
| Passed | [Film decode](../../Genisis-M32/Saved/Wildlife/Reel.out) counted 4,140 frames at 30 fps. [Chrome](../../Genisis-M32/Saved/Wildlife/Browser.log) loaded the local page, switched species, scrubbed models, sought chapters, exercised playback controls and checked 390 px width. |
| Failed and corrected | The first bear playback failed on a missing skeleton package. Explicit saves and second-process checks corrected it. The boar feeding depth, doe reach, first camera path and a play/pause browser error were corrected. The first Z-cycle attempt missed the target. All later tours passed without changing the check. Its cause is unknown. |
| Remaining issues | UE reconstructed the bear bind pose after a relative-matrix warning. [Import log](../../Genisis-M32/Saved/Wildlife/Restore.log). The cause is unresolved. The mesh and animations worked in the fresh game. The verification does not establish exact GPU vertex equivalence. |
| Blocked or untested | No required build or local gate remains blocked. No external replay input, live inference, other GPU, private save library, long thermal soak or exhaustive pose/terrain combinations. Independent artistic approval was subsequently granted for all three species. |

The approved people, hare, shared materials, motion packages, environment sources and verification baseline have no file differences against M3. The shared component attachment helper and wildlife array changed. Settler and hare appearance and movement logic were left intact. Asset integrity and selected playback evidence do not certify every possible state.

## Deformation and contact

[Bear](../../Genisis-M32/Saved/Wildlife/BearAudit.log) and [boar](../../Genisis-M32/Saved/Wildlife/BoarAudit.log) each had 893 key samples. [Deer](../../Genisis-M32/Saved/Wildlife/DeerAudit.log) had 868. The audit reopened each mesh, checked normalized influences and limb ownership, checked finite positions and compared head vertices with the head transform. The largest local edge ratios above a 0.5 cm rest length were 2.231× at the bear strike wrist, 1.594× at the boar hind leg and 1.690× at the doe hind leg. These are local changes, not whole-body volume estimates.

Across authored planted samples the largest horizontal / vertical ankle discrepancy was 0.31 / 0.94 cm on the deer. The bear and boar were below 0.001 cm on both axes. Boar Rest reaches 0.63 cm below the reference plane. Feeding minimum face heights were 3.06, 0.27 and 0.52 cm respectively. These measurements do not guarantee surface contact in the world. The terrain adjustment is limited, and reeds or rocks can obscure the feet. At sharp turns and high travel speeds stance can slip. The field encounter shows two bears briefly overlapping as they converge. The simulation treats their positions as points.

## Matched performance

Windows 11, RTX 4070 SUPER, D3D12, 1920 × 1080, source game, offscreen, uncapped. The first 10 seconds are warm-up. Measure.py checks at least 19 seconds of the following 20 and zero provider calls. The first cold baseline was discarded because engine startup consumed part of the window. [Before](../../Genisis-M32/Saved/Wildlife/Pre2.out) · [After](../../Genisis-M32/Saved/Wildlife/Post.out) · [Repeat](../../Genisis-M32/Saved/Wildlife/Repeat.out). Measurements are separate from film capture.

| Camera / tier | Baseline p50 / p95 ms | Delivered p50 / p95 ms | Repeat p50 / p95 ms | GPU p50 ms before → after |
| --- | ---: | ---: | ---: | ---: |
| 8 people, Ultra | 6.632 / 7.436 | 7.293 / 8.228 | 7.173 / 8.124 | 6.282 → 6.981 |
| 30 people, 22 roofs, High | 7.646 / 8.697 | 8.421 / 10.531 | 8.288 / 9.561 | 7.273 → 8.061 |
| Lakeside pair and hare, Low | 2.730 / 3.280 | 2.804 / 3.444 | — | 2.469 → 2.479 |
| Close inspection, Ultra | 6.877 / 7.704 | 6.875 / 7.722 | — | 6.512 → 6.598 |
| Eight animals at village zoom, Medium | 3.161 / 3.779 | 3.523 / 4.549 | — | 2.864 → 2.959 |
| Maximum overview, Ultra | 12.137 / 13.064 | 12.859 / 13.771 | — | 11.999 → 12.609 |

The field samples used seed 473. Simulation time advanced 0.45 and 0.55 seconds per wall second on both builds, including pauses. The matched camera inputs do not guarantee identical wildlife. A [portable census](../../Genisis-M32/Saved/Wildlife/Roster.out) at tick 1205 found 14 hares, 6 boars and 4 bears before, then 10 hares, 6 boars, 4 bears and 3 deer. Counts represent revealed animals, including those outside the frame. The final three fixtures hold four bears and four boars at fixed positions with the world paused. They measure view and rendering cost without normal travel. Adapter-wide peak usage in the two first passes ranged from 4,984 to 5,789 MiB. This includes other applications.

The two camp medians rose about 10% on the initial runs and 8% on repeat. Both GPU and game thread times increased. The first post-change opening run peaked at 41.43 ms per frame and the repeat at 42.69 ms. The two largest game thread samples in each were at ticks 288 and 294, matching the [first deer and bear discoveries](../../Genisis-M32/Saved/Wildlife/Reveal.out) in the separate portable reproduction. This implicates synchronous loading of each mesh and action set. No isolated preload experiment was made. This is a visible first-use risk and does not explain the entire median difference. No performance gain is claimed.

## Historical reproduction procedure

Preserve the accepted assets. The [source guide](../Art/Wildlife/README.md) records the original production process. Existing game packages are already tracked under Content/Art/Wildlife. The following steps assume a clean Windows checkout with MSVC, UE, Git history, FFmpeg and Blender installed. Run input gates in isolation with the game focused.

```powershell
./Tools/Check.ps1
$engine='C:/Program Files/Epic Games/UE_5.7/Engine'
$project="$pwd/Genisis.uproject"
New-Item -ItemType Directory -Force Saved/Wildlife | Out-Null
& "$engine/Build/BatchFiles/Build.bat" GenisisEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
& "$engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -unattended -utf8output -map=/Game/Maps/Clearing -build -cook -stage -pak -archive "-archivedirectory=$pwd/Saved/Wildlife" -NoCompileEditor
$game="$pwd/Saved/Wildlife/Windows/Genisis/Binaries/Win64/Genisis.exe"
$c='./Tools/Lakeside/Capture.ps1'
foreach($t in 0..3){& $c -Mode Targets -Label "Run$t" -Tier $t -LargeUI:($t -eq 0)}
foreach($t in 0,3){& $c -Mode Targets -Label "Pack$t" -Tier $t -LargeUI:($t -eq 0) -Game $game}
& $c -Mode Stills -Tier 2 -Label Current
& $c -Mode Stills -Tier 2 -Label Package -Game $game
./Tools/Motion/Record.ps1 -Studies 12,13,14,15 -Game $game -Label Wild
./Tools/Motion/Record.ps1 -Studies 15 -Game $game -Tier 0 -Label Low
./Tools/Motion/Record.ps1 -Studies 16,10 -Population 4 -Game $game -Label Game
```

For the remaining controller gates launch the editor with the project and -game, or the packaged binary, with -OfflineLock -windowed -ResX=1920 -ResY=1080 -ForceRes -unattended -NoSound and one of -InspectionCheck, -StorageCheck or -TickCheck. Read each PASS line in the corresponding game log.

Run the following on the benchmark fixture commit fa84b6a using Pre labels and on the delivered runtime with Post labels. The fixture commit matches the M3 runtime outside these disposable test options. Close other game instances.

```powershell
$c='./Tools/Lakeside/Capture.ps1'
& $c -Mode FieldBench -Offscreen -Label Post8
& $c -Mode FieldBench -Offscreen -Label PostAged -Tier 2 -Population 30 -Mature
& $c -Mode Bench -Offscreen -Label PostLow -Tier 0
& $c -Mode Bench -Offscreen -Label PostClose -WildlifeView 1
& $c -Mode Bench -Offscreen -Label PostPack -WildlifeView 2 -Tier 1
& $c -Mode Bench -Offscreen -Label PostValley -WildlifeView 3
```

For the gallery, run the three Blender audits with --orbit, save the contact sheets using the command below and keep the original Bear.mp4 and Boar.mp4 from Genisis-M3 in the input directory. Outputs under Saved are local and regenerated separately from Git.

```powershell
$blender="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe"
foreach($n in 'Bear','Boar','Deer'){
& $blender -b --factory-startup --python-exit-code 1 --python Tools/Wildlife/Audit.py -- --orbit $n *> "Saved/Wildlife/$($n)Audit.log"
if($LASTEXITCODE){throw "audit $n"}
Get-ChildItem "Saved/Wildlife/$n-*.png" | Sort-Object Name | ForEach-Object {"file '$($_.Name)'"} | Set-Content Saved/Wildlife/list.txt
ffmpeg -y -loglevel error -f concat -i Saved/Wildlife/list.txt -vf 'scale=380:-1,tile=4x6' -frames:v 1 -q:v 2 "Saved/Wildlife/$($n)Audit.jpg"
}
& "$engine/Binaries/ThirdParty/Python3/Win64/python.exe" Tools/Wildlife/Review.py ../Genisis-M3/Saved/Lake
```
