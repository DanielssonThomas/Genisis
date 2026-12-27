# Under cover · Genisis 4

**Independent gameplay and artistic review pending.** Local branch review/construction-4. The worktree starts at 1a239b74135a5c5e3230f2f5f724262c824555c1. The implementation and evidence ancestry includes graphics 7facdae, motion 69526a7, wildlife 571b047, review 19aae40 and the approved art tag a1624f7. Commit 1a239b7 pins the accepted wildlife and its dependencies. The nearby historical branch named milestone-4 belongs to an older storage milestone.

[Interactive review](../Saved/M4/Review.html) · [Silent reel](../Saved/M4/UnderCover.mp4) · [Development launcher](../Saved/M4/Play/Windows/Genisis.exe) · [Original editable kit](../Art/Architecture/README.md)

Keep the entire Windows folder. Use -OfflineLock for a rules-only run. Start a generated camp. The legacy demo and already started old projects keep their old construction path. Save before experimenting, since new schema 18 saves cannot be read in version 17.

## What to look for

In the seed 473 eight-person study, the opening commitments led to different site choices. Oscar chose easy access on firm ground. Dina selected a lot near Ian. Hugo preferred more space. Oscar delivered timber at 48 simulated seconds, fitted the floor at 135, raised the frame at 233, enclosed it at 338 and fitted the roof at 494. He finished inspection at 541. The step count includes paused discussion and wildlife interaction. These timings describe one seed.

The first two minutes of the reel use real offline decisions, with two frames per simulation step, intercut views of the village and Dina's lot, a mid-run Journal round trip and a midtone lift for night visibility. The last 50 seconds use controlled comparisons. The camera, supplies, phase samples and risk inputs in that section are set for review. The inspector uses actual site state. Its current terrain reading can differ from the deliberately imposed historical hazard in the stress fixture. The natural sequence does not force any injuries, defects, materials, tasks or results.

## Rule ownership

[Blueprints](../Source/Genisis/Construction/Blueprints.h) define four stable, append-only design indices, cardinal orientations, component families, entrances, pile anchors and work courses. The existing kit supplies the room footprint, bed capacity, nominal protection and incremental upgrade costs. All first builds use the historical six-unit timber budget. The ladder of cumulative work endpoints is 12, 30, 54, 78, 112, 137, 168 and 180. First contact with a supplied course transfers its timber to the installed count as effort advances. The last unit secures the inspected roof.

| Design | Knowledge | Extra pack inputs at default costs | Effort | Reclaimed fitted share |
|---|---|---|---:|---:|
| Bough shelter | Branches | None | 0.76 | 50% |
| Timber croft | Branches | None | 1.00 | 62% |
| Gabled lodge | Joinery and cordage | 3 shaped wood and 2 fibre | 1.16 | 72% |
| Raised lodge | Raised design and cordage | 4 shaped wood, 4 stone and 2 fibre | 1.30 | 80% |

* [Sites](../Source/Genisis/Construction/Sites.inl) sample a bounded local disk. The initial visible candidate is provisional. The actual choice requires known available timber, acceptable needs, sight, approach clearance and a feasible plan. Scoring uses water when known, current position, local work and timber haul, the central trail, visible neighbours, ties, endorsed proposals, danger and ground. Candidate validation uses spatial tree buckets and fixed standing stock. A single ordered claim check covers the site, door, outer approach and pile. Repeated failures wait 20 seconds. Paused conversations do not advance the construction clock.
* [Inventory](../Source/Genisis/Construction/Inventory.inl) derives leases from the existing stand owner, cargo from load, receipts from wood, and consumption from work. The original pole-for-bed contract allows joint delivery. A helper has no second copy of the pole. Cancellation uses the normal release and drop paths. On retirement the whole loose pile and the floored salvage fraction of fitted parts are returned. Timber appears in dropped-stock slots. Recovered stone and bindings return to the owner. Salvage is intentionally lossy. Existing furniture is lost on collapse.
* [Work](../Source/Genisis/Construction/Work.inl) distinguishes heavy work from fitting and applies phase-specific axe, masonry and cordage bonuses. Tool use is optional at this technology stage. No sex multiplier. Joint assistance uses completed pole delivery. Practice, fatigue, stamina, material choice, and mud affect outcomes. One deterministic draw each at footing, frame and roof can reduce fit quality. No frame-based randomness. The existing community upgrade job remains the route for improving an occupied home.
* [Integrity](../Source/Genisis/Construction/Integrity.inl) checks every 30 simulation seconds per owner. Wet or unstable lots can be compacted and drained, or an exposed, untrained settler can skip the extra time. Movement and needs can interrupt both construction and maintenance. Poor fits increase wear. Cracks below 72% trigger maintenance. Leaks below 42% and evacuation below 25% precede collapse. A successful brace consumes one stick or two for a raised house and 24 work ticks. A stale unfinished project is released after 420 seconds without progress if flooded or no longer needed, or after 900 seconds stalled. The next feasible survey can relocate.
* [Grove](../Source/Genisis/Construction/Architecture.inl) maps simulation state to shared mesh instances. Query and Outline use the same per-owner module slots. One state change updates the assembly batches. The game has no per-board actors. The scene and pilot are recoverable at 634dcc9 and dbdc1c5. The [art handover](../Art/Architecture/README.md) includes the indexed Craft 3D lessons.

