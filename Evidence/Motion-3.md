# Genisis · Milestone 3 motion review

Prepared for independent visual review on Windows, 27 December 2026. This is a local review build. Artistic acceptance remains open. Work stops at motion and expression.

[Offline gallery](../Saved/Lake/Motion.html) · [2 min 48 s reel](../Saved/Lake/Genisis-M3.mp4) · [Activity inventory](Motion-coverage.csv) · [Windows Development](../Saved/Lake/M3Final/Windows/Genisis.exe) · [Edit and rebuild](../Art/Motion/README.md)

Keep the executable in its Windows directory with Engine and Genisis. For a strict offline start use `./Saved/Lake/M3Final/Windows/Genisis.exe -OfflineLock`. For the two-person reference scene add `-Lakeside -Fidelity=3`, then press Space. The pages, recordings, measurements, logs and archive are local outputs in the worktree under Saved. The branch contains their sources and the imported animation assets.

## Baseline and authority

The original working directory on architectural-review at 2f8b1df contained unrelated, uncommitted changes. A temporary index comparison, including the untracked project files, matched the Milestone 2 tree at 7facdae. That checkout was left in place. The independent Genisis-M3 worktree uses review/motion-3 with checkpoint/m3-baseline at 7facdae. The previous visual reference is [M1 recovery](M1-Recovery.md). [Graphics 2](Graphics-2.md) describes the inherited controls, terrain profiles and benchmark.

* Native preflight ran the installed CLI at D:/ai-repositories/Axiom-0180/packages/cli/dist/index.js with `doctor --codex`. Host 0.180.0 discovered enabled axiom@axiom-local 1.0.1-win.1 with matching cache and prompt. Core v2 AX-01 through AX-09 was present with digest `fd37c9561f559f04d59717f7b5b0fe32bf19acffaf5f0397d283ab49032acfeb`.
* The live skill inventory contained context, design, diagnose, verify, knowledge and delegate. The first five informed the baseline, ownership, bind investigation, red/green checks and documentation. No worker was launched.
* Trusted SessionStart startup and PreToolUse Bash / collaborationspawn_agent handlers were installed. A replay against the startup handler checked all six skill hashes. A live negative probe for an absent animation_preflight_absent.json task brief was blocked. The doctor itself reported enforcement not_run. The probe verifies that one rejection path. No independent receipt proves the automatic startup invocation or universal enforcement.
* Read the repository contract, axioms, plan, controls, roadmap, earlier evidence and handovers before editing. The simulation owns time, path outcomes, targets, inventory, dialogue and decisions. No new game state, save fields, provider calls, damage, success rules or model downloads. Existing Journal and Storage contracts remain unchanged.

## Incremental implementation

| Checkpoint | Scope |
| --- | --- |
| 7facdae | Fresh pre-change source build, field measurements, conversation, walking and hare captures |
| d4a4480 | One settler and one hare. Editable Pace and Spring, first Blender and Unreal inspections, corrected toe clearance |
| d0409ee | Shared action library, speed and intent resolver, gait, speech, reach and alignment |
| 613eedf | Rigid wildlife motion, props, queries and outline correspondence, motion studies and pose audit |
| 45e302d | Spacing for charging animals, adjusted study path and generated-camp regression |

[Intent](../Source/Genisis/Motion/Intent.h) maps existing tasks and dialogue to presentation. [Performance](../Source/Genisis/Motion/Performance.h) retains only current beats, last sampled pose, stride and short inventory feedback. [Conversation](../Source/Genisis/Motion/Conversation.inl) prioritizes role, context, relationship, tone, choice and proposal, with lightweight speech cues. A listener can react 0.28–0.80 s later. Known work destinations can influence gaze. Individual social state, fatigue, injury and deterministic phase offsets shape the result. Three variant slots per category can share gestures or permit silence. A new line replaces the old beat. No generated text or audio is requested.

[Playback](../Source/Genisis/Lakeside/Playback.inl) reuses the established poseable components, cords and UE animation sequences. [Settler](../Source/Genisis/Motion/Settler.inl) layers both arms over travel and applies component-axis head and chest deltas. [Blend](../Source/Genisis/Motion/Blend.inl) blends from the last displayed pose, uses a two-link leg adjustment of at most 5 cm and caches local transforms. Distance advances stride up to three cycles per second at 1× and 2.2 at higher rates. Turns are damped. Fast play shortens transitions and suppresses stale beats. No root motion or animation notifies control the world.

