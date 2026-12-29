# Genisis architectural review

**Hold final acceptance.** The offline demo is usable for a playtest. Survival, decisions and the history a player relies on can disagree even when replays match byte for byte. Fix those contracts before adding memory experiments or increasing the model workload.

Reviewed `784ef7db916801f00b273f32f028224e7471b48f` on 24 December 2026 against the Genisis MVP brief and Axiom Core v2 `d15781e31eddd539d9e4401082613640931a6444`. Line numbers refer to that revision. The review adds standalone checks and documentation only.

## Findings in repair order

### P1 · Work can suspend survival

[Storm.h 280–305](../Source/Genisis/Storm.h#L280) skips the entire exposure and needs update when [live returns true](../Source/Genisis/Community.inl#L418). Study trips, workshop jobs and the [four-second wait after declining](../Source/Genisis/Choices.inl#L233) all take this path. One exposed settler declined 30 times over 120 seconds of rain. Wetness stayed zero. Thirst, hunger and fatigue had zero change.

This also affects the ordinary rules policy. Across the 27 ten-day worlds, **51,512 person-seconds in 22 worlds** met all these conditions together. A job or study trip was active at the start, the settler was uncovered before and after the step, it was raining, wetness was below saturation, and wetness, hunger and thirst all stayed exactly unchanged. The first example was seed 731, one woodland settler, second 762, wetness 0.2. The recorded cold and mood comparisons depend on this behavior.

Make the environment and physiology update mandatory once per person per second. Apply explicit recovery effects, resolve emergencies and only then advance interruptible work. Test both partners on the completion tick. Rerun the soak and sharing comparison before replacing any hashes or interpreting the balance.

### P1 · An allowed choice can be impossible to execute

The [menu](../Source/Genisis/Choices.inl#L112), [commit](../Source/Genisis/Choices.inl#L181), [offline planner](../Source/Genisis/Storm.h#L214) and [social actions](../Source/Genisis/Community.inl#L295) encode different rules. Two cases reproduced without inference.

- An adjacent controlled learner with zero fibre received `accept:1` for Cordage. [beginLesson](../Source/Genisis/Community.inl#L103) rejected it. The identical menu remained available immediately afterward. One fibre made the same exchange work. [Strict scheduling](../Source/Genisis/Council.cpp#L138) can repeatedly retry this state while simulated expiry is frozen. The learner can still decline.
- In the classic eight-person demo, `reeds:3` committed. After 60 seconds the actor had moved 0 m, had no fibre and remained in Study. The ordinary eight-person control moved 16.55 m and obtained two fibre. The [legacy return](../Source/Genisis/Community.inl#L393) bypasses the [Study handler](../Source/Genisis/Community.inl#L434). This affects externally chosen actions. The default rules demo remains playable.

Give the simulation one set of typed actions and eligibility checks. Let rules score choices and let the model select a token. Keep identity, current consent, stock and material checks at execution. Offer only executable responses to the recipient and exclude unsupported demo actions. Exercise every advertised action against the unchanged snapshot, then again with a relevant precondition removed.

### P1 · A distant reservation changes a private decision

[Observation](../Source/Genisis/Storm.h#L187) stores stand IDs within 26 m. [nearestWood](../Source/Genisis/Choices.inl#L92) reads live stock and ownership out to 42 m. [Study gathering](../Source/Genisis/Community.inl#L361) also checks live availability. With a single known stand 31 m away, a second actor reserved it. The first actor immediately lost `gather:0` from its prompt without any fresh observation or report. Exclusive reservation still worked.

Separate personal observations from authoritative leases. A remembered location can support a trip to check it. Revalidate actual availability when interacting and never grant a second lease. Test that changing only unseen state leaves the prompt unchanged. The existing private-story sentinel covers a different channel.

### P1 · UE progression depends on drawing the HUD

[AStormView](../Source/Genisis/StormView.h#L25) owns the world, provider and save worker. [DrawHUD](../Source/Genisis/StormView.cpp#L297) drives perception, provider polling, the clock and daily saves. UE 5.7.4 gates this call on `bShowHUD` and rendering availability in `Engine/Source/Runtime/Engine/Private/HUD.cpp` lines 175–177.

Three packaged runs exited normally at engine frame 600. The normal run logged simulation seconds 60 and 120 at frames 224 and 449. A single `showhud` command yielded neither checkpoint. Two toggles restored both at the same frames. Genisis's own [H shortcut](../Source/Genisis/StormView.cpp#L385) hides the interface after stepping and is unaffected.

Move the clock, world, provider and checkpoint lifecycle into a world-owned UE tick. Keep the existing portable step and five staggered sight phases. Have the HUD submit input and read results. Repeat the three controls and compare final state, including pause, single-step and a pending decision.

### P2 · Failed teaching is reported as fulfilled

[advanceJob](../Source/Genisis/Community.inl#L251) calls [closePromise](../Source/Genisis/Community.inl#L10) with success before rolling the supervised attempt. A failed trial changes the fact to −1 after the cooperation event has been counted. **All 48 failed lessons in 14 worlds** had a same-second “fulfilled” event for that ID. The first was woodland seed 731 with 30 people, agreement 102 at second 771. The [soak](../Tools/Soak.cpp#L42) counts the final fact, while the observer sees the earlier message.

Decide whether the agreement promises a demonstration or a successful result. Store teaching delivered and skill learned as distinct outcomes if both matter. Close the agreement exactly once and derive the chronicle, counters and relationship evidence from that resolution.

### P2 · Restore checks individual fields but misses task invariants

[restore](../Source/Genisis/Journal.inl#L85) accepted a synthetic snapshot with `Gather` and `source = -1`. [The next gather step](../Source/Genisis/Storm.h#L354) expects a valid reserved stand. The check stopped at acceptance. No normal soak generated this state, and no crash was attempted or observed.

Validate complete task and job combinations on the candidate before exchanging worlds. Include lease ownership in both directions, lead versus helper roles, obligations and reciprocal beds. Reject inconsistent candidates and leave the running world unchanged. Keep existing older-schema and damaged-file recovery tests.

### Additional risks from inspection

- [Manual exports](../Source/Genisis/VillageFiles.h#L98) are replaced individually before [world and pointer publication](../Source/Genisis/Storage/Slots.cpp#L36). Reusing a directory with a smaller roster can leave old settler folders. A failed write can leave partial exports. Loading uses the packed world, so these are export consistency risks. Generate exports from the committed generation with an explicit roster manifest. Test 30 → 8 → 1 and failure between writes.
- [Editable profiles](../Source/Genisis/VillageFiles.h#L147) override five restored traits by seed and ID, even across runs with different rosters. A paused edit can consequently disappear on reload. [Setup](../Source/Genisis/CampPanel.inl#L141) also lets the player choose weather, but the [preset](../Source/Genisis/VillageFiles.h#L193) carries intensity alone. Make profile precedence visible, separate world identities and verify a non-default climate round trip.
- [Manual save](../Source/Genisis/StormView.cpp#L25) and [load](../Source/Genisis/StormView.cpp#L246) can wait on a preceding save worker. Normal encoding is asynchronous. No hitch from overlapping requests was measured here. Test with delayed storage before changing the worker model.

## Evidence and scope

| Check | Result |
|---|---|
| Fresh portable suite | All existing checks passed. All 27 baseline worlds and both sharing trials matched the [stored results](Soak.txt), including hashes. Each ran 7,200 seconds with 30 reloads and an uninterrupted control. No failed seeds under the existing assertions. |
| Fresh replay verification | Two previously recorded exports matched. At second 394 there were 128 validated choices and 401 total decisions. At second 268 there was one validated choice and 257 decisions. No live inference was used. |
| Fresh packaged checks | Storage, decision fixtures and observer passed on the existing Win64 Development package. The ten-day payload went from 124,221 to 30,182 bytes. The observer reached second 721 with settler 3 selected, follow, inspector and timeline active. |
| New [contract probes](../Tools/Contracts.cpp) | Two positive controls passed. Seven checks failed, including the two matrix checks. The HUD experiment is separate. |
| Prior [performance evidence](Results.md) | Rechecked [trial rows](Runs.csv) for 12 continuous passes. At 5× the model contributed 216 of 1,233 decisions (17.5%). Requested 5× strict achieved 1.04×. The complete performance route and live model were not rerun. Host firewall isolation remains unverified. |

Keep the seeded portable core, ordered commits, [single pending inference](../Source/Genisis/Council.cpp#L198), [loopback checks](../Source/Genisis/Local.cpp#L27), versioned compressed checkpoints, optional replay and [read-only rendering input](../Source/Genisis/Grove.cpp#L505). The measurements support keeping this implementation at 30 settlers. There is no measured need for more threads, Mass or an engine fork.

The [existing soak](../Tools/Soak.cpp#L30) catches wood increases, mismatched leases and beds, long collapse and long gaps between drinks. It cannot prove conservation through all transformations or detect every stalled task. Add explicit sources and sinks for material transfers, plus progress or cancellation checks for long-running actions. After repairs, rerun the previous suite, contract checks, packaged controls and a newly recorded replay. Preserve old traces as evidence for their originating revision.

## Reproduction

Use the [launch guide](../docs/play.md) and [benchmark guide](../docs/validation.md#packaged-matrix-and-profiles). From a Visual Studio 2022 x64 Developer PowerShell in the repository root, run the following. The standalone contract executable returns 1 on this baseline. It is intentionally separate from the unchanged acceptance suite.

```powershell
$replays = 'Saved/Package/Windows/Genisis/Saved/Replays'
./Tools/Check.ps1 -Replay "$replays/5F57479C41D886FC1D167B9E8E23B14F.txt"
./Intermediate/Replay.exe "$replays/DE240AD54482952272767E90BB9CB2AF.txt"
cl.exe /nologo /W4 /EHsc /std:c++20 /O2 /fp:precise Tools/Contracts.cpp /Fo:Intermediate/Contracts.obj /Fe:Intermediate/Contracts.exe
./Intermediate/Contracts.exe
```

The replay files are private local exports excluded from Git. Without them, run `./Tools/Check.ps1` alone before building the probes. For the packaged checks use the direct target below. Each process must finish before the next starts. Inspect gate messages and `Storm t=` lines in the separate logs.

```powershell
$game = "$PWD/Saved/Package/Windows/Genisis/Binaries/Win64/Genisis.exe"
$common = '-windowed -ForceRes -NoVsync -NoSound -NoAnalytics -unattended -NoSplash -OfflineLock'
$trace = '-ResX=1280 -ResY=720 -StormTrace -benchmark -fps=60 -seconds=10'
$cases = [ordered]@{
    StorageCheck  = '-ResX=1920 -ResY=1080 -StorageCheck'
    DecisionCheck = '-ResX=1920 -ResY=1080 -DecisionCheck'
    ObserverCheck = '-ResX=1920 -ResY=1080 -ObserverCheck'
    Control = $trace
    NoHUD   = "$trace -ExecCmds=showhud"
    Double  = "$trace -ExecCmds=showhud,showhud"
}
foreach ($name in $cases.Keys) {
    $log = "$PWD/Saved/Review$name.log"
    $arguments = "$common $($cases[$name]) -abslog=`"$log`""
    $process = Start-Process $game -WindowStyle Hidden -ArgumentList $arguments -PassThru -Wait
    if ($process.ExitCode) { throw "$name exited with $($process.ExitCode)" }
    Select-String -Path $log -Pattern 'Storage gate|Decision fixtures|Observer gate|Storm t=|Tick.Benchmarking'
}
```