## Integration

[Shared M4 contract](../../Genisis-Coordination/M4-Contracts.md). Use one-based Person.id externally and zero-based resident indices in Storm. Metres east and south map to Unreal centimetres (−south, east, up). The only simulation time is Storm.time in seconds. A day is 720 seconds.

M3.1 can consume constructionAnchor(i) for Build, checking active each sample and discarding a stale focus on retask, travel, threat or interruption. Use the outward direction, contact, working height, course, tool, progress and effort. It is an alignment target. No animation notify changes stock. M5 should replace the local assessment sampler with its ground service and map its normalized fields onto the hazard calculation. shelter(i) provides enclosure, roof, insulation, protection, condition and assigned versus available places. An assignment can persist while the resident is away. There is no M4 species, temperature, fatigue or weather generator.

Shared join points include Storm, Fireside and Delegation, Choices and Exchange, Community, Movement and Perception, Journal, Grove, Query and Outline, the site and person inspectors, the opt-in Lakeside capture hooks, README and Tools/Check. Journal serializes the project next to the resident. Position, partner, bed, load, stock and tree leases retain their original owners. No asset reference is serialized. Merge the M4 and M5 schema changes explicitly. Both start from 17. Never exchange branch-specific saves on the assumption that equal version numbers imply compatible layouts.

## Verification and reproduction

Axiom doctor for Codex reported host 0.180.0, installed enabled plugin 1.0.1-win.1, policy v2, matching cache and prompt, six skills and trusted sessionStart and preToolUse hooks. Its enforcement field was not_run. Context, design, verification, diagnosis and knowledge instructions were used. No delegation. The installed Craft 3D skill, Blender, Unreal, delivery, checks, Genisis style and prior failure references guided the pilot. The object sheet was a target and the recovered cast screenshot was a baseline. No installed skill changes.

Run from the root with UE 5.7.4 and MSVC 2022. The wrapper acquires the shared HeavyWork.lock atomically with process ownership and typed DeleteOnClose. If a lock survives another tool, verify the recorded process and its work have exited before recovery. Never interrupt another worktree. Outputs are local and ignored by Git.

```powershell
./Tools/Construction/Exclusive.ps1 validation { ./Tools/Check.ps1 }
./Tools/Construction/Exclusive.ps1 editor { Build-Editor }
./Tools/Construction/Exclusive.ps1 atlas { ./Tools/Construction/Capture.ps1 atlas ConstructionAtlas }
./Tools/Construction/Exclusive.ps1 film {
    ./Tools/Construction/Capture.ps1 tour ConstructionTour 8 -Reel
    ./Tools/Construction/Capture.ps1 gallery ConstructionAtlas -Reel
}
$python='C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/ThirdParty/Python3/Win64/python.exe'
& $python Tools/Construction/Film.py
Copy-Item Tools/Construction/Review.html Saved/M4/Review.html
```

For the playable archive, follow the README BuildCookRun procedure with -archivedirectory=$pwd/Saved/M4/Play inside the exclusive wrapper. Test the inner executable with -StorageCheck -OfflineLock and the existing Tools/Lakeside/Capture.ps1 modes Stills and Targets. Use the optional -exe argument of the construction capture script to run Atlas at tier 0 or the eight-person Tour at tier 2 in the package.



