# Ecology, daylight and survival · M5

[Interactive review](../Saved/Ecology/Review.html) · [Field film](../Saved/Ecology/Valley.mp4) · [Windows Development](../Saved/Ecology/Windows/Genisis.exe) · [Blender handover](Craft/Ecology.md) · [Frame measurements](Ecology/Performance.csv)

Branch `review/ecology-5` starts at `1a239b74135a5c5e3230f2f5f724262c824555c1`. That freeze follows the wildlife acceptance merge at a1624f7. The earlier implementation at 571b047 alone does not include that protection. The local Saved links require this worktree. Independent art and gameplay review is pending.

## Play

Launch the Development executable with the Windows directory intact. Choose New clearing, try seed 473 with eight residents and normal Trees, then start. Use 1× to follow work and 25× to watch the day and weather change. Click revealed ground or hold left Shift while clicking through vegetation. Compare a resident's Body panel and Chronicle during a storm. A stand shows its material, maturity, reservation and stock. Decorative flowers and bushes carry no stock. Repeat with sparse or dense trees in a new world. The classic demo retains legacy rules.

## World and ownership

* [Terrain](../Source/Genisis/Terrain.h) retains the accepted river, relief, noise and elevation surface. [Ground](../Source/Genisis/Environment/Ground.h) derives correlated fields at a requested point. Grade uses three-metre samples. Wet low ground near water raises flood exposure. Steep, rocky ground drains more readily. Planting favours moderately damp, fertile open ground. Footings favour stability, low grade and limited flood exposure. A rock cutting can require preparation even on a stable site. Classifications label the continuous fields. Quartz indicates possible ore only. There is no discovered ore inventory.
* [Plants](../Source/Genisis/Environment/Plants.inl) score sites separately for each patch and stand. Independent seed offsets 3021 + product and 7717 + 97 × stand isolate the searches. [Movement](../Source/Genisis/Movement.inl) builds the surrounding woodland once in 26 m cells from seed + 19283. It rejects wet sites, near neighbours and the routes to supplies. The fire has a five-metre exclusion and each radial route has a 1.6 m half-width. Density affects canopy recruitment. It leaves all 90 timber IDs and the food, fibre, water and stone locations intact. The UI offers 55%, 100% and 150%. The command line accepts 35–165%.
* [Grove](../Source/Genisis/Grove.cpp) and [Shore](../Source/Genisis/Lakeside/Shore.inl) batch trees, shoreline, outcrops and colonies of low vegetation. Decorative instance counts, fades, lighting and visibility belong to rendering. Harvest, paths, habitat, needs, weather and shelter checks have no graphics inputs. Scenery is generated at world creation. Stock updates use revisions. Ground samples are evaluated on demand. No per-tick world field sweep is needed.
* [Journal](../Source/Genisis/Journal.inl) schema 18 stores the generation, density, scree, crop stocks and deadlines, patch positions, species, tree growth and beast destinations. Persisted terrain versions 0 and 1 retain their rules. Normal new camps use version 2. Existing positions, discoveries, people, IDs and reservations remain authoritative on load. The historical hand-built lakeside scene stays on version 1. Storage retains the existing envelope and restore path.

### Material and harvest balance

[Products.h](../Source/Genisis/Environment/Products.h) owns the following initial balance. Material values run from zero to one. Times use simulation seconds. The five-second growth schedule can round replacement times up.

| Species | Typical site and role | Yield | Hardness | Effort | Quality | Durability | Full renewal budget |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Oak | Sheltered mixed canopy, beams | 9 | .91 | .92 | .95 | .96 | 2700 |
| Spruce | Stony drained slope, frames | 8 | .58 | .53 | .80 | .69 | 1580 |
| Birch | Open woodland, light craft | 6 | .49 | .42 | .71 | .55 | 1080 |
| Willow | Damp shore, flexible weave | 5 | .28 | .25 | .58 | .35 | 780 |

