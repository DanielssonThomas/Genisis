# Verify a source revision

Use PowerShell 7 from the repository root in a disposable, full-history Windows checkout. Close Live Coding and other editor sessions. Reserve one heavy job at a time. Run each build, suite, game process and capture separately. Stop on a nonzero exit, script error or missing completion signal. Keep revision, dirty status, engine version, commands, profiles, logs and outputs together.

## Build the editor

Install UE 5.9.0, Visual Studio 2022 with Game development with C++ and the Windows SDK. For a custom engine use the lookup in [Engine.ps1](../Tools/Engine.ps1) and set `$engine` to its Engine directory. Use a checkout with project content and historical Git objects for [Legacy.ps1](../Tools/Integration/Legacy.ps1).

```powershell
$ErrorActionPreference = 'Stop'
git rev-parse HEAD
git status --short
$engine = (& ./Tools/Engine.ps1)
$project = "$pwd/Genisis.uproject"
$editor = "$engine/Binaries/Win64/UnrealEditor.exe"
$python = "$engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe"
& "$engine/Build/BatchFiles/Build.bat" GenisisEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE) { throw 'Editor build failed' }
```

For IDE files, run `& "$engine/Build/BatchFiles/Build.bat" -ProjectFiles "-Project=$project" -Game -Engine` before the build. For an interactive editor launch use `& $editor $project -NoLiveCoding`. In Clearing press Alt+P and check the project log for `UEDPIE_0_Clearing` entering play. Close the editor before other checks.

Run the complete [protected suite](../Tools/Check.ps1) on its own. It discovers MSVC x64, compiles the portable tests with C++20 and precise floating point, builds the replay verifier and generates historical saves. Missing historical commits block migration coverage. Record skipped Blender checks separately and run applicable art checks before visual sign-off.

```powershell
./Tools/Check.ps1
```

For a nonstandard install supply `-Python $python -Editor "$engine/Binaries/Win64/UnrealEditor-Cmd.exe"`. The suite builds the verifier even when no tape is supplied.

## Offline route and replay

Run the following blocks in order in the same shell after the build and suite. Use the rebuilt editor directly. [Engine.ps1](../Tools/Engine.ps1) probes loopback even with `-CheckOnly` and launches asynchronously. `-OfflineLock` suppresses in-game discovery. `-RenderOffscreen` still requires a rendering device. Each process gets a fresh user directory. Use a disposable checkout too, since some outputs resolve relative to the project.

```powershell
$run = (New-Item -ItemType Directory -Path "$pwd/Saved/Validation/Guide-$([guid]::NewGuid().ToString('N'))").FullName
function Invoke-OfflineGame([string]$name, [string]$flags) {
    $userDir = (New-Item -ItemType Directory -Path "$run/$name-profile").FullName
    $argsLine = @(
        ('"{0}"' -f $project), '-game -NoLiveCoding -RenderOffscreen -OfflineLock'
        '-windowed -ResX=1920 -ResY=1080 -ForceRes -NoVSync -NoSound -NoAnalytics -unattended -NoSplash'
        ('-UserDir="{0}"' -f $userDir), ('-abslog="{0}/{1}.log"' -f $run,$name), $flags
    )
    $process = Start-Process $editor -ArgumentList $argsLine -PassThru -WindowStyle Hidden
    if (!$process.WaitForExit(420000)) { throw "$name timed out, close PID $($process.Id) before continuing" }
    if ($process.ExitCode -ne 0) { throw "$name failed with exit $($process.ExitCode)" }
    $log = Get-Content -Raw -LiteralPath "$run/$name.log"
    . ./Tools/Integration/UnrealLog.ps1
    if (Find-UnrealLogError $log 'gate: FAIL|Failed to compile Material') { throw "Inspect $run/$name.log" }
}
Invoke-OfflineGame route ('-Route=5 -RecordRun -Samples="{0}/route.csv"' -f $run)
```

Use the [full route](../Source/Genisis/Route.inl) at 1920×1080. It warms up for 60 wall seconds from the first draw, then requests 5× speed for five 36-second camera legs. With `-QuickRoute`, a cold launch can spend the five-second warm-up and entire legs waiting for the next draw. Keep the CSV, log and tape from any failed attempt. Start a fresh run directory for each retry.

Require the first sample within the first second, the last at or beyond 180 seconds, all five legs, advancing simulation time and zero provider activity. Verify only the tape named in this launch's log.

```powershell
$rows = Import-Csv "$run/route.csv"
if ([double]$rows[0].seconds -ge 1 -or [double]$rows[-1].seconds -lt 180 -or
    ($rows.leg | Sort-Object -Unique) -join ',' -ne '0,1,2,3,4' -or
    [int]$rows[-1].time -le [int]$rows[0].time -or
    ($rows | Where-Object { $_.calls -ne '0' -or $_.validated -ne '0' })) { throw 'Check offline route' }
$entries = @(Select-String -Path "$run/route.log" -Pattern 'LogTemp: Display: Replay (.+\.txt)\s*$')
if ($entries.Count -ne 1) { throw 'Expected one replay path' }
$tape = (Get-Item -LiteralPath $entries[0].Matches[0].Groups[1].Value).FullName
& ./Intermediate/Replay.exe $tape
if ($LASTEXITCODE) { throw 'Replay failed' }
```