## Acceptance evidence

These links point to the local review worktree. The Git history carries code, checks, sources and imported assets. Keep Saved/M4 and Saved/Lake beside it for the captures and playable package.

| Area | Result and scope |
|---|---|
| Regression sequence | The first failing case exposed preassigned lots. A later [unsafe roof regression](../Saved/M4/UnsafeRoof.txt) found 1.0 roof coverage and 0.0555584 protection after evacuation. The render batch also used a different condition threshold. Project.safe now controls the visual roof, its cache, capacity and reported coverage. |
| Repository | [Final Check](../Saved/M4/FinalCheck.txt) passed. This includes the existing high-level simulations, 29 seed runs, motion, selection and the [construction fixture](../Tools/ConstructionTest.cpp). The optional external Replay input was absent. |
| Ownership | The controlled fixture blocks a centre, door, outer approach and pile in turn and compares snapshots on failed claims. Two residents compete for one lot. A barren stand defers work. An individual transfers one unit from tree to load to pile to installed material. A pair jointly carries three, drops the load on interruption and completes a separate delivery with a guest agreement. |
| Progress and persistence | The fixture resumes mid-work, compares deterministic snapshots over 3,000 offline steps and ends with eight roofs and more than one design. It also checks a schema 17 fixture at work 74. Recovered lumber is checked on retirement and collapse. Legacy save evidence is a synthesized versioned record. |
| Capability and damage | Controlled direct build took 188 work seconds with one defect for the novice and 105 with none for the trained worker. This comparison varies several attributes. A separate fitting check changes axe access alone. Rock and wet mud produce different wear, with and without reinforcement. Repair consumes a stick. Severe neglect releases the claim and recovers three of six croft units. |
| Protected art | 35 original objects at 8669a23 and 70 wildlife objects at a1624f7 passed. Four deliberate substitutions in isolated baseline tests were rejected. Mara and Hare geometry and action checks passed. No edits to protected paths. |
| Art pipeline | [Blender reopen](../Saved/M4/family-art.txt), [Unreal import](../Saved/M4/family-import.log) and [repeat import](../Saved/M4/repeat-import.log) verified 22 modules. The [tier 0 packaged gallery](../Saved/M4/low/log.txt) and [tier 2 editor gallery](../Saved/M4/atlas/log.txt) loaded all 22, including separate stacks of stone, shaped wood and poles. |
| Build and selection | [GenisisEditor](../Saved/M4/packaged-build.txt) and [Win64 Development](../Saved/M4/Package.log) passed. Packaged [storage](../Saved/M4/Storage.log), [three selection cases and disk reload](../Saved/Lake/M4Stills/log.txt), and [22 target checks](../Saved/Lake/M4Targets/log.txt) passed. The new inspector plate selects a site by ID. The historical target suite does not click every new module. |
| Movie | The [offline camera run](../Saved/M4/tour/log.txt) and [controlled study](../Saved/M4/gallery/log.txt) were recorded at 634dcc9 before the evacuation repair and mixed kit plate. The [final package](../Saved/M4/packaged/log.txt) repeated all 72 logged milestones with zero provider calls, round-tripped at time 272 and produced 29 fresh views. Review uses the final build's still gallery. The silent H.264 reel decodes to 4,080 frames at 24 fps. |

## Matched performance

The baseline is 1a239b7 with the opt-in measurement harness from 00e1460. Use a separate worktree for that checkpoint. Use the same command with Before or After as the label prefix in the appropriate tree. Copy both Before output folders to Saved/Lake in the review worktree for comparison. Use empty output directories because the original working set logger appends samples.

```powershell
./Tools/Construction/Exclusive.ps1 timing {
    foreach($n in 8,30){
        while(Test-Workload){Start-Sleep 3}
        ./Tools/Lakeside/Capture.ps1 -Mode FieldBench -Offscreen -ConstructionBench -Population $n -Tier 2 -Label "After$n"
    }
}
& $python Tools/Construction/Compare.py
```

