# Mara clothing pilot · #51 AC4

This offline editor study compares the approved Mara with one late fit in each season. Play, scheduling, age, admission limits and persistence have no new state. The study does not select variants from world events.

## Reproduce

Use the [shared heavy work procedure](../Ecology.md#reproduction) for each job, one at a time. Use PowerShell 7 from the project root and a fresh Editor build. The settings assume Blender 5.3.1, the Windows x64 UE 5.7 installation and the FBX switches in the [cast trial](../../Tools/Lakeside/Assets.ps1).

1. The editable sources are [summer](../../Art/Lakeside/Stages/MaraLate.blend) and [winter](../../Art/Lakeside/Stages/MaraWinterLate.blend). To regenerate, preserve any manual edits first. Run the command below. It reads the pinned Mara scenes and writes only the two Stages scenes. The tunic front, hem, belt, clasp, necklace and pendant follow the same rest rig as Mara.

   ```powershell
   & "$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe" -b --factory-startup --python-exit-code 1 --python Tools/Lakeside/Stages/Fit.py
   ```

2. Run `./Tools/Check.ps1` with that Blender installed. The stage test reopens both scenes and compares the hierarchy, rest matrices, keyframes, sampled poses, weights and paint to the protected originals. It checks garment projection and cord placement, then samples Idle, Walk, Pace, Burden and Reach using the shared actions. The arm test checks the front garment faces touching the 55–99 cm band, excluding original shoulder joins.
3. Build GenisisEditor from this source, then run [Trial.ps1](../../Tools/Lakeside/Stages/Trial.ps1). The script creates a unique disposable project under `Saved/Stages`. It exports the saved bodies and cords into the trial, imports only to its `/Game/Art/Stages` folder, closes the editor, reopens and checks the four skins. The third process runs the offline editor game. Logs are `Import.log`, `Reopen.log` and `Views.log`. Keep the trial available for reviewers. The checkout needs no new runtime packages. Discarding the disposable project removes the trial assets.

## Matched review

The editor-only `-LakeStages` switch requires the offline Lakeside review and `-LakeOutput` in the disposable project. It pauses the clearing and samples the original shared sequences directly on the same actor. These are fixed phases without motion blending, hand props or gameplay selection. The camera centres on Mara with the HUD hidden. Compare `Base` with `Late` for the same pose and season in `Views`.

| Frames | Clip and phase | Camera yaw | Zoom and tilt |
|---|---|---|---|
| 00 | Idle .32 | −12° | Follow 46 / 35° |
| 01, 02 | Pace .16 and .66 | 31°, −48° | Follow 46 / 35° |
| 03 | Reach .72 | −12° | Detail 75 / 17° |
| 04 | Burden .45 | 31° | Detail 75 / 17° |
| 05 | Idle .32 | 168° | Detail 75 / 17° |

On the isolated UE 5.7 import, FBX reported mismatched relative bind matrices and rebuilt all four poses. The [historical baseline trial](../M1-Recovery.md) recorded that warning too. A separate process reopened all four packages with the original Mara skeleton and M_Paint. All 24 editor samples reported 17 bones, HandR and a cord following the body. The graphics invariant stayed at `00fce0e0`. Blender evaluated 317 frames per outfit with finite positions, rigid joint transforms and no arm overlap in the tested front panel.

In the first trial the pendant hung forward of the winter cloth. The second aligned it to the upper panel. The late silhouette is most apparent in the angled idle and side stride. The small blue notch at the winter cuff in Burden also appears in the baseline. This review covers the clothed pilot only. Live transitions, walking contact on terrain, carried objects, save reload, all-tier cost and ordered-stage recognition need separate checks.

## Family motion

The pilot above remains a separate study. For the live renderer, [Grow.py](../../Tools/Lakeside/Stages/Grow.py) makes six new editable copies from the approved adult scenes. The copies are in [Art/Lakeside/Stages](../../Art/Lakeside/Stages). MaraGrowth also stores the [Mourn and Limp actions](../../Tools/Lakeside/Stages/Performance.py). The inactive identity and modular clothing experiments are outside this pipeline.

### Asset reproduction

Start from a fresh source build with Blender 5.3.1 and UE 5.7. Run each line separately under the [shared heavy work procedure](../Ecology.md#reproduction). Generate replaces the six editable Growth copies. Preserve manual edits first. For a clean import, use a throwaway copy of the project without the twelve generated packages in `Content/Art/Stages`. The importer refuses to replace assets. Never remove the approved originals, their rig, or the two Late scenes.

```powershell
./Tools/Lakeside/Stages/Growth.ps1 Generate
./Tools/Lakeside/Stages/Growth.ps1 Verify
./Tools/Lakeside/Stages/Growth.ps1 Export
./Tools/Lakeside/Stages/Growth.ps1 Import
./Tools/Lakeside/Stages/Growth.ps1 Reopen
```

The growth export disables modifier application to retain shape keys. The three tunic variants and their cords share **Panel**, which applies the pilot fit. Each body has **Youth**, which increases head size relative to the body and tucks adult facial hair inside the head. All keys reopen neutral. The importer duplicates the approved paint material as M_Fitted to enable the morph shader without changing M_Paint. It imports two animation-only FBXs onto the existing Mara skeleton. The disposable pilot still uses its original four skins and no growth keys.

Blender compared the six saved variants against the original rig, rest geometry, weights, paint and UVs. It evaluated 249 youth frames per body across Idle, Pace and Reach. Both new actions passed 18 forearm contact checks in total, including the fully fitted tunics. The Limp check tracks each boot through its unequal stance intervals at 84 cm per cycle. UE reconstructed the nine bind poses after the existing FBX relative matrix warnings. A new process reopened all nine meshes with the expected skeleton and material, plus the 4.0 s and 1.4 s clips. See `Saved/FamilyFBX/Import.log` and `Reopen.log`.

### Offline visual checks

Build GenisisEditor from source. Run [Compare.ps1](../../Tools/Lakeside/Stages/Compare.ps1) once per study, tier and renderer, under the same lock. Pick a fresh label per repetition. For example, `./Tools/Lakeside/Stages/Compare.ps1 -Study Order -Tier 3 -Label Family1`. Each process uses `-OfflineLock`, hides the HUD and writes to `Saved/Lake/<label>-<Cast or Generated>-<tier>-<study>`. The camera uses follow zoom 46 and tilt 35°. Each study uses the actual Grove renderer. The camera, selected work and positions are staged for inspection. Population capacity is outside this comparison.

| Study | Inspection |
| --- | --- |
| Order | Three matched idle and walking pairs from the same reservation, one day into each stage. The pose clock restarts for each pair. Shuffle pairs before independent review. |
| Cohort | Controlled delivery followed by the same child at birth and ages 6, 13 and 18. The study advances the world clock between samples. |
| Boundaries | Compare one second before and at each three-day boundary. Pause, change housing and caregiver availability in the second comparison, then restore a compressed disk checkpoint. |
| Transitions | Cross recovery completion and age 18 on an existing actor with the same outfit. |
| Injury | Fatigue, repeated trauma, household first aid, wound dressing, disk restore, limping and recovery. |
| Automatic | An unprompted household visit, disk restore, a controlled interruption and a fresh visit. |
| Loss | A witnessed death, mourning, disk restore, a new caregiver and a second restore. |
| Handling | Inspect the late fit during turns, a tool swing, a reach and a two-handed carry. The fixture supplies a light load and then removes it. No delivery is simulated. |

Injury, Automatic, Loss and Handling each record 360 frames and encode a 12 s MP4 using FFmpeg. The event studies use selected simulation steps between poses. Clock jumps skip uneventful time. The disk fixtures use the ordinary packed world and reload it into a fresh rendering scene. They never touch a player's save. The host-only permission is enabled solely for the due step. **Body** continues to display the simulation's own schedule. No new data is serialized.

### Reading the captures

The seated pose blends out between three months and 21 months of simulation age. The early push follows travel distance. A smaller stride and a larger head distinguish older children. These are visual choices on the same rig. They add no mobility restrictions. The generated figures use joint transforms and refitted static geometry. Their garment and head dimensions update at 32 intervals, while the cast uses continuous morph weights.

The original blind review used `Saved/Blind/First51` with hidden times and paired letters. The reviewer ordered **A, C, B** for both idle and walk before receiving the key. That matches one, four and seven days after the attempt. The first two were closest. The reviewer used the belt's position relative to the pendant, the cloth and shoulder angle. No visible skin breakthrough or detached accessory was reported in these six frames.

The reviewer independently reshuffled `Pass51-Cast-3-Order` once for idle and once for walk, using the original 1920 × 1080 frames. Before revealing the hashes, they recorded **C, A, B** for idle and **A, B, C** for walk. Both matched their respective keys.

The automatic household action records a helper and patient only when treatment advances or a rescue actually supplies aid. The record expires with the current simulation second. Restoring a checkpoint does not repeat that action. An explicit offer still in progress is saved independently. A dependent's visit uses its own recorded caregiver and visit time. [FamilyMotionTest.cpp](../../Tools/FamilyMotionTest.cpp) checks the isolated and group lookups before and after interruption, a final-second water rescue, recovery, removal, snapshot equality and the infant transition. Existing CareTest and GriefTest exercise historical and current replay.

During the initial editor trial, the manual command failed. The offline council resets the control mask when the review rebuilds the scene. The repeated test logged `controlled=0 allowed=0 restored=1` when the review supplied the control mask at command time. No provider settings changed.

The following excerpts are from the `Final51` offline films at tier 3 on `01f1a9b`. Times are presentation frames at 30 Hz.

| Film | Reviewed frames and simulation result |
| --- | --- |
| Injury | Fatigue at 30, wound and collapse at 60, linen and crouched aid at 120. The same offer and facing survived a disk restore at 150. The wrap cleared at 180 with eight injury seconds remaining. The return stride after frame 300 was uninjured. |
| Automatic | No offer or helper flag. At 60 the helper crouched for one recorded second of care. The completed action cleared on restore at 120 and stayed clear on the controlled step at 180. A second visit at 240 restored the pose. |
| Loss | Resident 1 tended the seated child. Both witnesses grieved after frame 60. The adult bowed and raised a hand. Care stayed empty through the first disk reload at 120. Resident 3 took over at frame 180 and continued the visit through the second reload at 240. |
| Handling | The selected tree and axe produced a swing from frame 90. The staged pickup at 150 triggered a low reach and lift. The light timber followed both hands during the stride from 180. The fixture removed the load at 270. |

The independent reviewer confirmed that both hands stayed forward across the Injury reload and that the patient kept the same orientation. They also confirmed that the belt and cord followed the turns in Handling and the timber stayed across both hands while moving. This study exercises presentation only. The tool and inventory changes are fixture inputs. The same late-stage limits on heavy work remain in force.

### Paused handoffs

The birthday study keeps the selected garment and the original caregiver-facing pose. A first comparison exposed a 90.046° turn on the paused cast at adulthood. The generated view retained its heading. In the repaired cast the first resumed step turned 23.338°, leaving just 1.350° to the ordinary facing by sample 95. The generated path keeps the last heading on resume because its idle residents do not turn to the fireside heading.

The delivery study keeps the parent and child at the same simulation location. The renderer separates their silhouettes and aims the parent's gesture at the child's visible position. An earlier build pointed 90.046° away. Fixing the direction alone still left the prior hand pose frozen during the step past the visit. The `WristRed51` regression on `d8efdf1` detected 65.093 cm and 60.937 cm shifts at the two wrists after disk reload, while the portable checks passed. The fixture checks the actual blend and compares both wrist locations in component space with a 0.1 cm tolerance.

### Source review at 23977bc

The `Release51` captures come from UE 5.7 offscreen Editor play at `23977bc0ede70fdf5a9672fb8eaf3ecf6c452520`. All 27 study logs ended with zero provider calls. To repeat the set, run Views and Cost on both renderers at tiers 0–3 as below. At tier 3 run Order, Cohort and Transitions on both renderers, then Boundaries, Injury, Automatic, Handling and Loss on the cast. Use a fresh label. Keep the original `run.log` beside each set of frames. The approved adult assets and the two Late scenes from #180 remain unchanged.

With the HUD hidden, the independent reviewer placed the three stages in chronological order in both the idle and walking sets. The belt moves forward relative to the pendant as the tunic fills out. In both cohorts the seated child pushes forward close to the ground. At six the head still looks large relative to the shorter body. By thirteen the stride and height are closer to the adult beside them. At eighteen the two figures are of comparable height. The paused birthday kept its heading on both renderers. The cast first turned 23.338° at sample 82 and had 1.350° left at 95.

The four new 360-frame recordings reproduce the earlier film sequence. In Injury the dressing remained through reload at frame 150. It cleared at 180 while the limp was still visible during the following walk. The second restore at 270 recorded zero injury. In Automatic, care advanced from zero to one at frame 60. The helper stood after reload at 120 and stayed upright through interruption at 180. Care reached two at 240 and the helper crouched again. In Loss the surviving adult bowed and the child remained seated. Both grief flags persisted through the two restores, first with no caregiver and then with resident 3. In Handling the cord and belt followed the turns and reach, and the light timber stayed across the hands. The sampled views showed no new visible garment breakthrough, sliding load or abrupt mesh change. They cannot rule out defects between samples.

#### What changes on a paused reload

Compare the four rows of `Release51-Cast-3-Boundaries` in Before, After, Paused and Reload order. The [fixture](../../Source/Genisis/Motion/FamilyReview.inl) checks the expected stage and exact snapshot equality through disk restore. The [fit and posture inputs](../../Source/Genisis/Motion/Family.h) come from the simulation clock and the original reservation.

| Row | What the images and log show |
| --- | --- |
| 00 · day 3 | The body and cord Panel weights rose from 0.25905 to 0.25926. Both reopened at 0.25926 at simulation second 2474. The forearms moved forward on reload. |
| 01 · day 6 | Both weights rose from 0.74053 to 0.74074. Loss of shelter and a change of helper left that fit intact through reload at second 4634. |
| 02 · birth | At second 6794 the parent faced the seated child with a 0.000° heading error. The visit and tending pose were both active. |
| 03 · recovery complete | At second 8954 the parent wore the ordinary adult outfit again. The visit and tending pose were both inactive. |

The first pair shows a cosmetic idle change. The initial scene has four seconds of playback before the pause. Rebuilding [Grove](../../Source/Genisis/Grove.h) starts its unsaved presentation clock at zero. For resident 1 the [idle sampler](../../Source/Genisis/Motion/Settler.inl) then starts at 1.713 seconds within the 2.8-second Cuff gesture. It blends the arms, elbows and hands over Idle. The adult keeps the same fit, standing posture and facing. There is no child visit at this point. An identical moment of the idle animation is not preserved.

Rows 02 and 03 specifically check the visit transition that failed on `d8efdf1`. Both wrists shifted **0.000 cm** on each reload in `Release51` and in the separate `QA51Wrist` repeat. The wrist measurement applies only to those two rows.

### Comparing graphics costs

For the before run, build `353b3a6` with only the editor comparison harness from `5e3c822` and `23c050d`. Its instrumented tree is `9461794fb963455e4c2167abaacb1a272e8f833f`. Run the first four commands in each checkout for each tier from 0 to 3. Use `Control51` in the baseline checkout and `Release51` in the candidate as shown for the recorded pair. Run the report once in the candidate checkout. For repeats, replace both labels throughout with fresh ones.

```powershell
./Tools/Lakeside/Stages/Compare.ps1 -Tier 3 -Label Release51
./Tools/Lakeside/Stages/Compare.ps1 -Tier 3 -Generated -Label Release51
./Tools/Lakeside/Stages/Compare.ps1 -Tier 3 -Cost -Label Release51
./Tools/Lakeside/Stages/Compare.ps1 -Tier 3 -Generated -Cost -Label Release51
python Tools/Lakeside/Stages/Report.py ../Genisis-FamilyBaseline/Saved/Lake/Control51 Saved/Lake/Release51
```

The cost run uses a 1280 × 720 offscreen window without VSync or screenshots. It holds four residents in place, advances presentation and records consecutive wall-clock frame intervals and process working set for seven seconds after warmup. The visual runs sample the same four residents at 30 Hz through summer, winter, the return to summer and a stride. Compare the two unaffected adult men as controls. These single runs include editor overhead and cannot establish sustained speed, population capacity or the cost of loading a mesh for the first time.

In all eight paired sheets the two outer adults kept their silhouettes, changed into winter clothing and returned to summer clothing. Their stride poses matched visually. The central figures showed the intended changes in stature and tunic fit. An initial colour diagnostic dropped a frame per set and failed its length check. The repeat read all 80 original images, five per side of each pair. The largest mean absolute channel difference in either outer region was 3.842 on the raw 0–255 scale. These region averages can hide local differences.

Each cell below shows **Control51 → Release51** for one seven-second window per side. [Report.py](../../Tools/Lakeside/Stages/Report.py) derives intervals from adjacent timestamps in `samples.csv` and converts process memory to MiB. The recorded output is `Saved/FamilyReport.txt`.

| Renderer and tier | Intervals | Median ms | p95 ms | Max ms | Median MiB | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Cast 0 | 2726 → 2316 | 2.52 → 2.92 | 3.15 → 4.47 | 4.32 → 6.63 | 2761.41 → 2781.05 | 2776.48 → 2799.71 |
| Cast 1 | 2505 → 2001 | 2.77 → 3.45 | 3.22 → 5.13 | 4.11 → 6.73 | 2781.25 → 2784.65 | 2799.44 → 2804.36 |
| Cast 2 | 1770 → 1748 | 3.92 → 3.86 | 4.50 → 4.94 | 5.65 → 6.62 | 2706.18 → 2842.34 | 2827.31 → 2859.77 |
| Cast 3 | 1273 → 1144 | 5.47 → 6.08 | 6.07 → 7.56 | 7.14 → 9.17 | 2733.97 → 2770.82 | 2853.82 → 2885.05 |
| Generated 0 | 4622 → 2695 | 1.48 → 2.52 | 2.10 → 3.63 | 3.80 → 4.83 | 2511.57 → 2462.24 | 2522.29 → 2479.72 |
| Generated 1 | 4208 → 2698 | 1.63 → 2.53 | 2.25 → 3.64 | 4.02 → 5.24 | 2498.75 → 2495.73 | 2508.90 → 2514.34 |
| Generated 2 | 3016 → 2651 | 2.29 → 2.56 | 2.79 → 3.71 | 4.36 → 7.17 | 2543.35 → 2546.74 | 2559.23 → 2564.41 |
| Generated 3 | 1493 → 1283 | 4.66 → 5.36 | 5.05 → 7.02 | 8.92 → 9.17 | 2543.29 → 2518.27 | 2607.10 → 2591.65 |

The p95 frame interval rose in every pair. Procedural tier 0 had the largest median increase, 1.04 ms. Cast tier 2 had the largest median working set increase, 136.16 MiB. The runs were hours apart, so the cause remains unresolved. Repeat the pairs close together, alternating which revision runs first. The integrated 30-adult Town run and packaged checks remain pending. Live population growth stays disabled.

### Follow-up at bb4b7db

The [independent review](https://github.com/DanielssonThomas/Genisis/issues/51#issuecomment-8193668898) compared the original `353b3a6` renderer with `bb4b7db`. The stage control tree `9461794fb963455e4c2167abaacb1a272e8f833f` adds only the three comparison fixture files. The isolated Mara pilot (#180, AC4) remains a separate result.

With the HUD hidden, the reviewer ordered the stages **B, A, C** at idle and **A, B, C** walking before checking the key. Both orders were correct. The reviewer had seen earlier sessions and found the first two stages easier to distinguish at desktop size. Review covered the cohort, injury and recovery, loss and care, handling and transitions. At birth and recovery completion, both wrists shifted 0.000 cm on reload. The earlier cosmetic cuff refresh still applies. In matched moving and seasonal views across all four tiers on both renderers, surrounding adults retained their visible poses and outfits. These samples cannot exclude clipping between frames.

#### Alternating stage comparisons

For each of eight pairs, the team alternated which build ran first using the [four-resident procedure](#comparing-graphics-costs) at 1280 × 720. The `Audit51_bb4b7dbStage` comparison below shows control → candidate. No timing sample included a provider request.

| Renderer and tier | Intervals | Mean FPS | Median ms | p95 ms | Max ms | Median MiB | Peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Cast 0 | 2000 → 1945 | 285.88 → 278.02 | 3.40 → 3.49 | 5.18 → 5.42 | 9.68 → 9.55 | 2752.72 → 2784.40 | 2771.90 → 2803.39 |
| Cast 1 | 1851 → 1949 | 264.62 → 278.51 | 3.65 → 3.47 | 5.70 → 5.33 | 7.86 → 7.28 | 2671.41 → 2706.37 | 2787.24 → 2809.04 |
| Cast 2 | 1498 → 1465 | 214.15 → 209.41 | 4.60 → 4.69 | 6.17 → 6.26 | 8.66 → 9.42 | 2718.01 → 2730.02 | 2829.39 → 2848.02 |
| Cast 3 | 1031 → 1060 | 147.47 → 151.57 | 6.63 → 6.42 | 8.52 → 8.30 | 47.00 → 178.13 | 2716.76 → 2750.75 | 2854.89 → 2885.75 |
| Generated 0 | 2871 → 3124 | 410.37 → 446.39 | 2.36 → 2.17 | 3.58 → 3.22 | 6.88 → 6.12 | 2483.87 → 2501.00 | 2502.73 → 2518.47 |
| Generated 1 | 2687 → 2422 | 384.06 → 346.22 | 2.53 → 2.83 | 3.91 → 4.22 | 6.18 → 6.88 | 2492.73 → 2487.32 | 2509.33 → 2505.27 |
| Generated 2 | 2293 → 2386 | 327.79 → 341.03 | 2.92 → 2.87 | 4.62 → 4.26 | 6.43 → 5.89 | 2540.85 → 2463.04 | 2559.60 → 2558.66 |
| Generated 3 | 1290 → 1332 | 184.44 → 190.45 | 5.27 → 5.15 | 7.20 → 6.65 | 10.19 → 8.13 | 2535.08 → 2526.21 | 2596.41 → 2597.31 |

Cast median working set rose at every tier. The largest increase was 34.96 MiB at tier 1. Frame times varied in both directions. Generated tier 1 p95 rose by 0.31 ms. Cast tier 3 p95 fell by 0.22 ms while its longest interval rose from 47.00 to **178.13 ms**.

#### Town at 30 adults

The reviewer inspected all four tiers. The earlier `FamilyBase353b3a6` run (schema 44) and later `FamilyAtbb4b7db` run (schema 45) resumed the same seed 44 town at 1× with the Village camera. Each sample advanced from second 5776 to 5806 with zero provider requests. Values show earlier → later. Memory is process RSS.

| Tier | Frames | Wall s | Mean FPS | p95 ms | Max ms | Median MiB | Peak MiB | Intervals ≥100 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 6609 → 6205 | 30.0010 → 30.0026 | 220.29 → 206.82 | 5.39 → 6.42 | 8.55 → 160.73 | 2762 → 2749 | 2892 → 2882 | 0 → 1 |
| 1 | 5903 → 5804 | 30.0027 → 30.0046 | 196.75 → 193.44 | 6.05 → 6.91 | 11.14 → 11.55 | 2777 → 2783 | 2912 → 2918 | 0 → 0 |
| 2 | 4041 → 3688 | 30.0067 → 30.0076 | 134.67 → 122.90 | 8.15 → 9.79 | 10.09 → 14.16 | 2916 → 2897 | 3067 → 3036 | 0 → 0 |
| 3 | 3203 → 2942 | 30.0072 → 30.0014 | 106.74 → 98.06 | 10.10 → 12.01 | 12.86 → 65.38 | 3021 → 3022 | 3189 → 3182 | 0 → 0 |

FPS fell and p95 rose in every Town pair. At tier 0, candidate CSV line 3235 recorded **160.729 ms** with 160.6044 ms in rendering and 0.0424 ms in simulation. The world second, decision count and step count stayed unchanged. The runs were separated in time. Host load and intervening changes limit attribution. Neither study establishes a cause or qualifies population growth.

#### Packaged offline result

At `bb4b7db` all nine editor and nine packaged offline gates passed. The separate five-leg packaged 5× report was **INVALID** after 4,644 intervals, 19.999175 wall seconds, 100 simulated seconds and zero provider requests. UE 5.7 applied shadow group 1 with effective `r.ShadowQuality=3`. The historical report required 1. [#231](https://github.com/DanielssonThomas/Genisis/issues/231) tracks the mismatch and requires a fresh package. This result remains a failure.