Require `MATCH` with `validated=0`, positive decisions and `t` equal to `time` in the last sample. For `DIVERGED` check matching source, tape completeness and unsupported edits. The [verifier](../Tools/Replay.cpp) makes no model calls. Use `./Tools/Check.ps1 -Replay $tape` to include the same private file in the complete suite. See [format limits](saves.md#replay).

### Camera-only offline diagnostic (#183)

Only the designated verifier may launch this diagnostic under the shared machine reservation and separate camera-run authorization. Use a fresh Development editor build in a disposable checkout, with a new private run directory, an idle rendering host and an external 420 s timeout. Use the `Invoke-OfflineGame` helper above with its full original flag list. It supplies the isolated profile, absolute log, `-game -RenderOffscreen -OfflineLock -NoSound -unattended -NoSplash` and 1920×1080 display controls. Keep the process hidden. UE initializes audio before game startup, so check the launch arguments **before** starting the process. Preserve the existing `-SoundBudget` rejection procedure separately.

```powershell
Invoke-OfflineGame sound-camera '-SoundRouteCheck'
Select-String -LiteralPath "$run/sound-camera.log" -Pattern 'SoundRouteCheck (start|boundary|storm|STOP)'
```

Use an unmodified project with stock definitions. Reject extra switches, mixed fixtures, reused paths, unexpected devices, provider activity, profile or camp access, timeouts and missing or duplicate terminal records. Preserve the log on failures. Only `SoundRouteCheck STOP camera complete` identifies normal termination. Require zero arrivals, calls, completions, validations, blocked requests and failures throughout. Verify the untouched five-leg route separately.

Seed 731 starts 30 adults at world second 165 after pre-roll. A private simulation copy selects a moving adult. Warm for 60 wall seconds at 1× and measure close, follow, town and overview for 45 seconds each at Medium, 100%. The first measured draw opens the clock. Each draw closes the preceding pose's full interval, including overshoot. The first draw reaching 36 measured seconds triggers a storm after the outgoing observation. Compare the actual boundary CRCs, steps, backlog and phase. Review projected roofs, focus, displayed movement and the native eye transform.

Town pans from (−13, 0) through the origin at zoom 7. It eases toward the first shelter completed in a separate reference run with the storm at world second 260, holds there at measured seconds 130–132 and finishes at (13, 0). Both arms must use this same path regardless of live construction timing. A reference site alone earns no coverage. Require a completed live shelter within the viewport after Town entry. Review `SoundRouteCheck site` for owner, ground point, projection success and pixel coordinates once per world second and at first coverage. Ignore pixels when projection fails. The controller's current projection can lag the requested pose and cannot demonstrate occlusion or presented frames. Missing coverage invalidates a run.

Both isolated sound diagnostics pace HUD draws on the game thread at 30 Hz. The setup draw includes scene creation. The next draw anchors absolute deadlines so late frames can catch up. Verify NonRealtime timing on the installed patch before relying on a 1/30 s delta. Confirm the first callback timing on each run. Require the first-to-last pre-render wall interval and corresponding mixer clock difference to agree within one block (1024/48000 s) at completion. Scheduling jitter, sustained slow frames or extra updates can invalidate a capture. Use actual timestamps and exclude both paced arms from uncapped headroom measurements.

The per-draw UE log adds overhead. Its timestamps, simulation work and eye observations support camera review only. Audio CPU, listener synchronization, mixer activity, submitted frames, comparative budgets and replay equivalence remain unmeasured. Keep these records outside the sound trace validator and the population CSV.

### Internal renderer observation for #183

Only the designated verifier with an authorized isolated run may use this arm. Before starting the editor, verify the audited stock UE 5.9.0 CL 61469031 factory, clean configuration, no writer or recording requests, no audio endpoint access, no speech process and no provider activity. Monitor those conditions through process exit. UE selects the device before BeginPlay. Reject the launch if isolation cannot be established. Keep the hidden offscreen camera command and timeout above in a separate launcher. Replace only `-NoSound` with `-DeterministicAudio` and `-SoundRouteCheck` with `-SoundRendererCheck`. Give the latter arm its own fresh absolute directory under `Saved/SoundBudget/section_183_<32 hex GUID digits>`. Use its empty `sound-renderer-profile` child for `-UserDir` and its new `sound-renderer.log` for `-abslog`. No additional arguments. Check the original command before launch and the parsed command and device history afterward.

Require exactly one first device (ID 1), stock NonRealtime, 48 kHz stereo, 1024 frames per block. Review every `RendererCheck` record. After warm-up, each of the four views admits one mono 6000-sample pseudorandom diagnostic burst with peak at most 1/64. Require four distinct component lifetimes, matching source IDs through release, nonzero source and main energy in the same blocks within each corresponding view, silent idle controls, contiguous block numbers, matching audio clocks, and a final `drain invalid=0` with all four releases followed by camera completion. Reject missing blocks, unmatched boundaries, unexplained energy, stalls, clock drift against wall time and incomplete measurement coverage. Preserve failing traces. Check the two negative launch arms and camera-only arm separately.

The isolated burst uses component preview gain so background primary volume does not silence the signal. Device mute still applies. Log the mute flag and primary gain at admission. The component requests a delayed stop at 125 ms because an empty procedural queue continues returning silence. Retain every callback, including any silent tail that causes rejection.

Each internal row measures a main-submix callback and an optional pre-distance mono source callback. Energy is the sum of squared floats. Timestamps use monotonic nanoseconds and the mixer clock uses seconds. The observer retains numeric summaries only and writes them to the log after detaching. Simultaneous energy cannot establish exclusive attribution. These rows lack child-bus residuals and cannot serve as full renderer-analysis records. Writer state, physical streams, submitted frames, speech costs and CPU attribution remain unknown. The protected budget rejection still applies.

## Current and older saves

Use the same helper for each launch. [StorageCheck](../Source/Genisis/VillageFiles.h) intentionally damages a generation in StorageTest. The full suite must first generate the independent [historical fixtures](../Tools/Integration/Verify.ps1) for schemas 4, 5, 31 and 32. Point the game at that output explicitly.

```powershell
Invoke-OfflineGame storage ('-StorageCheck -LegacyProof="{0}/Intermediate/Legacy"' -f $pwd)
```

Require `Storage gate: PASS provider calls=0` and 18 `Migration PASS m*.txt` entries in `$run/storage.log`. The gate checks ten daily snapshots, unchanged saves, damaged-generation recovery and manual restore. Without the fixture argument a storage pass alone cannot establish historical coverage.

```powershell
Invoke-OfflineGame library '-WorldLibraryCheck'
```

For charter continuity, add `-CharterCheck` to the isolated `-WorldLibraryCheck` command. Require `Charter and survey checkpoint: PASS provider calls=0`. The probe advances a local camp through sixty seconds, asks for a council and independent grants, then restores a suspended work grant and live stock permission from its own disk slot. It repeats the disk round trip during a survey and compares offline execution and consumption against uninterrupted play. The same checkpoint exercises urgent care refusal, a report of poor returns, voluntary restraint and a hungry settler who catches a hare despite the vote, then checks the result of a recall for a nearby and a distant resident. [WildlifeTest](../Tools/WildlifeTest.cpp) follows two misses through a local report and checks who heard it. [CivicProjectTest](../Tools/CivicProjectTest.cpp) compares informal restraint, compliance after reload and dissent by tracking the keeper and fibre spent. It also checks majority and unanimous splits, worker refusal, targeted challenges, lost office, held inventory, donor permission, accumulated spending, expiry and reload. [CharterTest](../Tools/CharterTest.cpp) exercises optional formation, two kinds of majority, office challenges, succession, cross-version restore and replay.

Expect `Library gate: PASS` in `$run/library.log` for separate worlds and restore. See [checkpoint recovery](saves.md) before touching a real camp. If the graphics backend cannot initialize offscreen, report that mode as blocked. A visible run has different conditions.


## Package the game

Use [Package.ps1](../Tools/Package.ps1) after the editor build in a clean checkout. For a fresh archive under Saved choose `./Tools/Package.ps1 -Archive Review1`. For standard paths run the following.

```powershell
./Tools/Package.ps1
$game = "$pwd/Saved/Package/Windows/Genisis/Binaries/Win64/Genisis.exe"
$gameSaved = "$pwd/Saved/Package/Windows/Genisis/Saved"
```

Keep the Windows tree intact. The wrapper drives `RunUAT.bat BuildCookRun` for Clearing with build, cook, stage, pak and archive. Use the [integration reproduction steps](../Evidence/Integration.md#reproduce) and [original raw invocation](https://github.com/DanielssonThomas/Genisis/blob/6fe00ee527f9003c154ae16fd8d57493cb7751cb/README.md#milestone-4-procedure) for archive review. Run `./Tools/Integration/Gates.ps1 -Game $game -Checks Storage -Label PackageStorage` against a fresh package after the suite.

## Offline regressions

Use a fresh disposable checkout per series. [Integration gates](../Tools/Integration/Gates.ps1) request a hidden window with rendering. They omit `-RenderOffscreen` and require a graphical session. For an offscreen route, storage or library check use [the offline helper](#offline-route-and-replay). Run `./Tools/Integration/Gates.ps1 -Checks Decision,Tick,Observer,Village,Inspection,Interior,Desktop -Label Source1` with the rebuilt editor. Supply `-Game $game` for the packaged target. Inspect each log under `Saved/Validation/Source1` for its gate marker, failed assertions, missing content and provider counts. Repeated labels can replace prior logs.

To check camp setup in a disposable checkout, run the rebuilt editor offscreen.

```powershell
& $editor $project -game -NoLiveCoding -RenderOffscreen -NoSound -NoSplash -unattended -OfflineLock -CampPartitionCheck -NoAnalytics -ResX=1920 -ResY=1080 -ForceRes
```

The check uses the roster and **K** controls to start one, two and three camps at both 8 and 30 settlers. It reloads a separate disk checkpoint during each opening meeting. Look for twelve `disk=PASS` entries and `CampPartition gate: PASS` in the log. Each run uses a fresh directory under `Saved/Validation/CampPartition`.

### Shared authority

Append `-AssociationCheck` to the base `-CampPartitionCheck` command above in an isolated run directory. Six residents meet at Aster. Aster and Birch federate while Cedar declines. The gate restores the agreement from a fresh manual disk slot, asks both local councils for trail crews and compares six offline steps. Require `Association disk=PASS towns=3 joined=2 declined=1 surveys=2 calls=0` and `CampPartition gate: PASS`. Inspect `Roster6-Camps3-SharedHall.png` for the delegate's **Memory**, both settlement names, who can call a survey, citizenship and the recognized hall cell. [AssociationTest](../Tools/AssociationTest.cpp) also covers a common chair, one-time cooperation, lost consent, a suspended grant, missing evidence, damaged saves and replay.

### Silver treaties

Add `-TreatyCheck` to the base `-CampPartitionCheck` command above in a clean run directory. The four-resident opening stages two camps, an occupied home and confirmed delegates. Offline decisions negotiate passage and a separate mine shift. The game saves one tick before payment, restores from disk, compares both continuations and selects the **Memory** page for the miner. Require `Treaty shift disk=PASS holder=1 miner=1 left=10 calls=0` and `CampPartition gate: PASS`. Inspect the `SilverShift.png` capture for the receipt. [TreatyTest](../Tools/TreatyTest.cpp) also covers authority, refusal, travel, observed unlicensed work, voluntary compensation, corruption, remote continental construction and replay.

### First contact

Append `-FirstContactCheck` to the camp setup command above. Seed 731 starts two camps with eight adults under offline rules. Require `First contact observer=` with `disk=PASS` and `CampPartition gate: PASS`. The first meeting must create a private account that appears in the participant’s options. The check saves to a fresh profile, reloads from disk and compares the next 90 steps to uninterrupted play. Inspect the selected resident’s **Memory** in `Roster8-Camps2-VisitorMemory.png`. [FirstContactTest](../Tools/FirstContactTest.cpp) also exercises false claims, reports, correction, conduct and invalid checkpoints.

For the two-camp timber journey append `-JourneyCheck` to the base command. Seed 3 starts eight settlers with offline rules. The check watches for a voluntary departure beyond sight of the work site and a local delivery in the other camp. Require `Journey actor=` and `CampPartition gate: PASS`. Compare the Outbound, Returning, Local, Reloaded and Delivered PNGs. Check the camp number, motive, route estimate and cargo. The traveller must return with the same identity and load after disk restore and finish at the same time as uninterrupted play. For 30 adults use the [paired route](../Evidence/Population.md#one-versus-two-camps-at-30-adults--76).

For a [matched scenery comparison](../Evidence/Graphics-2.md#following-a-timber-carrier-79), add `-FollowScenery -Fidelity=2 -NoVSync` to the journey command above. Give each fresh launch its own `-UserDir="<run>/Profile" -abslog="<run>/follow.log"` with absolute paths. On each revision, keep the same editor, resolution and hardware. Require `CampPartition gate: PASS frame=3006` and five `Follow t=` records. The engine sweeps the camera around the followed actor at each journey checkpoint. It measures 480 successive frames after 120 warm-up frames per view. The resident, site and cargo checks inspect Grove’s visible components and picking slots on sample 300. Run `python -B Tools/Release/Follow.py <before> <after>` on the two run directories. Keep both private profiles and their captures for review.

The [regional comparison](../Evidence/Population.md#distant-work-across-camps--80) runs the delivery control with exhaustive sight checks throughout. The followed camp uses scheduled surveys. Require equal state before save, an empty survey list on restore and matching delivery after returning. Run `./Tools/Release/Population.ps1 -Regions -Calls 1600` for the two- and three-camp portable diagnostic. Inspect `Intermediate/Regions-1600.csv` for paired timings, equal world seconds and zero differences. For a day use `-Calls 86400` and retain the first stop record. Apply the [growth gates](../Evidence/Population.md#growth-gates) independently of a passing sample.

For the focused 30-settler, three-camp case, append `-CampCouncilCheck` to the command above. This selects only the final setup. Require two `CampCouncil camp=` lines with distinct leaders and goals, the foreign assignment, offer and claim denials, `localCollection=PASS disk=PASS` and `CampPartition gate: PASS`. Review the two leader PNGs against the logged IDs, camp labels, election results and work goals. Check the second camera shows the off-origin circle and the same leader’s Pack shows one reserved stone. The inspector opens directly. The log checks simulation state and capture completion. Review the rendered text and framing in the images.

Add `-FoodPackCheck` to the council check to capture the same paused leader with a staged batch after the original council capture. Inspect `Camp2Pack` and `FoodPack` separately. The second Pack must show two smoked Lingonberries, age 0 s, 420 s left, 4.25 s lost to rot and 1.50 s lost to mold. The synthetic damage values exercise the display only. The disk storage gate checks actual preservation and custody.

For an independent currency check, append `-CampMarketCheck` to the base `-CampPartitionCheck` command alone. The paused eight-person fixture stages smiths and local barter, selects residents directly and drives the World sheet with in-process keyboard events. Require `CampMarket` with `reserve=1 balance=1 originReserve=0 disk=PASS` and `CampPartition gate: PASS`. Inspect the five `Roster8-Camps2-*.png` captures in the new run directory. Check **Camp 1** shows a declined proposal in `Camp1Declined` and `Camp1Reload`. Check **Camp 2** shows adopted terms in `Camp2Adopted` and the logged issuer holding one unit backed by one bronze in `Camp2Payments` and `Camp2Reload`. Compare the deposit receipt and camp label before and after reload. The seller may reset to a different local resident. The gate checks file creation and simulation state. Review the rendered labels and values in the images.

### Regional harvest and tree detail

Use the [offline helper](#offline-route-and-replay) with separate profile directories for each of these runs.

```powershell
Invoke-OfflineGame harvest '-CampPartitionCheck -RegionalYieldCheck -Fidelity=3'
Invoke-OfflineGame trees '-CampPartitionCheck -OrchardPairs -Fidelity=3'
Invoke-OfflineGame control '-CampPartitionCheck -OrchardPairs -OrchardControl -Fidelity=3'
```

Require `CampPartition gate: PASS` in each log. The harvest run uses ordinary stand positions and a staged observer. Check five species panels, one fruit lot, standing timber after picking, disk restore and the felled apple after one year. The paired run moves specimens in an isolated scene for comparison. From left to right each frame shows a reference tree and a fruit plant. Apple and mango use Copse as the reference, plum and banana use SilverBirch, and coconut uses RiverWillow. The control substitutes regular timber stands on the right. Verify Ultra, noon lighting and the camera distances in the logs.

Review frames 0 and 1 at 34 and 65 metres. Frames 2–5 bracket the two authored transitions using the instance bounds, field of view and camera distance factor. These distances estimate where the renderer switches detail. Frames 6–8 request each of the three body detail levels at a fixed 46 m on the fruit plant alone. Compare shape, ground contact and leaf coverage across each pair. The capture directories contain `Orchard.csv` with 60 frame, GPU and primitive samples per static view after warm-up. Compare matching views separately from moving population runs.

### Other offline checks

For interactive review add one switch below to `& $editor $project -game -NoLiveCoding -windowed -ResX=1920 -ResY=1080 -ForceRes -OfflineLock -NoSound`. Keep a focused window for pointer and keyboard checks. Record manual input and visual inspection separately from automated gate results. Look in `Saved/Logs/Genisis.log` and `Saved/Screenshots/WindowsEditor`.

| Switch | Observable outcome |
| --- | --- |
| `-DesktopCheck` or `-UIReview` | Desktop gate passes after controller input, preset and camp restore, dirty drafts, synthetic discovery and chart navigation. UIReview tours 21 views including native Slate. Both use the UIReview slot. |
| `-ResourceCheck` | With the offline helper, require four distinct seed 97 route profiles. Categories 0, 1 and 2 count navigation steps to stocked forage, wildlife and ore at a fixed time. Check seven visible Pack page assertions, the isolated slot restore path and `Resource gate: PASS frame=8 provider calls=0`. A familiar remote seam may lose its mining action. Only a resident in sight can read the remaining quantity. |
| `-InspectionCheck` | Follow a moving boar, inspect berries, house and dropped timber. Check the three offers, outfits, age, pregnancy and grief. Inspect PackOffer, CohortBody, GestationBody, GriefBody, BronzePack and CurrencyRejected, CurrencyAdopted and CurrencyPaid images. Require Inspection gate PASS. |
| `-RosterCheck` and separately `-VillageCheck` | Capture setup, then exercise the Regression slot. The latter changes and repairs a test SOUL and starts a seed 731 wetland trial in heavy rain. Inspect Village gate and totals for 30 people at 1,200 seconds and VillageCheck.png. |
| `-StormCheck` and separately `-ObserverCheck` | Run eight residents to 720 seconds. Check scripted pause, step, follow and previous-day inspection in Observer gate and Chronicle.png. For a manual classic run launch at 1280×720 and press D. |
| `-DecisionCheck` | Require `Decision fixtures: PASS`, Decisions.png and no transport. Fixtures exercise invalid, stale, wrong-actor and disconnected responses. Require `Encounter wall deadlines PASS` with nine world seconds, one call and one validated reply before the provider deadline. The separate `-EncounterStudy` comparison enables the eight-world-second cutoff only for its local trial. |
| `-ShelterTitleCheck -OfflineLock -UseFixedTimeStep -fps=30` | Require `Shelter title gate: PASS provider calls=0`. Review Home in ShelterTitle20/40/60/80/100.png for the guest, restored joint title and proposed transfer, expired proposal, restored sole holder and ended extraction terms. Compare the logged row widths and full names with the 170-unit value column. Long entries use a hover readout. After the [household split](#separate-homes), two manual checkpoints live under `Saved/Validation/ShelterTitle`. |
| `-InteriorCheck -UseFixedTimeStep -fps=30` | Require `Interior gate: PASS`, a room reload, roof, mesh, light and tick counts, the Interior screenshots and validation of `Saved/Validation/InteriorReplay.txt`. |

For [daily calls](play.md#daily-calls), append `-CallsPerDay=124` to `-DecisionCheck -OfflineLock`. Require `Daily allowance PASS` and both decision and encounter markers. Check the three `Daily burst` rows for service and deferrals in each camp. The built-in transport resolves real Council queue entries without contacting external services. Inspect Decisions.png for the setup control. Run `-UIReview -CallsPerDay=3 -OfflineLock` with a separate user directory to inspect all three rows in the in-game Activity panel. This tour displays synthetic aggregate counts.

In the storage check, require `Daily storage PASS camps=3 remaining=1 then 0 / disk reloads=2` alongside the existing migration and storage checks. The [scheduling fixture](../Tools/Release/SchedulingTest.cpp) also checks the previous schema, overspending rejection, next-day admission and replay.

For the optional stalled-turn comparison, launch a fresh process with `-DecisionCheck -OfflineLock -EncounterStudy`. At both 1× and 25×, the same three settlers face a bear with one delayed offline guard reply. Compare the ordinary pending-action path from #29 with the trial that holds participant positions for up to eight world seconds. Only the trial uses this cutoff. At every playback speed, encounters in continuous play use the [existing queue and provider deadlines](architecture.md).

Compare the `Encounter study` log lines for wall time, queue age, world seconds per wall second, calls, positions, work progress, eligibility, choices and fallback. Check `world_limit` and `provider_wall_s` separately.

For a single portable case use the VS 2022 x64 developer prompt after building. Run these commands separately with each name substituted for VillageTest as needed. Keep assertions enabled.

```bat
cl /nologo /EHsc /std:c++20 /O2 /fp:precise Tools\VillageTest.cpp /Fo:Intermediate\VillageTest.obj /Fe:Intermediate\VillageTest.exe
Intermediate\VillageTest.exe
```

StormTest covers First Storm. CampTrial compares one, eight and thirty people with a mid-run checkpoint. DecisionTest covers personal context, stale choices and refusals. Use the full suite for construction, household, cohort, gestation, loss, pack ownership, disputes and currency cases. Use seed 97 for copper, tin and bronze. Check remaining work and materials through reload, then compare votes, metal backing, refusals and paid timber in Events and Payments.

The [offline household fixtures](../Source/Genisis/Households/CareReview.h) start eight adults on forest terrain generation 2. The disk check and [HouseholdTest](../Tools/HouseholdTest.cpp) exercise both original schema 79 histories. [MigrationTest](../Tools/Integration/MigrationTest.cpp) also checks their complete tapes against the writer from [26fc70e](https://github.com/DanielssonThomas/Genisis/commit/26fc70eaf139614e70c5da20fdd3e2b28d6daaeb).

- Seed 2864 replays the schema 73 opening through second 30. All eight claims precede the larger floor plans. After a normal restore, the second and third residents form household #2 at second 766 after food gift #1. Check the first delivery at 920, reload and verify that they share the second resident’s roof at 953.
- Seed 3879 starts on schema 79 with no pre-existing claims. The first and seventh residents form a household at second 1,781. Save after their first delivery at 1,782, when they have separate homes. After reload they share the first resident’s new home at 1,783.

On schema 80, another resident operates a fitted entrance before either couple meets. Recovery starts on the inside at the fourth second. The first change to fatigue is at second 594 for seed 2864 and 623 for seed 3879. Both old openings also run on current rules with a save at that first crossing. Check all eight residents and exact resumed state through the former shared-roof times.

For the live histories, keep the same eight residents, environment and decision rules. Follow every willing pair through the first care handoff with separate beds and a later shared place. Pin the observed steps when testing. The same second can contain several turns.

- Seed 1014 migrates at second 30. Residents 7 and 3 form household #9 after gift #8 at second 1,887, make one delivery at 2,041 and share home 7 at 2,118. Check steps 1,933, 2,087 and 2,177 after the opening. Step 2,176 still has separate assignments at 7 and 3. Count residents from zero.
- Fresh seed 2630 forms household #9 from gift #8 between residents 7 and 1 at second 1,322. The first handoff at 1,341 leaves them in separate rooms. Both runs share home 7 at 3,412 after 3,518 steps. At step 3,517 the guest still has home 1. Repeat offline with the ordinary disk restore after step 1,412.
- In the extra portable check for seed 3328, residents 2 and 7 share a home when they form their household at second 1,217. Their first handoff occurs four steps later. Reload through 120 further steps and compare both states.

HouseholdTest also exercises seed 4 in historical playback. That household depended on harvested bears returning.

[WildlifeTest](../Tools/WildlifeTest.cpp) checks how removing both local boars keeps a range empty through the next litter while an unharvested pair breeds. Follow the first arrivals into the depleted range and compare the next birth with the control. The fixture also runs each birth checkpoint through two offline replay readers and checks keeper ownership, visible young, food scarcity and caregiver loss.

For entrances, substitute [FurnishingTest](../Tools/FurnishingTest.cpp) for VillageTest above. Expect `Furnishing checks passed`. The fixture loads a simulated older home with an open entrance, checks title and grant retention in schema 48, refusal, expired alteration rights and withdrawal of consent, and compares offline flap installation across reload and replay. It checks fitting times of 12 seconds for a flap and 20 seconds for a door (16 with a bronze axe), single refunds on cancellation and pooled salvage after repair.

## Measuring a settlement

Default population runs use generation 2. Compare the same 30 adults on generation 3 and the new 4,096 m world with separate labels and the same camp count. Verify the second log contains `Finite route terrain=4` and check both recordings with `Intermediate/Replay.exe`. The two terrain versions can produce different decisions. Compare each replay with its own recording.

```powershell
./Tools/Route.ps1 population -Label CampControl -Camps 1 -Policy offline
./Tools/Route.ps1 population -Label Continent -Camps 1 -Policy offline -FiniteRoute
& $python -B Tools/Report.py CampControl/offline Continent/offline
```

Use one process at a time on an idle host. Preserve previous outputs before running fixed names again. An offline run requires no model. **Only for local trials**, start a cloud-disabled loopback Ollama with an installed text-capable GGUF model as described in [Optional models and speech](play.md#optional-models-and-speech). Check the exact selected model in the game log. Keep captures, traces and background inference out of timing runs.

```powershell
./Tools/Release/Population.ps1
./Tools/Route.ps1 population -Label M6 -Policy offline
& $python -B Tools/Report.py M6/offline
```

[Population.ps1](../Tools/Release/Population.ps1) probes public admission, step times and repeatable reload. Add `-Calls 86400` for longer histories. Keep tests past slot 32 separate from the public 1–30 adult range. See [roster transport](../Evidence/Roster.md) and [population gates](../Evidence/Population.md).

Use `./Tools/Route.ps1 population -Label DailyTrial -Camps 2 -Policy continuous -CallsPerDay 12` to force the limit during a short run with cloud disabled and a verified local model. Use a fresh label without the limit for the reference. A CSV counter difference omits warmup charges. Compare launch totals across the `Continuous day=` camp rows and the request tape. Run `./Intermediate/Replay.exe Saved/Routes/DailyTrial/continuous.replay` and require MATCH. Use 124 for the supported opt-in setting. The population release gates remain in force.

Population runs use the editor offscreen at 1920×1080 with 30 adults. For the complete comparison use a fresh label and one process per policy. Omit `-Policy` for offline, continuous and strict in sequence. `-Speed 5` is an accelerated diagnostic. Keep the CSV, profile, log, metadata and private replay together under `Saved/Routes/<label>`.

```powershell
./Tools/Route.ps1 population -Label Study1
& $python -B Tools/Report.py Study1/offline Study1/continuous Study1/strict
```

[Report.py](../Tools/Report.py) checks viewport, five legs, timing, rate, GPU data and activity. An offline launch should have no arrivals, dispatches, decoded replies or model commits. Look for actual calls and validated decisions with the logged model for local trials. Separate replies from commits and all simulation choices. A held clock can lower achieved speed. A strict wait or idle provider cannot qualify as continuous work.

The [measurement window](../Evidence/Population.md) starts at the first draw and ends at the last.

- **Wait time.** In the CSV, `queue_age_s` measures the oldest pending choice at each draw in wall seconds, including time in flight. A wait already underway keeps its original start time. The first `queue_peak_s` equals that first age. Each later peak covers the whole interval since the preceding draw, including waits up to completion, cancellation or expiry. The report's `queue_age_s` is the maximum of those peaks, including the first. The separate `queue_peak` reports the largest sampled queue length.
- **Participation.** `participation_pct` is 100 × `participants` / `eligible`. Count distinct adults with a validated decision after the first draw through the last. For the denominator, count each adult once in the final cumulative `eligible_mask`. It includes pending choices and open controlled decision boundaries at entry, then adults reaching a controlled boundary before reservation, deferral or fallback. With no eligible adults, `participation_pct` is `NA`.
- **Older captures.** When both `queue_peak_s` and `eligible_mask` are absent, the report uses the largest recorded age sample and retained validation logs where available. Eligibility and participation percentage are `NA`. A file with just one of these columns is invalid.

Check the result column before comparing runs.

- **INVALID** means at least one measurement condition failed. Inspect the corresponding log, metadata and CSV before rerunning. Preserve failed attempts.
- **PROFILE** describes diagnostic data. Use the applicable [release criteria](../Evidence/Release.md) before claiming support.
- **PASS** and **REVIEW** refer to the historical packaged matrix budget. Report the exact device and workload alongside the result. A review needs investigation.

## Packaged matrix and profiles

For a short offline check, preserve any earlier `after` files first. Run `./Tools/Route.ps1 after` on a fresh UE 5.9.0 Development package and then `& $python -B Tools/Report.py after`. The driver uses the engine’s Python interpreter for the same checks as the report. Supply `-Engine` for another install. Inspect the log and CSV together. Expect one settings line like this and one `Route adults=30` line.

```text
Route 1920x1080 scale=100 vsync=0 shadows=3 rate=5 package=v1 sg.ShadowQuality=1 mode=offline quick=1
```

The Medium shadow group is 1 and its effective `r.ShadowQuality` is 3. The run name determines the expected rate, decision policy and duration. A quick profile spans five legs over 20 wall seconds after a five-second warm-up. Check zero offline requests. A valid tagged package reports **PROFILE**, even for matrix names. These runs stay outside historical budget summaries. Preserve untagged results as recorded. Historical packages require shadows 1. Population measurements use editor metadata and shadows 3. Adding a population JSON file to a tagged package invalidates it.

Use the fresh Development package and cloud-disabled loopback server. [Route.ps1](../Tools/Route.ps1) starts a separate process per repetition. Run each line separately. `matrix -First 7` resumes the six local trials. `extra` adds a 25× offline stress trial and a 5× strict local run.

```powershell
./Tools/Route.ps1 matrix
./Tools/Route.ps1 extra
& $python Tools/Report.py | Set-Content Saved/Results.csv
./Tools/Footprint.ps1
```

Seed 731 starts 30 woodland settlers. The pre-roll reaches 165 simulation seconds. Allow 60 wall seconds of warm-up at 1× and five 36-second legs through trees, rain, building, inspection and distance. Nearest-rank wall percentiles measure DrawHUD intervals. Game-thread timing includes scheduling and snapshot copies. Workers and rendering have separate costs. Paths include detours. Backlog includes partial seconds. Sampled working set covers the process while NVIDIA readings cover the entire device and can miss spikes. Compare [trial data](../Evidence/Runs.csv) with the matching [results and limits](../Evidence/Results.md).

For CPU or GPU investigation use matching driver settings. Run `./Tools/Route.ps1 before` on the isolated `e9995de` baseline package and `./Tools/Route.ps1 after` on the optimized package. Run `./Tools/Profile.ps1 before` and `./Tools/Profile.ps1 after` in the corresponding trees to export Insights timers for seconds 5–25. Preview cleanup with `./Tools/Footprint.ps1 -CleanRoutes -WhatIf`. With the game and Insights closed, `-CleanRoutes` removes only the named generated route files. The project input count includes README and omits docs, Art and Evidence.

For a short local recording run `./Tools/Route.ps1 localtest`. Resolve the Replay line from `Saved/Routes/test.log` using the extraction above and run `./Tools/Check.ps1 -Replay $tape`. Compare applied model choices with the recorded session. `./Tools/Route.ps1 recheck` records a strict run and repeats the six continuous trials. Keep [captures](../Tools/Captures.ps1) separate. `./Tools/Captures.ps1` uses the packaged launcher and target, moves the pointer and writes local outputs under `Saved/Milestone4`.

## Frame timing

```powershell
./Tools/Release/Capture.ps1 -Label Town1 -Scene Town -Rate 1 -Tier 2 -Board
& $python -B Tools/Release/FrameReport.py Saved/Release/Town1/frames.csv
```

Use a fresh label for every editor or packaged run. Add `-Game $game` for the actual packaged binary and omit `-Board` without NVIDIA tooling. **Early** starts with eight adults after 260 steps on seed 473. **Building** and **Town** use thirty adults after 929 and 6,400 steps on seed 44. Select `-Camera Close`, `Village`, `Overview` or `Travel`, rate 1, 5 or 25 and tier 0–3. The private 1080p run defaults offline. Optional `-Local` uses the installed Qwen model specified in [Capture.ps1](../Tools/Release/Capture.ps1) with cloud disabled. Frame percentiles exclude setup and settling. Compare frame intervals, simulation steps and world time separately. Discussions and strict decision waits can hold the world clock while frames continue.

## Visual and asset review

Use a focused desktop and fresh captures. The [authoring guides](architecture.md#authoring-and-measured-history) own the generators. Compare the same camera, weather, lighting and tier. Keep generated players and profiles local.

- **Homes.** Run `./Tools/Construction/Capture.ps1 -label Bay14Live -mode ExtensionRun -n 4` for natural delivery with a reload. `./Tools/Construction/Capture.ps1 -label Bay14 -mode ExtensionStudy -n 1` supplies boards and reloads at the wall. Compare the [construction review](../Evidence/Construction-4.md) and [interior checks](../Evidence/Integration.md). Use the portable fixture to establish material accounting.
- **Selection.** Run `./Tools/Lakeside/Capture.ps1 -Mode Targets -Tier 0 -LargeUI -DisturbPointer`. Repeat with tiers 1–3 and standard UI. Use `-Mode Track -DisturbPointer` for motion and add `-Walker` for follow. Check hover and click after interference against the [selection study](../Evidence/Expression-3.1.md#selection-follow-up) and [graphics review](../Evidence/Graphics-2.md).
- **Terrain.** Run `./Tools/Lakeside/Capture.ps1 -Mode Field`, then switch to `-Mode Orbit` or `-Mode Atlas -Seed 731 -Layers`. Add `-M1Light` for historical light. Use `.\Play.cmd -FromSource -GameArgs "-Lakeside -OfflineLock -Fidelity=3"` for the paused scene. Compare [Lakeside](../Evidence/Lakeside.md), [ecology](../Evidence/Ecology.md) and [craft notes](../Evidence/Craft/Ecology.md).
- **Costume and motion.** Run `./Tools/Lakeside/Stages/Trial.ps1` for paired summer and winter Views. Follow a worker and inspect ordinary meetings. Use [motion procedures](../Evidence/Motion-3.md) and [expression checks](../Evidence/Expression-3.1.md) to assemble the local players. In Expression.html use Space to play and arrows to step at 30 fps.
- **Weather and scale.** Run `./Tools/Captures.ps1 -Environment` and `./Tools/Captures.ps1 -CompareGraphics` separately. Use `-GroveReview` on the standalone game to capture sun and rain at three distances, HUD and debug. Add `-CharacterGallery -Fidelity=3 -windowed -ForceRes -ResX=1200 -ResY=1440` for six angles per design. `-StormCheck` runs the moving review. See the [original conditions](https://github.com/DanielssonThomas/Genisis/blob/6fe00ee527f9003c154ae16fd8d57493cb7751cb/README.md#recreate-the-visual-review) and [release handover](../Evidence/Craft/Release.md).

### Family motion

Use a fresh editor build and the [shared machine lock](../Evidence/Ecology.md#reproduction) for each [offline study](../Evidence/Craft/Stages.md#family-motion). Run each command separately. Choose a fresh label when repeating a study.

```powershell
./Tools/Lakeside/Stages/Compare.ps1 -Study Cohort -Label Family1
./Tools/Lakeside/Stages/Compare.ps1 -Study Cohort -Generated -Label Family1
./Tools/Lakeside/Stages/Compare.ps1 -Study Boundaries -Label Family1
```

In `Saved/Lake`, compare the same child at birth and ages 6, 13 and 18 on the cast and procedural figures. **Boundaries** uses the cast only. Check both three-day stage changes, birth and recovery completion before and after pause and disk reload. A change of shelter or caregiver must preserve the fit. Compare the [HUD-free recordings](../Evidence/Craft/Stages.md#source-review-at-23977bc) and [graphics tiers](../Evidence/Craft/Stages.md#comparing-graphics-costs). These controlled scenes leave population growth disabled in ordinary play.

## Optional local checks

Run `-LocalCheck` in a separate process with the offline lock removed only for this check. With a verified, cloud-disabled local model expect three validated actions and zero failures in strict mode. With the server stopped check disconnected discovery and zero generation calls. Record each condition separately. See [inference evidence](../Evidence/Inference.md) for what the historical probe covered.

## Matched decision trials

After `./Tools/Check.ps1` builds `Intermediate/Scenario.exe`, run `python -B Tools/Routing/Compare.py` offline. Expect six rules records, one routine and one interrupt decision for each seed from 731 through 733.

The [matched trial](../Evidence/Routing.md#repeat) explains how to add both local models with `--local`. Only with separate authorization, add `--hosted-luna` to the same command for up to six serial requests after local shutdown. This uses ChatGPT plan quota.

## Record the result

Keep the exact command, commit and working changes, build target, mode, hardware, flags, provider ID when applicable, observed values and artifact location. Cite the applicable report in [Evidence](../Evidence) with its original revision. Keep profiles, private tapes and local HTML reviews out of public links.

Mark each check **passed** with fresh evidence, **failed** for a reproduced mismatch, **blocked** for a missing prerequisite or **not_run** for a skipped procedure. Explain any **not_applicable** result. A source build cannot certify a package, headless output cannot establish interactive appearance, and an offline run establishes no live provider result. Repeat affected checks on the delivered revision.


## Historical reference

Use the [setup record](https://github.com/DanielssonThomas/Genisis/blob/6fe00ee527f9003c154ae16fd8d57493cb7751cb/README.md#setup-record), [observer baseline](https://github.com/DanielssonThomas/Genisis/blob/6fe00ee527f9003c154ae16fd8d57493cb7751cb/README.md#observer-regression-and-demo-results) and [original review](https://github.com/DanielssonThomas/Genisis/blob/6fe00ee527f9003c154ae16fd8d57493cb7751cb/README.md#review-notes) for the recorded toolchain, earlier controls and retired visual criteria. Compare the [release measurements](../Evidence/Release.md) and [storage measurements](../Evidence/Results.md) within each report's revision and workload.

## Carrying gear in the editor

After the editor build, run `./Tools/CarryingGear/Review.ps1 -Label Trip01` in PowerShell 7 from the project root. Use a fresh label per run. Each tier starts an isolated hidden offline game and writes nine stills and a log under `Saved/CarryingGear/Trip01-<tier>`. The editor-only scene pauses three settlers, seeds one pair of owned carriers and fills the basket with fifteen stones. It compares trips in copies, checks the normal choice menu, tests refusal and acceptance, reloads through the camp files, and checks mesh identity, nonblocking collision, counts and insert height. The last image opens the real Pack page.

Review the rear silhouette, empty mouth, load height, body clearance and inspector in the images. Full and excess should differ by four centimetres. Compare Excess and Reload for the same gear and cargo. This paused scene does not measure continuous motion, frame costs, injury frequency or packaged performance.

For fitted straps, add `-FitViews` and use a fresh label. Repeat with `-Woman` to see the necklace and narrower tunic. After the ordinary gameplay and save checks, the editor poses each carrier for front, side, rear, three Walk samples, winter front and three Reach samples. Inspect continuous leather over both shoulders, around each armhole and down to the lower shell. Check both seam heights, neck clearance, sleeves and belt. The optional `-Generated` switch with `-FitViews` replaces this second scene with the Classic procedural bodies. Its stride and reach slots are stationary unclothed and padded coat comparisons. The [Blender fit test](../Art/CarryingGear/README.md#fitted-runtime-shells) checks every Walk and Reach frame on the six approved bodies.

## Hunting review

After building the editor, run the game's offline review from the repository root in PowerShell.

```powershell
$engine = & ./Tools/Engine.ps1
& "$engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/Genisis.uproject" -game -NoLiveCoding -OfflineLock -NoSound -unattended -windowed -ForceRes -ResX=1920 -ResY=1080 -GroveReview -HuntingReview
```

Open `Saved/Screenshots/WindowsEditor/HuntingApproach.png`, `HuntingDecision.png`, `HuntingChoice.png` and `HuntingOutcome.png` in order. The hunter approaches deer #1, considers withdrawal or pursuit, chooses hunt and receives three meat servings, two hides and three bones. In the game log compare the four `Hunting review` lines. The scout walks during the four waiting ticks. The choice and its resolution both hold world time. This review uses the same opening, local wait and offline fallback as the portable wildlife fixture.

Run `Tools/Check.ps1` for the portable checks. WildlifeTest compares seed 731 in two 64 m cells at breeding and delivery boundaries. It reports wild counts after two years, effort, arrivals and births. It also checks saved choices, stale turns, live custody, private observations and restraint. SchedulingTest exercises the shared deadline, dispatch allowance and failure paths. This fixture holds a turn without a network call.

## Shore fishing

Build the editor from the current checkout. From the repository root run the offline game review.

```powershell
$engine = & ./Tools/Engine.ps1
& "$engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/Genisis.uproject" -game -NoLiveCoding -OfflineLock -NoSound -unattended -windowed -ForceRes -ResX=1920 -ResY=1080 -GroveReview -FishingReview
```

Look for three `Fishing review PASS` lines in the game log. The lake should show five perch left and two practice casts. The river should show three trout left and four casts. The coast should show four sea bass left and three casts. Each settler starts without a berry location, chooses Eat, spends one stick and one fibre, practises and lands one fish. The review puts the serving down, reloads the camp and picks it up before capturing `LakeCatch.png`, `RiverCatch.png` and `CoastCatch.png` under `Saved/Screenshots/WindowsEditor`. Check the water behind the settler and the name in the catch label. Compare the activity and stock with [NutritionTest](../Tools/NutritionTest.cpp).

During ordinary play, approach a visible lake, river or coastal bank where fish are rising. Open Pack and watch rod practice increase while other settlers keep their own knowledge. The lake and the coast close in winter. The river closes in summer and winter. Flooded or frozen water closes the affected bank. A missing fish returns after 180 seconds at the lake, 240 seconds at the river or 210 seconds on the coast, checked every five seconds while open. A closed season can delay the next return.

## Separate homes

[SatelliteTest](../Tools/SatelliteTest.cpp) runs the offline household planner at the actual copper vein in two settled seed 166 worlds. At the nearby home, nine hand loads cost 387 seconds. Moving the home survey to (78, 18) raises the estimate to 972 seconds. The resident with supplies and six observed logs starts a real building project. With no local timber the same worker keeps the guest bed. Personal refusal keeps the bed too. The builder walks and spends timber during the next 120 ordinary steps. The test compares uninterrupted and resumed snapshots, then follows a pair of neighbouring builders through housing and a voluntary shift.

At four residents, one named village and one recorded residence decision, the portable fixture wrote a 36,061-byte text checkpoint with zero model decisions. Graphics throughput, maximum world advancement rate, inference latency, peak memory and larger settlements remain unmeasured.

Build the current editor and run the shelter title check listed above. Require `Satellite offline split after two disk restores: population=4` with positive work and wood counts and the ordinary shelter title pass with zero provider calls. The gate restores the newly surveyed village, advances 120 offline steps, then saves and restores the physical work. Use the same isolated slots as the title checks.

## Livelihood comparison

Run `./Tools/Check.ps1` from the repository root. [LivelihoodTest](../Tools/LivelihoodTest.cpp) observes the first adult in each settled opening for 2,159 offline steps. It samples each food group just before the 720-second daily reset. The direct work measures include making the rod, casting, resolving the game encounter, picking berries and working the plot. Each share uses all 2,159 steps, including travel and rest. Carried stock counts servings in the pack at the end of the observation.

| Setting | Rod / game / berry / plot ticks | Direct share | Output | Servings eaten | Carried |
| --- | --- | ---: | --- | --- | ---: |
| Coast | 15 / 0 / 0 / 0 | 0.695% | 12 catches | 12 fish | 0 |
| Woods | 0 / 3 / 4 / 0 | 0.324% | 1 deer in 1 attempt | 3 meat, 5 fruit, 1 fungi | 1 |
| Field | 0 / 0 / 1 / 12 | 0.602% | 10 harvested servings | 6 fruit, 1 pulse | 4 |

These starts vary equipment, terrain and opportunities together. The coastal visitor knows a nearby spring and berry patch and can make a rod. When a copy starts with the same shoal empty, the first hunger decision changes from shore fishing to berries. Within 18 ticks the visitor has eaten fruit and saved the rod materials. The forest tracker sees a resting deer within range and has a tool and prior practice. The marsh resident has a hut, clean water storage and farming knowledge, so the garden can mature between berry trips.

The test moves the four harvested servings into the existing trade fixture at the same clock reading, 2,161 s. This stages access to a nearby buyer and maker. The grower’s journey is outside the measurement. Loose stone has run out. With the buyer missing an axe, the hungry maker takes a paid order. With the buyer already carrying an axe, the same pair swaps one serving for one stick. Both branches leave the buyer three servings and the worker one. The order branch saves during production and checks the final state against uninterrupted play and replay. The delivered portion keeps harvest time 2,106 s and expiry 3,906 s.

## Hare care

Run `./Tools/Check.ps1`. WildlifeTest follows the same hare through two offline care visits and a controlled choice, checks shelter, water and feed separately, plays both sides of the production cycle twice and imports a schema 65 camp. It also checks loss under prolonged thirst and release when the remaining adult declines care.

After building GenisisEditor from this checkout, run `./Tools/Integration/Gates.ps1 -Checks Keeper -Label HareCare` from the repository root. Read `Saved/Validation/HareCare/Keeper.log` for `Keeper gate: PASS provider calls=0`. The match starts with the same seed, household and tame hare #1. At second 360, check that only the willing keeper spends a turnip and rainwater. Reload and branch to the consenting successor #3. At second 420, the hungry original keeper receives a single hare meat lot, one hide and one bone. Neglect yields nothing. The gate also reopens the harvested state and checks for a repeated award.

## Local diets and population performance

On 1 January 2027 the [local diets comparison](https://github.com/DanielssonThomas/Genisis/issues/97) used the [population route](../Tools/Route.ps1) from [#6](https://github.com/DanielssonThomas/Genisis/issues/6). Build GenisisEditor at each revision, then run `./Tools/Route.ps1 -Mode population -Label DietTrial -Policy offline -Speed 1` with a fresh label. These observations used 30 adults at 1080p on an i7-14700K and RTX 4070 SUPER. Each measured window advanced 180 world seconds in 180 wall seconds, with zero inference calls and zero seconds of queue age. The starting world second varied with warm-up.

| Revision | Change | Frames/s | Peak RSS (MiB) | Peak device memory (MiB) |
| --- | --- | ---: | ---: | ---: |
| ba0bd75 | Baseline | 254.1 | 3144 | 3821 |
| 5938375 | Meals | 240.7 | 3134 | 3843 |
| e8f9cb1 | Wildlife families | 269.6 | 3178 | 3630 |
| 3c81f81 | Hunting | 247.3 | 3184 | 8569 |
| 54eb24f | Freshwater fishing | 264.4 | 3188 | 3672 |
| b7c1bf3 | Keeper care | 252.3 | 3200 | 4119 |
| c5b2e61 | Kitchens | 253.9 | 3182 | 4289 |
| 5a19fb8 | Coastal fishing | 246.4 | 3160 | 4160 |

Each row represents one run. Frame rate is the sample count divided by elapsed time. Device memory includes other applications. A reading with the game closed after the hunting run was 7,776 MiB. The measurements cannot isolate GPU allocation by the game or establish a sustained frame rate change.

The final replay verifier matched all eight recordings. The final editor passed Storage, Keeper, Village, Decision and Desktop checks, including 18 historical migrations and the kitchen disk round trip. The scheduling test admitted one urgent request while a scout continued moving through eight simulated seconds. Live model load and queue latency remain unmeasured. These results do not change the supported population.