These small rigs already had a direct pose owner. Blend Spaces, animation blueprints and montages would introduce another time and interruption graph. Masked pose samples and local additive rotations provide the required layers here. Closed-form leg alignment avoids another Control Rig asset. The UE Animation Budget Allocator targets budgeted skeletal mesh components. This project drives poseable components manually. The existing Sync budget now skips non-priority skeletons outside a broad view cone, with roughly 67 ms sampling beyond 21 m and 200 ms beyond 65 m. Selected, tracked, speaking and active working subjects receive priority. This is coarse culling. Some off-screen work and simple rigid animation remain. Clock and simulation progression are independent of pose evaluation.

[Quadruped](../Source/Genisis/Motion/Quadruped.inl) poses the original boar and bear shapes as a rigid torso, head and four legs. Species vary in stride length, phase, pitch, rest depth and roll. The query and outline code follows the parts and handheld instances. The encounter correction reserves display space at the muzzle for an opponent. It leaves the animal's true position and outcome unchanged. No new combat or collision mechanics were added.

## Integrity and deformation

The 35-object Git check remains pinned to 8669a23. All 35 passed. Recovery reported relative bind matrix mismatches on ten regenerated skins. The rejected generator included a rounding correction. The available evidence does not establish rounding as the only cause. The archived bind correction was not applied to the recovered models. Animation-only FBX against existing skeletons eliminates skin and material import here. [Import log](../Saved/Motion/Import.log) records all 31 paths and no bind-pose warning. This does not certify a future full mesh reimport.

| Check | Observation |
| --- | --- |
| Rest and variant comparison | Same hierarchy, local rest matrices, geometry, topology, influences, paint, UVs, material graphs, old keys and evaluated original poses. Only named new actions admitted. No weighting or rig exception. |
| [Blender audit](../Saved/Motion/ApproachCheck.log) | 28 settler sequences over 1,174 samples and three hare sequences over 117. Checked finite vertices, rigid bone transforms, root, weights, authored stance and core drift. |
| [Surface audit](../Saved/Motion/Library2.log) | No missing required sleeve, arm, hare body, paw, hip, ear or head surface crossings in new clip samples. Maximum edge ratios include 3.420× on Point at a shoulder seam and 1.912× on Nibble at Chest/Spine. Local edges are not body volume. |
| [Wardrobe](../Saved/Motion/Wardrobe.log) | Mara tested at bake, then Finn, Birch, Linn, MaraWinter and FinnWinter. The forearm versus tunic intersections seen in earlier Sip and Bite poses were corrected and the check repeated. |
| [Principal widths](../Saved/Motion/Sections.log) | Mara ring samples on both sides. M1 and M3 minimum ratios to rest were 0.825 / 0.845 at wrist, 0.597 / 0.589 at elbow, 0.744 / 0.799 at shoulder, 0.720 / 0.584 at knee and 0.941 / 0.927 at ankle. The deep Scoop bends more than Reach. Upper arm and thigh rings remained at 1.000. Peak new wrist and boot local changes were 8.41° and 9.58° per key sample. These are diagnostics, without a new artistic acceptance threshold. |
| Pose and stance | Rigid head sample residual below 0.001 cm. Low abdomen sample residual relative to Spine at most 0.655 cm. Authored horizontal ankle residuals in cm were 0.482 Pace, 0.480 Dash and 0.489 Creep. These are local samples, not a world-space sliding guarantee. |
| UE playback | MotionAudit checked valid final local transforms, rest scale and translation limits including interrupted blends on evaluated skeletal actors. It does not read back all skinned GPU vertices. Ordinary source and packaged controller runs sampled state snapshots before and after rendering. |

## Matched performance

UE 5.7.4, D3D12, RTX 4070 SUPER, 1920 × 1080, source game, uncapped, 1× requested. Seed 473 with the same capture arguments and views on both revisions. One 20 s slice after 10 s warm-up per row. Times overlap. Memory is sampled peak working set and whole-adapter MiB including startup. [CSV](../Saved/Lake/Measurements.csv)