Growth replaces one unit at a time in living camps. Cutting fatigue scales with effort and count, with a .55 multiplier for a tool. Dropped stock starts at ID 90 and never grows. Harvested timber still uses the shared wood inventory. Architectural consumption and structural quality belong to M4.

| Resource | Pool and use | Replacement |
| --- | --- | --- |
| Berries | 36, hand gathering and stored provisions | 5 per 10 s |
| Reeds | 20, hand harvest for fibre, +1 with stone axe knowledge | 1 per 12 s |
| Herbs | 3, passing tired gatherers recover .14 fatigue | 1 per 130 s |
| Fungi | 4, passing hungry gatherers recover .33 hunger | 1 per 90 s |
| Loose stone | 4, hand pickups first | Up to one per 90 s, 45 in rain |
| Exposed stone | 3 shelves × 3, tool or axe knowledge | Finite |
| Water | Established source and knowledge rule | Unlimited |

Rain halves subsequent reed and fungi intervals. Frost halves the flush using whole units, pausing single-unit growth. Hungry animals can draw from the same patches, with untracked wild forage between patches. Reeds and berries retain their established gathering trips. Herbs and fungi are local pickups. The closed-inventory village scenario keeps the timber conservation invariant.

### Wildlife and survival

[Fauna](../Source/Genisis/Environment/Fauna.inl) owns needs and habitat preferences. Each of up to 80 animals samples 12 independent candidate positions. Local destinations normally refresh every nine seconds, staggered by index. [Wildlife](../Source/Genisis/Wildlife.inl) owns movement, flight, rest and encounters.

| Species ID | Affinity | Activity peak | Human response range | Food |
| --- | --- | --- | ---: | --- |
| 0 hare | Plantable ground | 06:00 | 6 m | Grass and herbs |
| 1 boar | Moist woodland | 19:00 | 4 m | Roots and fungi |
| 2 bear | Dense stable woodland | 11:00 | 8 m | Fruit and forage |
| 3 deer | Fertile edges | 07:00 | 9 m | Leaves and grass |
| 4 fox | Drained edges | 22:00 | 10 m | Stalks hares and seeks fruit |

The fox can chase a nearby hare and cause flight. This does not resolve a kill. Deer remain passive browsers and foxes flee people. Neither grants provisions or participates in trapping or combat. The accepted herd and combat mechanics remain with their original species. Animal overlap, occasional foot slip and simplified resource movement remain possible.

[Climate](../Source/Genisis/Environment/Climate.h) and [Exposure](../Source/Genisis/Environment/Exposure.inl) use the existing 720-second day. Each simulation second advances two game minutes. Ambient air starts with 15 ± 7 °C peaking at 15:00. Rain, wind, frost, altitude, moisture and daytime shade reduce that value. [Atmosphere](../Source/Genisis/Atmosphere.inl) uses the same clock for solar and lunar direction, fill, fog, reflections and fire visibility. The cloud envelope eases around weather changes. Discrete precipitation, wind and frost states still switch at the scheduled weather boundaries.

Felt temperature includes clothing, wetness, wind blocking, work (+4 °C), heat (up to +13 °C), bedding and roof condition. The campfire reaches 4.5 m, with full effect to 1.5 m. Water uptake, drying, chill and fatigue update each second. Rest and sleep remove .011 and .025 fatigue respectively, multiplied by recovery. A cold eligible settler can seek cover from .61 cold and keep warming above .38. Thirst and hunger can interrupt. The decision records its reason once. There is no new inference request.

### Integration

[Shared M5 contract](../../Genisis-Coordination/M5-Contracts.md) · [M4](../../Genisis-Coordination/M4-Contracts.md) · [M3.1](../../Genisis-Coordination/M31-Contracts.md)