RTX 4070 SUPER, UE 5.7 Editor game mode, D3D12, 1920 × 1080 offscreen, High and maximum range. Seed 473, provider calls disabled. The run advances to 260 or 1,800 simulated seconds and continues at 1× during camera timing. Conversations interrupt the simulation clock. Active and roof counts are taken at the end of pre-roll. Close inspection tracks resident zero's site from 10–20 wall seconds. Maximum overview uses 20.5–30 seconds. Nearest-rank intervals exclude the camera change. Pre-roll is elapsed simulation loop time divided by step calls, including discussion turns. Memory columns repeat run peaks sampled about once a second. Device memory includes the desktop and other applications. Each row represents one window, with no claim of statistical significance.

| Run | Camera | Frames | Median ms | P95 ms | Peak RSS MiB | Device MiB | Pre-roll ms/step | Active | Roofs |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Before / 8 | Close | 2106 | 4.68 | 5.72 | 2875 | 5718 | 0.0556 | 8 | 0 |
| Before / 8 | Overview | 765 | 12.42 | 13.31 | 2875 | 5718 | 0.0556 | 8 | 0 |
| After / 8 | Close | 1980 | 4.96 | 6.59 | 2841 | 5967 | 0.0748 | 8 | 0 |
| After / 8 | Overview | 741 | 12.65 | 14.39 | 2841 | 5967 | 0.0748 | 8 | 0 |
| Before / 30 | Close | 1479 | 6.71 | 8.02 | 3201 | 6134 | 0.1533 | 4 | 26 |
| Before / 30 | Overview | 675 | 14.01 | 15.18 | 3201 | 6134 | 0.1533 | 4 | 26 |
| After / 30 | Close | 1178 | 8.34 | 10.55 | 3010 | 6078 | 0.1512 | 14 | 14 |
| After / 30 | Overview | 638 | 14.74 | 16.69 | 3010 | 6078 | 0.1512 | 14 | 14 |

The largest change was the 30-person close view. Median frame time rose 1.63 ms (24%). Median game thread rose from 1.66 to 2.07 ms. Render thread rose from 6.74 to 8.34 ms and GPU from 6.47 to 8.06 ms. The latter two overlap and should not be added. In overview the GPU median rose from 13.84 to 14.29 ms. The comparison points to a rendering cost in the new scene. The [before](../Saved/Lake/Before30FieldBench/Inspection.png) and [after](../Saved/Lake/After30FieldBench/Inspection.png) track different lots, foliage and building states, so they cannot isolate mesh cost. Pre-roll per step was similar at 30. At eight it rose by 0.0192 ms, with survey work concentrated near the beginning. No competing editor, compiler, encoder or Blender process was observed at the final benchmark starts.

Development pace changed too. At the 30-person checkpoint there were 12 fewer finished roofs and 10 more partly built lots. The simulation completed 2,435 step calls to reach that point against 2,139 before. Visible timber, travel, interrupted work and sharing can all affect completion. It is not guaranteed that each settler will obtain a private house. The timing scripts count active lots with progress or receipts. Untouched claims are excluded.

## Review boundary and recovery

* Automated and rendered checks passed in the conditions above. No unresolved test failures. An initial package attempt stopped at a freshness guard before the repair was applied. The successful package was built afterward. The final low and high galleries agreed on all 16 controlled checkpoints and 32 graphics state samples. The offline tour agreed on 52 state samples. The review opened in Chrome and a local script exercised 30 slides, navigation, image paths and all four links.
* Live inference, integration with the two parallel branches, exhaustive crowd navigation, extended profiling beyond 30 residents and independent human review remain untested. The requested Astra 6.3 High model could not be selected in this session. Axiom hook execution was not independently established by the installation check.
* Joint work uses the existing paired haul, with a single owner fitting the structure. Work strokes can miss their target until M3.1 adopts anchors. The terrain fallback uses existing relief, wetness, biome and bank distance. M5 owns richer ground and material information. Local clearance cannot guarantee a path through every later crowd. Visual stages change at work boundaries. Fibre is counted as kit and has no separate pile mesh. Component meshes load on first use. There is no physical debris simulation.
* For recovery, preserve the whole review tree including Saved. Create a separate worktree from 1a239b7 for the previous game or from the review branch for construction. Restore a backup of the matching save version, or load a pre-18 copy in the new game and save to a separate slot. Never overwrite the original with a schema 18 record intended for the old version. Use the workshop procedure for the architecture alone. Do not regenerate the frozen cast or woodland.