| Camp | Build | Frames | p50 / p95 / p99 ms | Game / render / GPU p50 ms | RAM / VRAM | Clock/s |
| --- | --- | ---: | --- | --- | --- | ---: |
| 8 Ultra | Before | 3151 | 6.302 / 7.245 / 7.817 | 1.324 / 6.284 / 5.890 | 2872 / 5916 | 0.35 |
| 8 Ultra | After | 3176 | 6.270 / 6.869 / 7.286 | 1.243 / 6.259 / 5.930 | 2869 / 5304 | 0.45 |
| 30 High | Before | 3344 | 5.956 / 6.788 / 7.391 | 1.481 / 5.942 / 5.566 | 2972 / 5279 | 0 |
| 30 High | After | 3377 | 5.872 / 6.531 / 6.990 | 1.302 / 5.840 / 5.543 | 2974 / 4857 | 0 |
| Developed High | Before | 2754 | 7.216 / 8.693 / 12.225 | 2.267 / 7.214 / 6.812 | 3192 / 5312 | 0.55 |
| Developed High | After | 2709 | 7.291 / 8.478 / 11.508 | 2.107 / 7.267 / 6.960 | 3227 / 5156 | 0.55 |

The developed median rose by 0.075 ms, about 1%. Its 95th percentile fell by 0.215 ms. The two opening medians changed by less than 0.1 ms. The 30-person meeting held village time throughout both samples. Developed time advanced from 1205 to 1216. This is a rendering comparison. It cannot establish maximum tick throughput, statistically significant speedup or a dedicated VRAM saving. No local AI contention test was performed.

## Running verification and open limits

**Passed.** [Tools/Check.ps1 output](../Saved/Motion/ApproachCheck.log) includes the original protected checks, portable selection, silhouettes, watershed, wildlife, fireside, storm, village, decisions, camp, storage, contracts, soak and motion checks. Replay compiled. [GenisisEditor](../Saved/Motion/Build2.log) and [Win64 Development cook and archive](../Saved/Motion/Package2.log) succeeded. The cook reported zero errors and zero warnings. No custom UE Automation spec was found. The running fixtures use this project's own controller gates.

* Source game Storage, Tick, Observer, Inspection and Desktop passed. Targets exercised 18 cases per preset with enlarged UI on Low. Stills exercised three selections and a disk reload on each preset. WalkerTrack and AnimalTrack each passed six hover, selection, movement and follow checks. See [settler](../Saved/Lake/WalkerTrack/log.txt) and [hare](../Saved/Lake/AnimalTrack/log.txt). The outline and inspector are visible in both recordings.
* The original M3 cook passed Targets, Stills, Inspection, Track, Storage and Tick. After the bear change the new editor ran the encounter, Storage, Tick, Observer all 72 target cases across the four presets, High disk reload and matched benchmarks again. The new archive passed [Targets](../Saved/Lake/FinalTargets/log.txt), [Stills](../Saved/Lake/FinalStills/log.txt), [Inspection](../Saved/Motion/CookInspection.log), [Storage](../Saved/Motion/CookStorage.log) and [Tick](../Saved/Motion/CookTick.log). Earlier controller footage concerns the unchanged settler and hare path. The current charge sequence comes from the corrected archive.
* Re-recorded studies 1–8 and 11 plus actual generated-camp studies 9 and 10 using the final cook. Isolated studies force inputs and camera positions. The speed and follow studies advance the offline sim from a generated camp at tick 1200. [Clock trace](../Saved/Lake/Camp4-9/log.txt) shows 1200 at paused frame 90, 1201 at paused frame 120, still 1201 at frame 150, 5× and 25× requests and a return to 1×. No provider calls. Time can hold during dialogue and encounters.
* The 5,032-frame H.264 reel runs 167.73 s at 1280 × 720, 30 fps. No added audio, interpolation or post-processing. [Chapter times](../Saved/Lake/chapters.txt). The gallery distinguishes fixed-step UE studies, controller captures, unaltered encounters and Blender diagnostics. The [decode check](../Saved/Motion/Decode.log) passed for all 48 linked videos. A local Chrome run loaded metadata for 42 players without errors. Half-speed playback, next frame, looping, a search across 46 entries and a 390 px viewport were exercised. All files are local. Recorded playback is separate from uncapped performance measurement.

**Failures encountered.** The first full run with the motion fixture flagged the missing resolver. Later work caught ground penetration by extended toes, forearms crossing the tunic, disagreement words overriding explicit agreement, and the bear covering its opponent. The encounter regression went red on the missing approach function in [ApproachRed](../Saved/Motion/ApproachRed.log) before implementation. Corrected and rerun. One High run [missed a boar hover](../Saved/Lake/Source2Targets/log.txt) during concurrent recording. [Isolated repeat](../Saved/Lake/Fresh2Targets/log.txt) passed 18/18. The exact cause of the one miss is unproven.