M5 supplies `Storm::assessGround(Point)` with east/south metres, elevation in metres and normalized slope, moisture, drainage, fertility, stability, flood, planting, suitability, preparation, stone and canopy. Use `ambient(Point)` for Celsius and `timber(Wood)` for material characteristics. M4 should replace its fallback assessment. At integration replace only M5's fallback `shelter(ownerIndex)` adapter with M4's building sample. Pass enclosure, roof, protection, insulation and condition in [0,1] and integer assigned occupants and capacity. The current adapter derives progress from work / 180, uses existing protection and furnishings and assumes intact structure. Damage is fixture-only. M3.1 retains presentation and work animation ownership. Reconcile Journal versions and shared Storm, Community, Grove, HUD, test and README edits together before exchanging new saves. No cross-branch integration was attempted.

## Verification

Axiom Core v2 and AX-01 through AX-09 governed the work. The native doctor reported enabled, trusted startup and PreToolUse configuration and matching prompt. Runtime enforcement remained untested. The Axiom context, design, verify, diagnose and knowledge skills were used. The installed Craft 3D skill and case index were read directly. See the [Craft handover](Craft/Ecology.md). No installation was changed.

The accepted source and protection checks were inspected before implementation. Baseline camera instrumentation and the initial failing ecology regression are recoverable at ebb7d53. That regression captured a pre-change eight-person settled seed 473. The archive contained 40,984 bytes, SHA-256 `00bb9a65da1c18fced79396cf9ddc33c9428da40cc128f05d1a4622be9e28e3d`. The current schema 17 writer reproduced those bytes. The old archive loaded, stayed on generator 1 and matched through 60 further calls. The new simulation was repeatedly restored during a 1,600-step run. A separate density round trip checks the collision index as well as serialized state.

[EcologyTest](../Tools/EcologyTest.cpp) samples 9,801 points per seed at 10 m spacing, tests normalization, flood risk, reachability, the clear corridors, material contrast, depletion and regrowth, needs and repeatability. The last column uses density .45, 1 and 1.5. Counts exclude the 90 harvestable stands.

| Seed | Meadow | Wet shore | Woodland | Upland | Oak / spruce / birch / willow | Other trunks |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| 731 | 2650 | 2673 | 2513 | 1965 | 8 / 4 / 15 / 63 | 1089 / 2405 / 3316 |
| 473 | 2566 | 2194 | 2829 | 2212 | 29 / 25 / 15 / 21 | 1238 / 2623 / 3543 |
| 882 | 2246 | 1571 | 3049 | 2935 | 33 / 20 / 20 / 17 | 1175 / 2516 / 3396 |
| 97 | 2443 | 1337 | 3461 | 2560 | 33 / 30 / 20 / 7 | 1366 / 2856 / 3817 |
| 1907 | 2551 | 1096 | 3232 | 2922 | 35 / 25 / 23 / 7 | 1189 / 2626 / 3560 |

**Controlled comparisons.** Air 6 °C, full rain and wind, clothing .48. Dry outdoors measured 4.4 °C felt. At .8 wetness, exposed rest measured −5.168 °C, work −1.168, damaged enclosure −2.368, partial shelter −2.168, full shelter 8.832 and exposed near fire 7.832. Work increased fatigue per second from .00315 to .003877. Sleep recovery multipliers were .54 outside and .851 inside. Clear noon was warmer than 02:42, 15:00 warmer than noon, and the storm reduced temperature. The agent reached the fire and recovered. Covered sleep reduced both fatigue and wetness.

**Offline behaviour.** [Trace](Ecology/CampTrace.txt) starts from `Storm(473,false,count)`, then `settle()`, time 285 and 3,200 calls to `step()`. It logs each non-conversation, non-tactical multiple of 120, counts cold and wet above .5 and visible foxes, and checks restore plus the next step every 180 iterations. Eight of eight were cold at 1680. The Chronicle records index 6 seeking shelter at 1786. At 1920 all were below the cutoffs. The 30-person camp reached 29 roofs by 3000. No particular roof count is guaranteed. Conversations and encounters can consume calls while world time is paused.