## Construction completion on review/construction-4

The integration starting point is 8eadf62cf0e189bd911f372ae8d81755816c8fd3. Scope covers access to an active lot, recovery of interrupted loads and cost isolation. The earlier film, package and performance table describe the original review. Use a fresh editor build for this follow-up. Frozen art, simulation clock, decision provider, Journal schema 18 and existing reservation and retirement rules are preserved.

### Reproducing navigation

Use Storm(473,false,30), settle(), then 6,000 step() calls with offline rules. For each unfinished project sample resident id, xy, site, current task, source, partner, work and delivered timber every 500 steps. The [initial trace](../Saved/M4/trace.txt) showed IDs 15 and 28 repeatedly at the same positions across thirst emergencies. Resident 28 stopped to drink and eventually lost a site with three timber units delivered and 112 work units complete. At 1,291 and 5,089 simulation seconds the [detail trace](../Saved/M4/trace2.txt) showed the same terrain state at these positions and no water diversion. ID 15 was at (−1.20612, 10.8084) between lot 1 at (−3.47, 11.3566) and a trunk at (−1, 10). The target spring was (−16, 4).

The [first full run](../Saved/M4/CompletionRed.txt) reached the new regression after the protected checks. A single worker moved zero metres in 20 attempts at the recorded coordinates. A second fixture demonstrated a claim covering loose timber. A one-step retreat travelled 0.223 m net and oscillated at the corner. The delivered fallback checks a local 21 × 21 grid only after the regular headings fail or recovery is active. It chooses the first swept step of a route to better ground using the existing collision checks. Each following tick checks the changing crowd again. The search uses temporary storage and the existing crowd progress fields. Its range is bounded to seven metres along either axis at normal speed. It can still fail against wider barriers, temporary flooding or sustained congestion.

A local stand-index lookup now excludes stocked drops under a footprint and its work clearances. The [second full run](../Saved/M4/DropRed.txt) exposed two helpers waiting on a salvaged log. Recovered supplies have IDs after the first 90 standing trees. Two bodies spaced 0.8 m apart could never both enter the original 0.06 m pickup radius. Both partners now use the 0.91 m tree pickup tolerance during Lift at the reserved drop. The existing reservation owner still transfers stock exactly once. Delivery still requires reaching separate staging positions. The regression checks every tick of separation and the transfer of three units. Partner timeout, hunger, work rate, tool requirements and collapse still apply.

### Matched camera study

From the same editor build run the following in PowerShell. Use a fresh label per run. Capture the full scene and the same scene without the architecture batches. The bare option requires both the construction benchmark and the frozen clock. It retains shrub clearance and all non-module rendering. The normal view keeps every shadow and uses the existing mesh batches. Both use the same fixed orientation and camera cut as the original 30-resident test.

```powershell
./Tools/Construction/Exclusive.ps1 completion {
    Build-Editor
    ./Tools/Construction/Study.ps1 CompletionAfter Live
    ./Tools/Construction/Study.ps1 FullSample Frozen
    ./Tools/Construction/Study.ps1 BareSample Bare
}
./Tools/Construction/Exclusive.ps1 finish { ./Tools/Check.ps1 }
./Tools/Construction/Exclusive.ps1 play {
    ./Tools/Construction/Capture.ps1 CompletionTour ConstructionTour 8
    ./Tools/Lakeside/Capture.ps1 -Mode Stills -Tier 2 -Label Completion -Offscreen
}
```

### Final source validation

[Final Check](../Saved/M4/CompletionFinal.txt) exited successfully with the original 35 plus 70 art pins, movement and storage checks, rejection probes, 29 seeded checks, migration and the expanded construction suite. The direct offline comparison recorded 188 versus 105 seconds and one versus zero defects. The original eight-person test requires more than one layout, partial deliveries, completion and a deterministic reload. It finished with seven roofs. The [fresh editor build](../Saved/M4/CompletionLive-build.txt) passed after moving the drop reach logic from an incorrect obstacle helper to the travel routine. The first attempt failed compilation and produced no gameplay evidence. A [live eight-person tour](../Saved/M4/CompletionTour/log.txt) observed a byte-stable round trip at t=272, completed work 180 with six timber by t=544 and made zero provider calls. The [new stills](../Saved/Lake/CompletionStills/log.txt) passed three selection cases and disk save and restore. Check and editor work ran one job at a time under the shared lock.

