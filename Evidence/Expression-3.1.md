# Genisis · Milestone 3.1 visual review

27 December 2026 · Windows Development · independent artistic review pending

[Compare the performances](../Saved/Lake/Expression.html) · [Watch the 2:48 film](../Saved/Lake/Genisis-M31.mp4) · [Run the game](../Saved/Lake/M31Final/Windows/Genisis.exe) · [Coverage](Motion-coverage.csv) · [Craft 3D handover](Expression-lessons.md) · [Edit actions](../Art/Motion/README.md#milestone-31)

The linked recordings, logs, viewer and build are local to Genisis-M31 under Saved. Keep the executable inside Windows with its Engine and Genisis folders. Launch with `-OfflineLock` for offline-only play. Enter starts the ordinary simulation. Watch the opening discussion and select a settler to follow with F. No new gameplay controls.

## Where to look

* **Personality and emotion.** Compare the same water offer on two consecutive turns in the viewer. At 12–15 seconds the speaker leans back, tilts her head and raises one hand ahead of the other. The listener remains quieter. Study 2 isolates twelve cues. These studies force inputs and hide dialogue. The first line of 2 and 11 starts in warm-up.
* **Group.** FieldRun captures eight generated settlers and two turns with no provider calls. The teal sleeve on the left rises first. Heads and bodies transfer attention around the fire. Study 10 follows an ordinary developed camp. The eight-resident builder is partly behind the roof and leaves to drink at tick 1203. The four-resident version catches a wildlife encounter. Camera and playback controls are scripted, decisions are generated.
* **Work.** At 2 seconds in study 18 the log changes from stock to inventory. Compare frames 54–96 through the lift, 218–233 across a strike and the interruption at 12 seconds. Study 7 moves the actor between stations. Its teleports are part of the fixture. The extra [study 19](../Saved/Lake/After19.mp4) forces paired carrying, conversation, changed load, tool use, disagreement, threat, depletion and rest. Its first shot shows the carriers from behind. Their bodies partly obscure the grips.
* **Playback.** Space toggles the two players. The arrow keys step at 30 fps. The viewer has slow playback, looping and a shared timeline. The [film](../Saved/Lake/Expression-chapters.txt) is silent H.264, 1920 × 1080 at 30 fps, 5,040 frames. Input captures are 1280 × 720. Comparisons use the same rendered frames as the gallery. No synthesized motion or music.

## Scope and implementation

The baseline is local main `1a239b74135a5c5e3230f2f5f724262c824555c1`. Its freeze supersedes wildlife implementation `571b047` and review `19aae40`. Wildlife stays pinned to `a1624f7`. The branch is `review/expression-3-1` in Genisis-M31. The original dirty architectural-review checkout and existing indexes were left alone. No merge or remote operations.

| Checkpoint | Recoverable state |
| --- | --- |
| 9b74616 | Baseline renderer with matched capture options, mixed stress case and failing intent test |
| b5e8ce1 | Editable dialogue masks and first timed prototype |
| 3eb1a89 | Listener attention and gesture choice after profile review |
| eba3247 | Lift and post prototype, load expiry and dropped timber regression |
| 3600576 | Delivered game source, tool strokes, grip alignment, new packages and interruption audit |

[Intent](../Source/Genisis/Motion/Intent.h) classifies existing dialogue and work. Choices, assignments, proposals, tone, bonds and physical state drive the result. Unstructured say and reply lines retain a small legacy speech fallback. [Phrasing](../Source/Genisis/Motion/Phrasing.h) derives timing and strength from stable identity, social tendency, giving, forgiveness, anger and condition. [Conversation](../Source/Genisis/Motion/Conversation.inl) resolves the feeling once per turn, then stages the head, chest and hand mask separately. Listeners can stay still. The existing per-actor cache holds one current phrase, no transcript copy. No new provider requests, save fields or simulation decisions.

[Settler](../Source/Genisis/Motion/Settler.inl) reuses the existing pose owner. Collapse, immediate danger and travel prevent stale inventory actions. A busy listener keeps the work pose. The speaker can pause a stroke. Heavy loads keep the arm mask. Stock feedback follows authoritative changes, and an arm layer carries the object over the accepted gait. A smooth return replaces conversation hip sway. [Grove](../Source/Genisis/Grove.cpp) uses the current post layout, bounded stance adjustment, right-hand bearing and final palm positions. A single shared pole can span nearby aligned partners. Remote or widely separated partners retain the owner's grip. These are local presentation estimates. M4 owns future construction anchors. See [integration notes](../../Genisis-Coordination/M31-Contracts.md).

New clips live in Content/Art/Expression on Mara_Skeleton. Two isolated action-only Blender batches preserve the M1 source and the M3 library. The old clips remain installed. Current work, speaker and proximity use the existing evaluation budget. No world tracing, solver, new facial rig or second animation controller was added.

## Evidence

* **Preflight.** Local Codex configuration specified gpt-6.3-astra and high effort. Native Axiom doctor on host 0.180.0 reported enabled 1.0.1-win.1, matching cache and prompt, Core v2 digest `fd37c9561f559f04d59717f7b5b0fe32bf19acffaf5f0397d283ab49032acfeb`, no missing or changed entries. Reviewed AX-01 through AX-09. All six skills were discoverable. Used context, design, verify, diagnose and knowledge. No delegation. Trusted SessionStart startup and PreToolUse Bash / collaborationspawn_agent handlers were present. Doctor reported enforcement `not_run`. Automatic hook execution for this session remains unproven.
* **Craft 3D.** Used the installed index, Genisis profile, recovery cases, checks, motion, Blender, Unreal, delivery and handover guidance. Inspected the original shoulders comparison, settler and prop sheets, historical Unreal captures and fresh paired recordings. The old captures were diagnostic references only. The installed skill and plugin were not changed.
* **Integrity.** [Complete check](../Saved/Expression/CandidateCheck.log) passed the 35 M1 and 70 wildlife pins and four deliberate wildlife damage tests. The original 28 Mara and three hare sequences still passed. Seven new actions passed 313 additional samples for rig identity, original keys, geometry, paint, UVs, weights, transform validity and head residual. Highest new rigid-head residual was under 0.0001 cm. [Dialogue](../Saved/Expression/Dialogue.log) and [handling](../Saved/Expression/Tools.log) passed required seam crossings and forearm clearance. The highest local watched edge ratio was 2.905× at the Fell shoulder seam on frame 19. This measures a short edge, not whole-limb thickness. Alternate [dialogue](../Saved/Expression/DialogueWardrobe.log) and [handling](../Saved/Expression/ToolsWardrobe.log) checks passed Finn, Birch, Linn and both winter outfits. Reviewed workbench front, profile and rear poses and reloaded [three](../Saved/Motion/Dialogue.log) and [four](../Saved/Motion/Handling.log) animation imports in fresh Unreal processes. The handling batch also exercised replacement of the two prototype clips.
* **Runtime.** [GenisisEditor](../Saved/Expression/Candidate.log) and [Win64 Development](../Saved/Expression/Package.log) passed on UE 5.7.4. Cook reported zero errors and warnings. [Source](../Saved/Expression/Source.out) and [package](../Saved/Expression/Package.out) passed Storage, Tick, Observer, Inspection and Desktop. The [clock trace](../Saved/Lake/After9/log.txt) shows paused 1200 at frame 90, one step to 1201 by frame 120, requests at 1×, 5× and 25× and return to 1×. [Earlier saves](../Saved/Expression/Final-save.log) from the unchanged control simulation at tick 1200 reserialized exactly for 8 and 30 people and matched again after 200 steps.
* **Review.** Snapshot checks around rendering passed. [All 214 common samples](../Saved/Expression/Comparison.txt) matched across ten control and candidate traces. The post probe went from 4.56–4.69 cm inside the nominal cylindrical face on the first Drive prototype to 0.89–0.91 cm inside on the final sampled frames. Cylinder distance is a proxy. Inspected the rendered hand, edge and receiving face as well. [Chrome](../Saved/Expression/Browser.log) loaded all 12 sections. Checked real-time and half-speed playback, one-frame stepping, looping, narrow layout and paired frame sequences. Reviewed full cycles through sampled phases including transitions, [hand-off](../Saved/Expression/liftWeb.jpg), [question](../Saved/Expression/lineWeb.jpg) and [post contact](../Saved/Expression/post.jpg). Verified all source clips and the [finished film](../Saved/Expression/Delivery.txt) decode.

## Measurements

[Control](../Saved/Expression/Pre.log) and [candidate](../Saved/Expression/Post.log) used fresh source builds at `9b74616` and `3600576` on the same RTX 4070 SUPER, UE 5.7.4, D3D12, 1920 × 1080 offscreen, uncapped and offline. Each row is one matched pair with 10 seconds of warm-up and 20 seconds of measurement, separate from recording. Times are nearest-rank wall frame times in ms. Lower is faster.

| Scene | Median before → after | p95 before → after | p95 change |
| --- | ---: | ---: | ---: |
| 8, normal village, Ultra | 7.088 → 6.872 | 8.118 → 7.967 | −1.86% |
| 30, opening, High | 6.604 → 6.824 | 7.664 → 7.963 | +3.90% |
| 30, developed from tick 1200, High | 8.194 → 8.239 | 9.558 → 10.027 | +4.91% |
| 2, shoreline close view, Ultra | 6.650 → 6.685 | 8.012 → 7.902 | −1.37% |
| 30, maximum overview, Ultra | 13.922 → 13.929 | 15.138 → 15.310 | +1.14% |
| 30, conversation and work, High | 6.641 → 6.671 | 7.711 → 7.663 | −0.62% |

The opening 30, overview and mixed scenes hold simulation time while presentation runs. Mixed is a controlled load with 15 participants sharing a rotating speaking turn and 15 simultaneous fibre workers. Other scenes advance. See [comparison recipe](../Tools/Motion/Compare.ps1).

The developed p95 approached the 5% investigation threshold. Splitting each trace into ten-second halves gave 9.518 and 9.638 ms before, 9.940 and 10.052 ms after. Game thread p95 rose from 3.209 to 3.575 ms, render from 9.137 to 9.408 and GPU from 8.752 to 9.006. These overlap. Game thread median fell from 2.465 to 2.216 ms.

The largest median increase was 3.33% at the 30-person opening. GPU median rose from 6.185 to 6.484 ms and game thread from 1.542 to 1.695. The opening p99 increased from 8.051 to 9.003 ms, with a larger tail in the second half of the candidate run (8.460 then 9.892 ms). The mixed median rose 0.45%. These measurements show a slowdown in some views. A single pair cannot establish a cause or separate run-to-run variance from animation cost.

## Exceptions and limits

* **Selection.** [Low source](../Saved/Lake/Source0Targets/log.txt) initially missed Loose during concurrent capture. [Packaged Ultra](../Saved/Lake/Package3Targets/log.txt) initially missed Rack, Distant and UI consumption. All four misses reported zero calls. The exact cause is unconfirmed. Separate reruns of the unchanged [Low source](../Saved/Lake/IsolatedLowTargets/log.txt) and [Ultra package](../Saved/Lake/IsolatedPackageTargets/log.txt) each passed 22/22. The other three source presets and packaged Low passed 22/22 on first run. Source stills at all four tiers and packaged High passed three selections and disk reload each. Walker and animal follow passed six checks each. Selection and outline rules were unchanged.

* **Corrected.** [Quoted speech](../Saved/Expression/Red.log) displaced structured intent and [dropped inventory](../Saved/Expression/WorkRed.log) incorrectly triggered axe swings. Both failed before repair and passed afterward. The full runner stops at the failing motion test, so the negative wildlife tests were also exercised separately. The prototype's far-arm offer could be difficult to see. Adjusted the outgoing gesture and the post approach once after comparison.
* **Artistic limits.** Head orientation substitutes for gaze. No articulated brows, fingers or independent eyes. Some responses remain subtle from above. Work contacts are approximate on slopes, under occlusion, with a different body size or outside the reach envelope. Stock and held timber differ in size. Mining and construction reuse the existing stone axe. A quick move or high speed can skip short inventory feedback. Legacy fallback bodies and per-recipe action clips were outside this pass.
* **Unrun or unavailable.** No independent artistic sign-off, external replay input, live inference, exhaustive private saves, all outfit and terrain combinations, long thermal soak or second machine. No simultaneous independent conversation floors exist in this simulation. The mixed fixture uses the supported single floor. No claim of exhaustive GPU skin or physical contact validation.

## Selection follow-up

[Fresh editor build](../Saved/M4/M31-candidate-build.txt) · [full check after repair](../Saved/M4/green-check.log) · [Low](../Saved/Lake/Green0Targets/log.txt) · [Medium](../Saved/Lake/Green1Targets/log.txt) · [High](../Saved/Lake/Green2Targets/log.txt) · [Ultra](../Saved/Lake/Green3Targets/log.txt)

The four disturbed source tours passed 88/88 at 1920 × 1080 with 64 confirmed pointer replacements, including Low at 135% UI. The full check passed both times, including 35 original pins, 70 wildlife pins and four deliberate wildlife damage tests. Only scripted captures use the extra viewport events. Simulation, saves, performance scenes and artwork follow the original paths. Remaining coverage gaps include physical device focus changes, multi-monitor DPI transitions and the lead's combined package.

The integration follow-up starts at `39beb13`. The original film and package document the earlier runtime. This follow-up exercises the source controller tours. A second viewport move can replace the one-shot screen coordinate between projection and the controller's later input sample. In UE 5.7 FSceneViewport::SetMouse moves the desktop cursor and updates the viewport cursor cache. OnMouseMove updates that same cache and OnMouseLeave can clear it. Both Sheet and PointAtWorld read controller coordinates.

* **Before repair.** Added a live input regression in Selection/Review.inl before editing playback. Ran the full `./Tools/Check.ps1` under the lock. Portable picking passed, as did the approved inventory and damage checks. The portable binary has no Unreal viewport, Slate messages, controller or HUD. The compensating live regression used a fresh GenisisEditor build. Low at 135% UI [missed Fire](../Saved/Lake/ControlTargets/log.txt) once in 22 checks. The same executable with `-LakeDisturbPointer` moved the cursor to (4,4) after aim and before click. [All 22 failed](../Saved/M4/red.log). At frame 55 hover was already on supply 2. The controller then read (4,4) and Loose failed with empty hover. This reproduces the failure mode. Historical traces lack coordinates, so attribution of each earlier miss to a particular desktop event remains open.
* **Repair.** Targets, Track and the three Lakeside inspection shots retain one projected pixel until the next scripted move. The HUD supplies a viewport-local move through Slate before reading the pointer. The test disturbs that same cache via a second viewport event. This avoids moving the desktop cursor. Track still projects once at each aim, orbits, advances time and measures actual subject movement and camera centring. Projection errors fail the capture. The original controller actions, hit ordering, blocking, target IDs, parts, timing, zero-call checks and pass counts all apply.
* **Repeat.** From this checkout use the typed DeleteOnClose guard in `../Genisis-M4/Tools/Construction/Exclusive.ps1` with a distinct M31 label per command. Use `{ & ./Tools/Check.ps1 }` before and after, `{ Build-Editor }` for GenisisEditor Win64 Development, and the [selection tour commands](../docs/validation.md#visual-and-asset-review) inside the guard. Use distinct labels per capture. The baseline regression requires the pre-repair executable with the interference edit. Keep the final assertions and check the recorded interference count. The capture script supplies offline mode and a disposable scene.

* **Controls.** [Low](../Saved/Lake/CleanLowTargets/log.txt) and [Ultra](../Saved/Lake/CleanUltraTargets/log.txt) passed 22/22 each with interference disabled. [High stills](../Saved/Lake/GreenReloadStills/log.txt) passed all three clicks and disk reload in a fresh offline scenario. [Animal tracking](../Saved/Lake/GreenAnimalTrack/log.txt) passed 6/6 at fixed 30 Hz. The [first walker](../Saved/Lake/GreenWalkerTrack/log.txt) passed 6/6 but the new script expected one disturbance. Both films inject on frames 10 and 236. Corrected the script to require both for either film. See the [walker rerun](../Saved/Lake/ConfirmWalkerTrack/log.txt).

The walker repeat passed 6/6 with both moves confirmed. The two 1280 × 720 camera runs each logged zero provider calls. The original Low and Ultra failures were intermittent. For a repeatable comparison use the disturbed runs with the same seed 731, tier and viewport.

## Reproduce and recover

Use the shared atomic heavy-work lock for Unreal, Blender batches and measurements. Keep each build in its own worktree. Run one pointer suite or benchmark at a time. Review recordings are disposable offline worlds. Back up any wanted Saved outputs before reusing a label.

1. Use `git worktree add --detach ../Genisis-M31-Control 9b74616` for the extra matched studies and benchmarks. Its renderer is unchanged from the approved baseline and its new failing regression is intentional. The original baseline recordings for existing studies used `1a239b7`. For recovery of the original project use `git worktree add --detach ../Genisis-M32-Recovered 1a239b7` with an absent destination. For this runtime substitute `3600576`. The branch tip also carries the review recipe. No reset or restore of the original checkout is required.
2. Use tracked Content without regeneration. For edits follow the [batch guide](../Art/Motion/README.md#milestone-31). Run the following in the candidate checkout. Run the same editor command in the control checkout, then use `-Label Pre` for its benchmark.

```powershell
./Tools/Check.ps1
$engine='C:/Program Files/Epic Games/UE_5.7/Engine'
& "$engine/Build/BatchFiles/Build.bat" GenisisEditor Win64 Development "-Project=$pwd/Genisis.uproject" -WaitMutex -NoHotReloadFromIDE
./Tools/Motion/Compare.ps1 -Label Post
& "$engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$pwd/Genisis.uproject" -noP4 -platform=Win64 -clientconfig=Development -unattended -utf8output -map=/Game/Maps/Clearing -build -cook -stage -pak -archive "-archivedirectory=$pwd/Saved/Lake/M31Final" -NoCompileEditor
$game="$pwd/Saved/Lake/M31Final/Windows/Genisis/Binaries/Win64/Genisis.exe"
$c='./Tools/Lakeside/Capture.ps1'
foreach($t in 0..3){
    & $c -Mode Targets -Label "Source$t" -Tier $t -LargeUI:($t -eq 0)
    & $c -Mode Stills -Label "Source$t" -Tier $t
}
& $c -Mode Track -Label Walker -Walker
& $c -Mode Track -Label Animal
foreach($t in 0,3){& $c -Mode Targets -Label "Package$t" -Tier $t -LargeUI:($t -eq 0) -Game $game}
& $c -Mode Stills -Label Package -Tier 2 -Game $game
```

For source and archive use one flag at a time from `-StorageCheck`, `-TickCheck`, `-ObserverCheck`, `-InspectionCheck` and `-DesktopCheck`. Append `-windowed -ResX=1920 -ResY=1080 -ForceRes -OfflineLock -NoSound -NoSplash -NoLiveCoding -unattended -MotionAudit`. Source uses UnrealEditor.exe with the absolute .uproject path and -game. Verify the named PASS line.

3. Use FFmpeg on PATH. On the control use `Before` labels, omit study 19 and omit `-Game $game`. Place its Before MP4s in the candidate's Saved/Lake. Record the eight-person study 10 separately as BeforeCamp.mp4. For the candidate run the following.

```powershell
./Tools/Motion/Record.ps1 -Studies 17,11,2,18,6,7,8,19 -Game $game -Label After
./Tools/Motion/Record.ps1 -Studies 9,10 -Population 4 -Game $game -Label After
./Tools/Motion/Record.ps1 -Studies 10 -Population 8 -Game $game -Label Camp
Copy-Item Saved/Lake/Camp10.mp4 Saved/Lake/AfterCamp.mp4
& $c -Mode FieldRun -Offscreen -Label After -Game $game
& "$engine/Binaries/ThirdParty/Python3/Win64/python.exe" Tools/Motion/Expression.py
```