**Corrections.** An early fire test exposed slow recovery. A solo marsh trace exposed the lack of loose stone after depletion. The conservation check caught timber recruitment in the closed-inventory scenario. A crowded berry patch could hold a thirsty settler indefinitely. The fixes added local fire recovery, weathering of loose scree, camp-only stand renewal and an urgent drink exit while waiting. The complete 29-run soak, existing motion tests, 35 pinned Lakeside objects, 70 pinned wildlife objects and four intentional rejection samples passed. The protected checks were retained. No baseline asset was rewritten.

## Reproduction

Use PowerShell 7 from the worktree root on Windows with UE 5.7, MSVC x64, Blender 5.3.1, ffmpeg, ffprobe and nvidia-smi on PATH or in the locations specified by the scripts. Allow at least 21 GiB free before movie capture, in addition to build storage. The private coordination file is `../Genisis-Coordination/HeavyWork.lock`. Acquire it atomically, write the process ID, start time, purpose and worktree, and close in finally. Use typed DeleteOnClose. If a live owner holds it, wait. Check for unrelated Unreal, game, Blender and encoding workloads before timing.

```powershell
$path = "$PWD/../Genisis-Coordination/HeavyWork.lock"
$stream = [IO.FileStream]::new($path,'CreateNew','Write','Read',4096,[IO.FileOptions]::DeleteOnClose)
try {
    $record = @{pid=$PID;start=(Get-Process -Id $PID).StartTime;worktree="$PWD";purpose='M5 verification'}
    $stream.Write([Text.Encoding]::UTF8.GetBytes(($record | ConvertTo-Json)))
    $stream.Flush()
    ./Tools/Ecology/Run.ps1 Package
} finally {
    $stream.Dispose()
}
```

Run each additional heavy operation inside its own equivalent protected block. Commands are shown separately below. Run the full repository check by itself. Running it once before capture builds the portable replay verifier. Use an isolated copy for the optional import trial. The trial requires Config, Content, Art, Tools/Ecology, Genisis.uproject, the built editor module and its modules file.

```powershell
./Tools/Check.ps1
./Tools/Ecology/Run.ps1 Replay
./Tools/Check.ps1 -Replay "$PWD/Saved/Ecology/Final2Replay/run.txt"
./Tools/Ecology/Run.ps1 Gates
./Tools/Ecology/Run.ps1 SourceGates
./Tools/Ecology/Run.ps1 Film
./Tools/Ecology/Run.ps1 After
& 'C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/ThirdParty/Python3/Win64/python.exe' Tools/Ecology/Publish.py
```

For baseline reconstruction use an isolated archive of ebb7d53. Copy the current EcologyBench.inl and Compare.ps1 to it for matching warm-up. Build GenisisEditor there, run Tools/Ecology/Compare.ps1 Before and Tools/Lakeside/Capture.ps1 -Mode Atlas -Tier 2 -Label Before -Offscreen. Bring only Before* results into the corresponding Saved/Ecology and Saved/Lake folders before running After. The baseline regression in that archive intentionally fails after producing Intermediate/Before17.txt. Keep a copy in Intermediate for the optional original-byte assertion.

Recovery points are 1a239b7 for the accepted world, ebb7d53 for baseline instrumentation, 9a5f5d0 for the first simulation stage, 88b1f62 for editable and imported art and fa29222 for the integrated game. Prefer a separate worktree for comparison. Early checkpoints are diagnostic states with outstanding failures. Retain the latest fixes for play.

## Live review record

The runtime for the Development cook is 6d741ef. An editor build identified local variable shadowing in the added colony loop. The corrected name compiled in both targets. [UAT](../Saved/Package.log) built, cooked, staged and archived the result with exit 0. [Replay and zoom log](../Saved/Replay.log) covers new processes using the packaged Win64 binary.