At step 6,000 the [final trace](../Saved/M4/trace5.txt) had 27 finished roofs at 5,063 simulated seconds versus 20 at 5,089 before. Residents 15 and 28 both reached 180. Residents 5 and 27 had zero work and 20 was at work 66. A completed roof count is not a count of homeless residents since hosts can offer a second place. The ordinary 30-person soak recorded 30, 15 and 30 roofs for seed 731 and 30, 16 and 30 for seed 882 across the three biomes. Needs, bed sharing, geography and resource scarcity still matter.

The independent [M4 contract](../../Genisis-Coordination/M4-Contracts.md) specifies sample invalidation, units, ownership and migration. Offline checks cover this branch alone. Combined M31/M5 behavior, external inference, sustained play above thirty and a combined package belong to integration. For rollback create a worktree from 8eadf62, restore the matching executable and repeat the original seed on a fresh world. Replay after this navigation change can produce different future decisions and sites from the same valid save.


Times in ms. Median and nearest rank p95 use successive wall intervals within the original close (10 to 20 seconds) and overview (20.5 to 30) windows. Last three columns give median Unreal counters. Offline calls stayed at zero.

| 30 residents | Camera | Frames | Median | p95 | Game | Render | GPU |
|---|---|---:|---:|---:|---:|---:|---:|
| [8eadf62](../Saved/Lake/CompletionBefore/timing.csv) | Close | 1138 | 8.73 | 10.98 | 2.08 | 8.72 | 8.36 |
| Candidate | Close | 1256 | 7.83 | 10.13 | 1.90 | 7.82 | 7.57 |
| 8eadf62 | Overview | 610 | 15.52 | 17.36 | 2.18 | 15.53 | 15.16 |
| [Candidate](../Saved/Lake/CompletionAfter/timing.csv) | Overview | 623 | 15.18 | 17.06 | 1.92 | 15.14 | 14.81 |
| [Frozen](../Saved/Lake/FullSample/timing.csv) | Close | 1257 | 7.88 | 9.95 | 2.01 | 7.87 | 7.58 |
| [Bare](../Saved/Lake/BareSample/timing.csv) | Close | 1301 | 7.56 | 9.89 | 2.02 | 7.57 | 7.27 |
| Frozen | Overview | 622 | 15.21 | 17.10 | 2.03 | 15.19 | 14.82 |
| Bare | Overview | 642 | 14.70 | 16.31 | 2.01 | 14.65 | 14.26 |

Live at 1,800 seconds went from 14 roofs and 14 worksites to 21 and nine. The pre-roll took 443.485 ms over 2,435 calls before and 446.653 ms over 2,291 calls after. Per-call cost rose from 0.1821 to 0.1950 ms. The close camera moved with the owner's chosen lot. The live comparison includes the changed environment and timing. It provides no isolated optimization claim.

The [full](../Saved/Lake/FullSample/Inspection.png) and [bare](../Saved/Lake/BareSample/Inspection.png) captures share focus (−3.47, 11.36), zoom 40, yaw 24, tilt 36 and frozen simulation hash 20edfbe4 at 1,800 seconds. Visual inspection confirms the roof, walls, stock and supports disappear together while the cleared ground and vegetation stay in place. The estimated incremental cost of drawing the module set was 0.32 ms close and 0.51 ms wide. The original 1.63 ms close difference includes layout, other residents, trees, occupancy and replacement of the earlier home. One pair of samples cannot apportion that original difference. The constant time and state in the frozen runs exclude simulation-driven instance rebuilds. Grove already shares instances by mesh, reuses material slots and skips unchanged lots. A change to batching or shadows would need stronger evidence. No production rendering optimization was justified by this comparison.

No art or package regeneration. The heavy jobs used the exclusive wrapper, including the 8eadf62 baseline and the three fresh follow-up samples. See the [tool](../Tools/Construction/Study.ps1) for the diagnostic switches. Keep the two simulation runs and the two frozen runs distinct in any future comparison.
