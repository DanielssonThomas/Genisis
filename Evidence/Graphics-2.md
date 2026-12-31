# World rendering and selection · graphics milestone 2

[Local HTML review](../Saved/Lake/M2Review.html) · [Silent MP4](../Saved/Lake/Genisis-M2.mp4) · [Play Win64 Development](../Saved/Lake/M2Package/Windows/Genisis.exe)

## Scope and recovery

The working branch remains architectural-review at 2f8b1df. A separate Git index loaded from recovery/m1-cast matched the files on disk including the untracked additions before edits. Local review/graphics-2 descends from that recovery. No push, reset or checkout was performed. The player can pull back without losing the woods and select one object, even in a crowd. The comparative runs use these checkpoints.

| Commit | Use |
| --- | --- |
| ccce62f | Approved integrated recovery and reference camera captures |
| 16cc584 | Recovered visuals with range, population, working set and camp zoom controls |
| 4d4eabd | Environmental tuning and F8 display settings |
| ac4fd0b | Instance bookkeeping, exploration shading, query and outlines |
| 145cb67 | Integrated runtime, controller fixtures and follow corrections |

The rejected cast was never loaded into the delivered game. The 35-file comparison against 8669a23 checks the seven source scenes, six scripts and 22 packages. The [existing recovery limitations](M1-Recovery.md) still apply. No Blender generation, skeletal import, journal or provider change was needed.

## Investigation

* The old terrain algorithm matched itself across the suspected 349 m and 273 m shifts 95.8% of the time on seed 731. WatershedTest measured 43.4–51.6% for the five current worlds. It also checks saved and restored heights, regions and channel samples. The overhead views show different connected woodland, high ground and river bends. These results support retaining version 1 for new worlds. Old saves keep their original terrain version and can retain the historical pattern.
* The four-metre pigment sampling control recreates fine bands. Uniform pigment and the recovered field do not show those stripes. World-space material grain attenuates with screen derivatives. The mesh uses shared border positions and flat face normals. The controls include unlit, base colour, normals, lighting only, no shadows, extended shadow range, no fog, no post, positive mip bias, translation and rotation. I saw no open seam on these paths. The old axial relief switch only affects legacy terrain and provides no independent evidence on version 1.
* At maximum zoom the camera is 3,750 m from the focus. A 500 m instance cutoff removed entire stands. In a partially explored camp the same cutoff sliced through the repeated opaque exploration tiles. The original controller zoom failed at frames 104, 105, 258 and 259. The chart now supplies a filtered 100 × 100 exploration texture. The post-process shades unknown land in cool tones, revealing broad terrain there. The simulation still hides unknown wildlife and denies interaction. This is a visible change from opaque clouds.
* Grove retains existing compact crowns and ridge geometry, including the tree IDs used for movement and interaction. Horizon thins only satellite crowns. Existing terrain canopy, wetness and geology drive the base palette. The shorter detailed grass fade overlaps cluster coverage. Clusters finish fading by 125 m. Ground coverage carries the longer view. The grass taper and reduction of painted circles around unused sites do not add stock. F8 keeps four secondary scenery ranges. Shadow cascades grow to tier-specific limits of 550–1,500 m. At full map distance the cues are relief, directional shading and canopy contrast. Individual contact shadows are not resolved there.
* The 361-frame luma check measures isolated jumps. The camp maximum fell from 2.975 to 0.311. The clearing went from 0.340 to 0.372, both below the existing 1.0 threshold. Frame inspection supplemented that check. Fine leaf shimmer, small objects below a pixel, dark night views and the square world edge remain visible limitations.

## Interaction

StormView deprojects the pointer after checking UI bounds. Selection/Query.cpp intersects fitted ellipsoids against a sightline limited by the terrain height field. A nearby-trunk lookup limits woodland candidates. Forest coordinates resolve to a scene-local slot. Stock IDs are append-only and their instance spans are rebuilt on revision. Animal slots are assigned with visible transforms. The numbered quarry shelves and loose stones use separate parts of the same supply. A gathered part releases the inspector. Storage racks use the owning home ID. The rack has separate draw geometry. Carried containers remain in Pack.

Hover, click, cycle, inspector and camera use the same target. Custom depth and stencil use the original animated components or pooled depth-only copies of individual instances. The material tests visible depth before adding a rim. Camera follow uses the displayed transform to avoid jumping a bound ahead. The controller tour verifies front and back residents, isolated trees, loose resources, a depleted selection, visible boar reordering, a distant resident, the rack, and UI input. One initial failure involved a detached conversation camera hiding an empty building. Cutaways now require an occupant. The rack test views its exposed side. A roof correctly wins from behind it. The proxies approximate silhouettes and are not pixel-perfect ray tracing.

## Following a timber carrier (#79)