* [Low](../Saved/Ecology/Final0Replay/log.txt), [Medium](../Saved/Ecology/Final1Replay/log.txt), [High](../Saved/Ecology/Final2Replay/log.txt) and [Ultra](../Saved/Ecology/Final3Replay/log.txt) each ran 360 offline step inputs from the same opening. Per-step serialized CRC traces had matching SHA-256 `2350c1859238efb1cee9b00d7ecadfae43cbbb3db089fcf268a957eb4af8b637`. All four replay tapes were byte-identical. The portable tool reproduced the final serialized state at time 604 after 106 decisions. There were no model choices. The standalone Tools/Check.ps1 run with the packaged High tape passed.
* Inspect Low and High in the Scalability tab. The same seed includes the hand stones, shelves, timber, reeds, berries, herbs, fungi and fox. The High atlas shows the whole world for each of five seeds with the exploration mask lifted. The site examples are selected coordinates. The meadow sample is deliberately open and much sparser than the village. Some crowns obscure neighbouring trunks. The gallery points out the pale birch to the right of a spruce.
* [Zoom](../Saved/Lake/FinalZoom.mp4) traversed 361 packaged frames, with peak excess luma change 0.305 at frame 220 under the existing 1.0 limit. This measures isolated jumps along that path. It cannot certify every path or every individual leaf.
* [Film log](../Saved/Ecology/Final2Tour/log.txt) starts at time 285 and ends at 1990 with six roofs and zero inference calls at the last sample. The camera script changes requested rates between 1×, 5× and 25×. Conversations can hold world time and a 24 Hz fixed capture can deliver at most 24 full steps per second. The H.264 file is 1280 × 720, 24 frames/s, 4,680 frames, silent. The first 172.5 seconds are an offline camp with automated framing. The final 22.5 seconds are an in-place fox study. Review the first meeting, zoom, rain, night, fox among ferns and follow view in [Camp life](../Saved/Ecology/Review.html).
* [Source](../Saved/SourceGates.log) and [package](../Saved/Gates.log) each passed Tick, Storage and Inspection. A 250 ms checkpoint delay restored the queued state exactly once. The storage fault fixture intentionally fails an attempted checkpoint and retains its previous camp. Fresh slot probes emit missing-file warnings. The [editor](../Saved/Lake/SourceStills/log.txt) and [packaged](../Saved/Lake/PackStills/log.txt) High historical lakeside stills each passed three selections and disk reload. The Targets controller suite passed 22 assertions per run on all four source presets and packaged Low and Ultra, including Low at UI scale 1.35.
* [Re-export](../Saved/Reimport.log), [Unreal reimport](../Saved/Trial/Saved/Ecology/Import.log) and [fresh read-back](../Saved/Trial/Saved/Ecology/ReadBack.log) passed on an isolated copy of the M5 content. Each editor process verified six static meshes, the fox mesh and 18 clips, with skeleton binding and duration checks. FBX files are generated outputs. Preserve the editable blends.

## Performance

UnrealEditor -game on Windows, i7-14700K, RTX 4070 SUPER (12 GB), driver 610.88. [Raw summary](Ecology/Performance.csv) reports all eight views for each tier at 1920 × 1080 output with the preset's native render scale. The observer runs uncapped and offscreen with offline lock and no audio. Measurements use the same [harness](../Source/Genisis/Lakeside/EcologyBench.inl) on both sides. No captures run in timed windows. The harness warms 180 frames, allows two seconds per camera to settle and records five seconds of intervals within each view. Nearest-rank median and p95 use elapsed wall time between HUD samples. Game thread, render thread and GPU p50 and p95 are also in ms. CPU and GPU stages overlap. Do not add them. Physical memory is the engine-reported process peak among samples in the view. Device memory is the maximum whole-card nvidia-smi reading over the launch, including other desktop use.

