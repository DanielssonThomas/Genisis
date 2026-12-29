# Interface and simulation repairs

The [architectural review](Architecture.md) describes the original build. This revision addresses all six reproduced findings. Work started at `a16b0e8` on top of `784ef7d`. The reference was Axiom Core v2 `d15781e31eddd539d9e4401082613640931a6444`.

## In the clearing

The main view has two controls, one for the camp and one for time and weather. Select a person to open the inspector. Use **Follow** to keep them in view, **Log** for the chronicle and **?** for shortcuts. Tabs, short lists, hover text and **More details** keep secondary information accessible. Body gauges use amber for high needs. Windows and tab indicators animate on a separate clock even when the simulation is paused.

Setup now previews the actual seed and roster. **Village** groups the overview, people and saves. **Decisions** separates provider controls, overrides, activity and privacy. The earlier bindings are listed in the [original launch guide](https://github.com/DanielssonThomas/Genisis/blob/6c000c2f0234af58dd651715eb06bd7453d57b8f/README.md#observer-controls).

The UE5.7.4 Win64 Development build captured nine interface states at 1280 × 720 and 1920 × 1080. The local workspace has a silent 16-second 1280 × 720 walkthrough at `Saved/Interface/Genisis-UI.mp4` and selected PNGs beside it. These are scripted in-engine captures. The camera, pause, step, selection, follow, inspector and chronicle also have input-driven checks. The scripted tour doesn't exercise every mouse target. Smaller windows and unusual aspect ratios remain unverified.

## Repairs and evidence

| Review finding | What changed | Observed result |
|---|---|---|
| Survival | The world runs exposure and needs for everyone before emergency checks and work. | Zero skipped rain updates across 27 worlds, previously 51,512. The 120-second decline fixture reached full wetness and thirst increased by 0.48. |
| Action eligibility | Shared checks cover offers, teaching, design, hauling and resource leases. The classic demo handles Study. | Both reed trips moved 16.55 m and gathered two fibre. The unequipped learner case and 22 exercised action verbs passed. |
| Perception | A known stand must be in sight and reachable before checking its live stock and acquiring a lease. | A remote lease no longer changes the actor's menu. A second reservation is rejected. |
| HUD ownership | The game mode advances the world and manages provider and checkpoint lifetimes. | Default, hidden and twice-toggled HUD runs recorded identical replay files through second 160 with 48 decisions. One synthetic strict choice replayed through second 2 with zero live calls. |
| Teaching history | A supervised lesson closes once, after its result. | 49 failed lessons, zero false fulfilments. |
| Restore integrity | Validate reciprocal leases, roles, loads, beds, jobs and agreements before changing the live world. | Inconsistent cases rejected. All 29 ten-day runs matched their controls through 30 reloads each. |

[Portable results](Remediation.txt) include the contract checks, per-world hashes and new sharing comparison. All 29 scenarios also passed an independent rerun. Wood balances include crafting, construction and cooking. Other inventories have nonnegative checks. Active work and travel have a six-minute stall check. The longest observed stationary interval was five seconds.

For the eight-person woodland comparison, changing giving from 0.1 to 0.9 moved first shelter from 336 to 320 seconds. Cold person-hours increased from 0.632 to 0.756, the covered sleep fraction went from 66.1% to 66.7%, kept agreements from 9 to 10, solo households from 2 to 0 and average mood from 0.430 to 0.424. Both runs taught five techniques. These two observations describe one seed.

## Packaged checks

- The observer stepped from 720 to 721 seconds with settler 3 selected, follow, the inspector and chronicle open. The classic run selected the helper at second 600 and recovered the delivery from second 25. The 30-person wetland run reached 1,200 seconds with 146 diversions.
- Six consecutive storage launches passed. A seventh run held the test autosave pointer open without delete sharing until the replacement was pending, then released it after 22 ms. Windows reported access denied, the move succeeded on attempt four and the storage checks passed. Earlier runs had intermittent write failures. Their exact cause was not logged. Moves now have bounded retries and failure diagnostics.
- The storage fixture checks a truncated generation, roster changes from 30 to 8 to 1, blocked publication, profile isolation, paused edits, an external trait change, full legacy prose migration and weather presets. The ten-day raw snapshot was 132,594 bytes. Packed files including the profile metadata were about 33.4 kB.
- With drawing disabled and a 250 ms worker delay, two manual saves and a load completed with 208 intervening game frames. Loading still decodes on the game thread after writes drain. Shutdown waits for queued writes.
- Version 2 replays use the revised survival and action rules. Earlier recordings require their original verifier. No live model or cloud service was used during this verification. The local throughput figures in the [previous benchmark](Results.md) remain historical.

A short rules-only profile on the packaged 30-person 5× route used native 1920 × 1080 Medium with VSync off. Over 5,901 frame intervals in 20 seconds it averaged **295 FPS**, p95 4.30 ms, p99 4.78 ms, maximum 7.71 ms, p95 game-thread simulation 0.0061 ms, achieved speed 5.00×. All five camera legs ran, including the inspector. This is a smoke measurement. The full 12-run matrix with local inference was not repeated.

## Reproduce

Use the [build and test commands](../docs/validation.md#build-the-editor) and run `./Tools/Check.ps1`. The portable suite now includes `Contracts`. Launch one process at a time with the flags below in addition to `-OfflineLock -windowed -ForceRes -unattended -NoSound`. Use the direct Development target for automation. Read each gate's log message, since an application exit code alone is insufficient.

| Additional flags | Check |
|---|---|
| `-UIReview -ResX=1280 -ResY=720` | Nine PNGs under `Genisis/Saved/Screenshots/Windows` in the package. Repeat at 1920 × 1080. |
| `-UIReview -UIFilm -benchmark -fps=30 -seconds=20 -ResX=1280 -ResY=720` | Optional capture of 480 consecutive frames from `CampUI0007.png` through `CampUI0486.png`. |
| `-StormTrace -RecordRun -benchmark -fps=60 -seconds=10` | Run once as written, once with `-ExecCmds=showhud` and once with `-ExecCmds=showhud,showhud`. Compare the three exports and use the [replay verifier](../docs/validation.md#offline-route-and-replay). |
| `-TickCheck -RecordRun` | Synthetic response, stepping and pause. |
| `-TickCheck -CheckpointDelay=250 -ExecCmds=showhud` | Overlapping storage commands in the isolated OverlapTest slot. |
| `-StorageCheck` | Recovery, roster, profile and publication checks in StorageTest. |
| `-ObserverCheck`, `-StormCheck`, `-DecisionCheck`, `-VillageCheck` | Run separately for the existing interaction, decision and village checks. |