The [two-camp journey](../docs/validation.md#offline-regressions) follows a voluntary timber delivery. The observer changes subjects while both camps progress. Grove now groups decorative flowers and ferns in 256 m squares. Each batch keeps its mesh, material, placement and construction slots. The camera checks its projected size and view bounds, retaining nearby shadow casters. Grass keeps its original fade distances. A separate 64 m tree index narrows the search for branches between the camera and its subject. It revisits previously hidden crowns after a camera cut. Stocks, homes, cargo and people retain their ordinary owners.

The [capture procedure](../docs/validation.md) uses the offline seed 3 journey at eight residents in two camps. Each run contains five fixed simulation checkpoints. The camera sweeps through ±30° around the followed resident at 21 m, with a 40° downward pitch. Per view the first 120 frames warm up the scene and 480 supply timings. The visibility count at sample 300 measures instances in enabled Grove batches for bracken and three flower meshes. Unreal can reject more instances downstream. The primitive counter covers the full frame, including other meshes and passes.

The matched runs used UE 5.9.0 Development at 1920 × 1080, High, VSync off, Windows 11, i7-14700K and RTX 4070 SUPER driver 610.88. Three fresh profiles per version produced 7,200 timed frames each. The final implementation ran first, followed by a fresh build of the [instrumented reference](https://github.com/DanielssonThomas/Genisis/commit/d58399c). Counts below follow the sequence outbound, returning, local, reloaded and delivered.

| Metric | Before | After |
| --- | ---: | ---: |
| Eligible decorative instances | 7,721 in each shot | 2,637 / 2,637 / 2,677 / 2,637 / 2,677 |
| Sight check mean / p95, ms | 0.205 / 0.400 | 0.025 / 0.037 |
| Frame mean / median / p95, ms | 6.153 / 6.227 / 8.649 | 6.189 / 6.255 / 8.591 |
| GPU mean / p95, ms | 5.420 / 7.301 | 5.564 / 7.438 |
| Mean primitives drawn per frame | 457,819 | 457,857 |

The sight check saved 0.180 ms on average. Mean frame time rose 0.036 ms and mean GPU time rose 0.144 ms. The raw primitive count rose slightly. The measured saving is on the CPU. These captures leave the overall frame benefit uncertain. In an earlier three-run trial, partitioning grass as well as flowers cost 5.311 ms per frame against 4.758 ms for the original reference. Rebuilding the same reference later gave 6.153 ms. This variation makes comparisons across launch groups unreliable. Read the [paired report](../Tools/Release/Follow.py) with the launch order and retain the slow runs.

Each final capture passed the five scene checks. Eight distinct residents occupied the scene throughout. The picking slots and mesh instances tracked 43, 44, 44, 44 and 47 building pieces and 0, 2, 2, 2 and 1 held loads. Resident 6 of camp 2 departed at second 300, carried three timber units at 324, switched out of view for resident 3 in camp 1, then returned after disk restore and delivered all three at 356. The final snapshot matched uninterrupted offline steps. The ordinary 11-frame journey also passed. This camera study holds simulation time during each sweep. Model throughput, headroom and the 30-adult speed gates remain outside its measurements. The [population limits](Population.md#growth-gates) still apply.

## Results on this machine

Tools/Check.ps1 and GenisisEditor passed. Source desktop, observer, storage and inspection runs passed. Each preset passed 18 target checks and three clearing clicks with disk equality. Low used the enlarged interface for Targets. The Win64 Development cook completed with zero warnings and errors in the cook summary. Its target tour, clearing, disk reload, inspection and offline storage checks passed. The two 370-frame tracking passes report 6 checks each, including movement, camera position and zero provider calls. No required executed check remained failed on the delivered build. Native Axiom verification was blocked as detailed below.

| 1080p uncapped sample | Frame p50 / p95 / p99 ms | Game / render / GPU p50 ms | RAM / VRAM MiB | Clock |
| --- | --- | --- | --- | --- |
| 8 Ultra before | 3.60 / 4.47 / 4.92 | 1.10 / 3.58 / 3.21 | 2864 / 4680 | 0.50× |
| 8 Ultra after | 4.18 / 4.77 / 5.26 | 1.12 / 4.16 / 3.85 | 2849 / 4683 | 0.50× |
| 30 High before | 3.61 / 4.39 / 6.14 | 1.21 / 3.60 / 3.36 | 2943 / 4696 | 0.00× |
| 30 High after | 4.09 / 4.84 / 6.36 | 1.30 / 4.05 / 3.73 | 2950 / 4631 | 0.00× |
| 30 High, 22 roofs, HUD on | 6.18 / 7.07 / 12.11 | 2.20 / 6.18 / 5.92 | 3191 / 4771 | 0.55× |

The matched opening views cost about 0.5–0.6 ms more at median. Measurements are single 20-second slices after a 10-second warm-up with a 1× request. Clock counts actual village seconds and includes dialogue holds. The 30-person opening never left the meeting during the slice. The developed case advanced from 1205 to 1216. These samples do not establish maximum simulation throughput. Working set and whole-device VRAM are sampled peaks including startup. Timing columns overlap.

## Reproduce

PowerShell at the repo root, with the existing UE 5.7 installation and FFmpeg on PATH. The review uses local Saved files, including untracked captures. The controller runs move the pointer. Run them sequentially. For a new before comparison, use separate source checkouts at the two baseline refs above with the equivalent Base labels. Use 16cc584 for finite ranges, camp zoom and population 30. The current version alone cannot recreate the old visuals.

```powershell
$e='C:/Program Files/Epic Games/UE_5.7/Engine'
$p="$pwd/Genisis.uproject"
$py="$e/Binaries/ThirdParty/Python3/Win64/python.exe"
./Tools/Check.ps1 *> Saved/M2Check.log
./Tools/Lakeside/Baseline.ps1 > Saved/M2Assets.log
& "$e/Build/BatchFiles/Build.bat" GenisisEditor Win64 Development "-Project=$p" -WaitMutex -NoHotReloadFromIDE *> Saved/M2Compile.txt
& "$e/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$p" -noP4 -platform=Win64 -clientconfig=Development -unattended -utf8output -map=/Game/Maps/Clearing -build -cook -stage -pak -archive "-archivedirectory=$pwd/Saved/Lake/M2Package" -NoCompileEditor *> Saved/M2Package.log
$c='./Tools/Lakeside/Capture.ps1'
foreach($tier in 0,1,2,3){
    $label=if($tier -eq 3){'M2Final'}else{"M2Final$tier"}
    & $c -Mode Targets -Label $label -Tier $tier -LargeUI:($tier -eq 0)
    & $c -Mode Stills -Label $label -Tier $tier
    if($tier -lt 3){& $c -Mode Atlas -Label "M2FinalR$tier" -Range $tier -Offscreen}
}
foreach($seed in 731,473,882,97,1907){
    & $c -Mode Atlas -Label "M2Seed$seed" -Seed $seed -Layers:($seed -eq 731) -Offscreen
}
foreach($mode in 'Field','FieldRun','Study','Zoom'){& $c -Mode $mode -Label M2Final -Offscreen}
& $c -Mode Zoom -Label M2FinalCamp -CampZoom -Range 2 -Tier 2 -Offscreen
& $c -Mode Track -Label M2Final
& $c -Mode Track -Label M2FinalWalk -Walker
$game="$pwd/Saved/Lake/M2Package/Windows/Genisis/Binaries/Win64/Genisis.exe"
foreach($mode in 'Stills','Targets'){& $c -Mode $mode -Game $game -Label M2Cook}
foreach($scope in 'Source','Cook'){
    $binary=if($scope -eq 'Source'){"$e/Binaries/Win64/UnrealEditor.exe"}else{$game}
    $cases=if($scope -eq 'Source'){'Storage','Inspection','Desktop','Observer'}else{'Storage','Inspection'}
    foreach($case in $cases){
        $options=@("-${case}Check",'-windowed','-unattended','-ResX=1920','-ResY=1080','-ForceRes','-NoSound','-OfflineLock','-NoLiveCoding',"-abslog=$pwd/Saved/Lake/M2$scope${case}Check.log")
        if($scope -eq 'Source'){$options=@($p,'-game')+$options}
        Start-Process $binary -ArgumentList $options -Wait -WindowStyle Hidden
    }
}
& $c -Mode FieldBench -Label M2Final
& $c -Mode FieldBench -Label M2Final30 -Population 30 -Tier 2
& $c -Mode FieldBench -Label M2FinalAged -Population 30 -Tier 2 -Mature
& $py Tools/Lakeside/Continuity.py Saved/Lake/M2BaseZoom.mp4 Saved/Lake/M2FinalZoom.mp4 Saved/Lake/M2FinalCampZoom.mp4 Saved/Lake/M2BaseCampZoom.mp4 *> Saved/Lake/M2Zoom.txt
# The final input above is the known failing control.
& $py Tools/Lakeside/Preview.py
& $py Tools/Lakeside/WorldReview.py
```

The packaged build includes the cooked Selection material. To regenerate only that material after a shader change, run the UE Python commandlet with `-run=pythonscript -script=Tools/Selection/Outline.py`. The build itself requires no authoring tools beyond the normal UE build system. Regeneration is unnecessary for ordinary play.

## Axiom assessment

AX-01 to AX-03 and AX-09 guided the recovery comparison and the placement of render options in Environment, selection in Selection and controls in StormView/UI. AX-04 to AX-06 are covered by fresh builds, controller assertions, source and cooked reload checks, camera comparisons, and the protected-file and zoom tests. AX-07 uses the existing capture and check entry points. AX-08 did not apply because no work was delegated.

Native Axiom remained unavailable. The default Codex home had no managed core block or Axiom plugin configuration. The native marketplace query and live skills returned none. The only configured session hook belonged to Herdr. The separate Axiom checkout at 924ec97 lacked AX-09 and its adapter targeted a different CLI revision. Doctor required a trusted operator request. No native skill invocation or enforced activation is claimed. Repository Core v2 was read and applied directly.

The portable suite and fresh source and Win64 Development checks are separate from visual approval. No Shipping build, concurrent local-model performance pass, exhaustive high-DPI hardware test, external replay input or testing of private player saves was performed.