Low and High use eight residents. Medium and Ultra run 30 residents to time 1200 before holding the scene. Both builds use the same seed, population, camera, fixed clear weather and times. The evolved camps differ, with 22 roofs before and 16 after. These are stationary render measurements, with autonomous development before sampling. They do not measure throughput at 25×, asset streaming during fast camera motion or a city beyond 30 residents. The wildlife view places four boar and four bears at fixed positions. The woodland view uses −51, −61 m. Within 15 m the two simulations contain 13 and 8 trunks. Only 226 and 190 of 9,409 comparison plot centres on a 10 m grid from −480 to 480 had more trunks. The woodland camera is dense in both distributions, though neither is the worst case.

The first baseline attempt detected competing work. It was discarded. The final baseline used a separate archive with the same warm-up as the delivered harness. The comparison scripts wait for active Unreal, game and Blender processes and check for additional processes during the launch. All timings below use the unlimited scenery range. Independent benchmarks using different thermal states and camera paths may vary.

Frame times below show median / p95 in milliseconds. Use the CSV for the individual thread times, dawn, dusk, wood, close and wildlife views.

| Preset | Noon before | Noon after | Night before | Night after | Overview before | Overview after |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Low | 2.89 / 3.90 | 3.28 / 4.97 | 3.25 / 4.46 | 3.62 / 5.19 | 9.36 / 10.63 | 13.62 / 15.32 |
| Medium | 3.89 / 5.73 | 3.83 / 5.93 | 4.48 / 5.95 | 4.36 / 6.26 | 10.47 / 11.25 | 15.05 / 17.02 |
| High | 5.02 / 6.20 | 5.53 / 7.12 | 6.01 / 7.20 | 6.33 / 7.81 | 12.57 / 13.67 | 16.82 / 18.80 |
| Ultra | 10.18 / 11.44 | 8.44 / 10.84 | 12.89 / 14.01 | 10.25 / 12.51 | 14.86 / 16.89 | 18.86 / 20.93 |

Across 33,768 baseline and 31,326 final frame intervals, process memory peaked at 3,323 and 3,310 MiB respectively. Whole-device use peaked at 6,834 and 7,175 MiB. No competing editor, game or Blender process was recorded in the matched benchmark windows. The most consistent slowdown is maximum overview, with an additional 4.0–4.6 ms median on all presets. On High, overview GPU p95 rose from 13.22 to 18.40 ms while game thread p95 moved from 2.04 to 2.19 ms. The dominant cost is rendering. Ultra close and village measurements improved in the evolved 30-person camp, which also has fewer roofs.

**Draw-range investigation.** A second [High pair at 500 m](Ecology/Range500.csv) retained the same cameras, population, tier and warm-up. Baseline overview median / p95 was 11.648 / 13.447 ms. M5 was 10.858 / 19.269 ms. GPU median in the second M5 run was 10.528 ms. The range setting affects secondary scenery while landmarks retain the unlimited path. This result implicates distant scenery in much of the median penalty. Changing range did not resolve the slow tail and the test cannot attribute cost to a particular mesh. Keep the existing choices. Repeat with `Compare.ps1 NearBefore -Range 2 -Tiers 2 -TimingOnly` in the baseline and `Compare.ps1 NearAfter -Range 2 -Tiers 2 -TimingOnly` in M5. Copy NearBefore2Bench alongside NearAfter2Bench and rerun Metrics.py.

## Moving selection and open limits

The additional stock Track sequence missed its first hover in [source](../Saved/Lake/SourceTrack/log.txt) and on [repeat](../Saved/Lake/SourceRetryTrack/log.txt). The other five assertions passed in each. A [comparison run](../Saved/Lake/SoloCurrentTrack/log.txt) also missed the hare click and subsequent follow. The [baseline](../Saved/B5/Saved/Lake/SoloOldTrack/log.txt), [M5 walker](../Saved/Lake/SoloWalkerTrack/log.txt) and [M5 package](../Saved/Lake/PackRetryTrack/log.txt) each passed six of six. In a separate [diagnostic copy](../Saved/Pointer/Saved/Lake/DiagnosticTrack/log.txt), cursor logging showed the cursor at the intended resident on frames 2–30 and on the hare at click time. The recorded position later differed from a scripted park at (4,4). The misses may involve external pointer movement. The cause was not established. The final [unchanged M5 source run](../Saved/Lake/IsolatedTrack/log.txt) passed all six checks. No target, timing or assertion in the existing suite was changed.