**Blocked or unrun.** No required build or local runtime gate is blocked. No user replay input was supplied, so Replay was not executed. No live AI inference, separate machine, controller input on other displays, exhaustive save archive, manual override round trip or long thermal soak. Automated checks cannot certify every grip, skin triangle, pose transition or emotional reading.

**Remaining visual limits.** The original face has no blinking rig or articulated fingers. Look and emotion use the head, torso and arms. Directional gaze is approximate. Cautious travel and running are selected by distance, and the reel forces a jump phase. A spontaneous qualifying log crossing was not observed. At sharp pivots, on steep ground and at high speed, feet can slide. The deeper pickup can pinch at the knee. The boar and bear retain rigid leg segments. The bear encounter can still show close contact on collapse and an abrupt recovery. Some props and buildings can obscure hands or feet. The tool arc does not solve contact per surface. Shared timber is displayed at its owner's grip without a two-settler constraint. Pack stores supplies between short inventory cues. One-tick transactions, crafting variants, new assignments and aid can use shared poses or have no dedicated visual beat. Occupancy loss, every possible retask and every outfit/terrain combination were not individually observed in the game. [Coverage](Motion-coverage.csv) separates sampled actions, portable checks and fallback-only cases.

## Reproduce locally

Start from an editor build and the committed packages. The [art guide](../Art/Motion/README.md) includes initial setup and Blender diagnostics. Use an isolated baseline checkout at 7facdae for the Before captures and keep those outputs in Saved/Lake beside the After runs. Do not copy the baseline binaries into the new checkout. Run one game at a time for pointer checks and benchmark runs. Replace the labels with Before in the baseline checkout. For the pre-change hare reference run the Hare capture with label Before.

```powershell
$c='./Tools/Lakeside/Capture.ps1'
& $c -Mode FieldBench -Label After8
& $c -Mode FieldBench -Label After30 -Tier 2 -Population 30
& $c -Mode FieldBench -Label AfterAged -Tier 2 -Population 30 -Mature
& $c -Mode Track -Label Walker -Walker
& $c -Mode Track -Label Animal
& $c -Mode FieldRun -Label Group -Offscreen
& $c -Mode Film -Label Pair -Offscreen
./Tools/Motion/Record.ps1 -Studies 10 -Population 4 -Label Play4-
foreach($tier in 0..3){
    & $c -Mode Targets -Label "Delivered$tier" -Tier $tier -LargeUI:($tier -eq 0)
    & $c -Mode Stills -Label "Delivered$tier" -Tier $tier
}
$engine='C:/Program Files/Epic Games/UE_5.7/Engine'
& "$engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$pwd/Genisis.uproject" -noP4 -platform=Win64 -clientconfig=Development -unattended -utf8output -map=/Game/Maps/Clearing -build -cook -stage -pak -archive "-archivedirectory=$pwd/Saved/Lake/M3Final" -NoCompileEditor *> Saved/Motion/Package2.log
$game="$pwd/Saved/Lake/M3Final/Windows/Genisis/Binaries/Win64/Genisis.exe"
& $c -Mode Track -Game $game -Label Pack
./Tools/Motion/Record.ps1 -Studies 1,2,3,4,5,6,7,8,11 -Label Game -Game $game
./Tools/Motion/Record.ps1 -Studies 9,10 -Population 4 -Label Camp4- -Game $game
foreach($n in 6,14){./Tools/Motion/Record.ps1 -Studies 10 -Population $n -Label "Camp$n-" -Game $game}
$py="$engine/Binaries/ThirdParty/Python3/Win64/python.exe"
& $py Tools/Motion/Preview.py
& $py Tools/Motion/Review.py --decode
```

The gallery also links local verification logs. Preserve the full suite output as Saved/Motion/ApproachCheck.log, the Blender bake log as Library2.log and the two diagnostics as Wardrobe.log and Sections.log there. The renderer checks each local link. Source controller arguments are described in [original selection commands](https://github.com/DanielssonThomas/Genisis/blob/6c000c2f0234af58dd651715eb06bd7453d57b8f/README.md#world-selection-and-visibility) and [Graphics 2](Graphics-2.md).