The local HTML has been exercised through all 11 sections and checked for missing media and links. Untracked Saved contains the Development archive, videos, source renders, replay tapes and raw logs. The committed summary, CSVs, trace and [representative views](Craft/Ecology.md) remain available without those outputs. The controlled fox study isolates individual actions. It does not show that every clip triggers naturally. The simulation has no full predator kill, geology survey, new construction type or broad animal collision solver. Additional limitations are the single skinned fox LOD, some sparse remote clearings, close object occlusion, the overview performance cost and intermittent editor pointer tests. Unverified areas include merged M4/M3.1 behavior and saves, live provider behavior, other hardware and independent approval. This session could not select the requested Astra 6.3 High model.

## M5.5 overview investigation

Local source starting at 68c59d4, requested by integration. [Camera and isolation measurements](Overview55.csv) use the original High 1920 × 1080 seed 473 opening, eight residents, unlimited scenery, no provider and the original warm-up and stat windows. Base55 is a fresh pre-repair editor build. Old55 is the accepted terrain instrumented in the private B5 copy. The prior 12.57 ms historical number became 13.09 ms in this repeat. The M5 17.34 ms median failed the new 10% comparison with both references. The portable simulation has no UE instance processing or GPU timing. Its full Check passed before repair. The live camera supplied the red regression.

The frozen new trees have three authored levels and contributed little to the measured regression. A disposable instrumented copy held the overview fixed after 180 frames. It alternated component visibility for five seconds per group, dropping the first 1.5 s of each pass. The [cost log](../Saved/Pointer/Saved/Ecology/Slice2Bench/log.txt) identifies 3,998 fern instances in one batch plus 313 near the paths, at 3,696 triangles each on a single level. Across 10 passes the frame medians in ms were as follows.

| Pass | Controlled omission | Median |
| --- | --- | ---: |
| 0 | All visible | 16.675 |
| 1 | Secondary scenery | 11.056 |
| 2 | Birch and willow | 16.481 |
| 3 | Fir and Copse | 11.275 |
| 4 | All landmarks | 7.808 |
| 5 | Fern | 13.599 |
| 6 | Thicket | 16.707 |
| 7 | Sedge | 16.881 |
| 8 | All tagged scenery | 2.530 |
| 9 | All restored | 17.942 |

Treat small differences with caution given the spread between control passes. The groups overlap and their deltas cannot be added. In the fern omission, GPU median fell to 13.30 ms from 16.07 and game thread time stayed around 2.2 ms. The stationary view exits ClearSight before scanning individual trees. Stock-dependent transforms update on revision. No continuous per-instance gameplay updates explain the measured render cost. The single-LOD fern and small flowers submit millions of tiny triangles even where each individual clump covers about two pixels. Their material, geometry and shadow paths are shared with near views. The experiment measures total submission and shading cost together. Material-only cost remains unquantified. The accepted shader and shadow settings stay active.

### Focused change

Shore records four ordinary decorative batches for ecology worlds using the existing max scale 1.35. Grove checks the component bounds nearest the camera plane and the static mesh diagonal projected from the viewport width and field of view. If the upper diameter estimate falls below 2.25 pixels and the whole group is outside dynamic shadow reach, the component becomes hidden. A viewport resize can restore it while stationary. Only a visibility transition dirties the component. The threshold is based on output pixels and the normal landscape perspective. More resolution can retain more detail. Resource meshes, selectable instances, willows, birches, rocks, the accepted assets and simulation are outside this rule. The chosen draw range and quality definitions still govern distance. The four checks have constant cost irrespective of stand count.

Trial55 at 2 px still measured 16.77 ms. The closest bound of the fern projected to 2.02 px, with daisies, lupines and buttercups at .65, .91 and .65. Trial56 at 3 px measured 12.31 ms. The final rule uses a tighter 2.25 px limit. The earlier overview measurement in Performance.csv describes the M5 review build. Use Overview55.csv for this follow-up.

### Final source validation

[Raw camera data](../Saved/Ecology/Final552Bench/samples.csv) and [frame timing summary](Overview55.csv) show 12.363 ms median and 14.026 ms p95, down from 17.337 / 19.001 ms in Base55. This recovers 28.7% of the pre-repair median and meets both historical and fresh references. GPU median fell from 16.925 to 12.041 ms. Game thread median was 1.536 before and 1.526 after. Each run recorded zero provider calls. No competition file was present. The benchmark fixes the population and clock, with a staged wildlife view before overview. Independent frame sequences and GPU clocks vary.

[Before](../Saved/Ecology/Base552Views/Overview.png) and [after](../Saved/Ecology/Final552Views/Overview.png) share the same camera. Decoding the images to RGB24 with ffmpeg, 10,359 of 6,220,800 channels changed, 595 by over ten levels, with maximum 62 and mean absolute difference .00522 on 0–255. The close, wood and wildlife views were pixel-identical. For noon, night, dawn and dusk the maximum difference was one level. The [361-frame observer zoom](../Saved/Lake/Eco55Zoom.mp4) peaked at 0.302 excess luma at frame 143 against the unchanged limit of 1.0. Extremely small decoration changes remain measurable at maximum distance. Other resolutions, custom lenses, other GPUs and a new package are untested for this follow-up.

[Editor build and replay](../Saved/Final55.log) passed. Low and High both matched portable playback at 604 with 106 decisions. Both 360-step traces have SHA-256 2350c1859238efb1cee9b00d7ecadfae43cbbb3db089fcf268a957eb4af8b637, identical to the accepted four-tier traces. [Source Stills](../Saved/Lake/Eco55Stills/log.txt) passed three selections and restored the written camp. A temporary diagnostic compilation initially lacked the complete instancing header. The corrected probe was built only in the ignored copy. Integration must build a new package.

Reproduce with the [existing exclusive procedure](#reproduction) for each operation. Use fresh output labels. With the earlier benchmark in B5, run its Compare.ps1 with Old55 -Tiers 2 -TimingOnly and copy Old552Bench into Saved/Ecology. Run the pre-repair editor at 68c59d4 with Compare.ps1 Base55 -Tiers 2. Repeat on this revision using Final55. Run Tools/Ecology/Overview.py Old55 Base55 then Old55 Final55 with the engine Python. Reproduce the offline tests with Tools/Ecology/Capture.ps1 -Mode Replay -Tier 0 -Label Proof55 then tier 2. Use Tools/Lakeside/Capture.ps1 -Mode Zoom -CampZoom -Offscreen -Tier 2 -Label Eco55 then -Mode Stills -Tier 2 -Label Eco55. The matching job must hold the shared lock for the entire editor lifetime.

The [M4 seam](../../Genisis-Coordination/M5-Contracts.md) agrees on normalized shelter fields per host, assignment occupancy, ground in metres, timber IDs and Celsius. Integration must replace the fallback shelter sample, preserve M4 historical risk, resolve wood provenance for carried units and combine the two local schema 18 migrations. The overview work touches presentation alone.

[Pre-repair full Check](../Saved/Check55.log) and [post-repair full Check](../Saved/Check56.log) ran as standalone jobs under the coordination lock. Both passed including 29 soak cases, 35 Lakeside pins, 70 wildlife pins and five generator samples. The second included the packaged High replay. The 106 proposed additional integration pins are owned by the lead. The complete Art and Content tree diff against 68c59d4 is empty. The recurring lock was released via DeleteOnClose after each owned job. The 500 m comparison earlier in this file was historical. This follow-up holds unlimited range throughout.
