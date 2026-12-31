# M6 population comparison

The [route procedure](../docs/validation.md#measuring-a-settlement) exercises the 30-adult game. The [portable probes](../Tools/Release/Population.cpp) verify the constructor limit, deterministic stepping and reload. A request above the cap that produces 30 adults is **unsupported**. Only a rendered run with real provider traffic can supply model rates.

## Capture contract

Build the source revision under review. Use one fresh editor game process per policy on an otherwise idle machine. Keep hardware, model digest, driver, quality, provider order and speed fixed across repetitions. Start with offline rules, follow with continuous local choices and end with strict local waits. The engine selects the first eligible loopback GGUF. The harness requires cloud disabled, checks its ID and uses a separate route save slot. Restart with a fresh label on mismatch, launch error, incomplete output or a timeout after 420 wall seconds. Keep failed runs with their reason.

The [route](../Source/Genisis/Route.inl) starts seed 731 in woodland, takes rules to world second 165 and warms up at 1× for 60 wall seconds. Sample for 180 wall seconds over five equal camera legs including rain and the decision inspector. Use offscreen 1920 × 1080 Medium at 100%, VSync off. Repeat three times per policy at 1× for promotion. Record 5× and 25× separately for advertised faster speeds. Preserve the CSV, log, metadata, board samples and replay under the same name.

### One versus two camps at 30 adults • #76

Build the editor and portable replay from the same source. Keep a single checkout, renderer, driver and local model for the pair. Follow the capture contract above. Run these commands separately in PowerShell 7 from the repository root with fresh labels.

```powershell
./Tools/Route.ps1 population -Label JourneyOne -Camps 1
./Tools/Route.ps1 population -Label JourneyTwo -Camps 2
python -B Tools/Release/Journey.py JourneyOne JourneyTwo
```

For an offline comparison specify `-Policy offline` on both launches and `-p offline` on the report. Keep separate labels for retries. Each label contains policy names under `Saved/Routes`. Keep the CSV, log, metadata, board samples and replay together. Log the source revision and working tree changes alongside the results.

Both controls use seed 731, the current woodland generator, stock definitions and profiles, ordinary settlement and the opening meeting. Camp membership uses the game's seeded partition of the same 30 seats. The existing pre-roll, camera, weather, warmup and 1× sample follow. No route specifies a destination or chooses an actor's work. Omit `-Camps` to repeat the historical generator and start conditions.

The [paired report](../Tools/Release/Journey.py) verifies the engine's roster, camp count, seed and policy against the requested pair. It uses [Report.py](../Tools/Report.py) for per-capture metrics. Frame p50, p95, p99, maximum, GPU p95 and simulation p95 use milliseconds. RSS and board reserve use MiB. Queue age uses the oldest interval peak in wall seconds. Calls per settlement day equal sampled dispatches × 720 divided by advancing world seconds, with `NA` at zero progress. The two camps share one day and one provider. Check each tape against its own final snapshot with `Intermediate/Replay.exe`. Report divergent tapes individually. Independent settlements can finish with different world times and decisions.

Review the listed misses against the [growth gates](#growth-gates). An invalid profile or replay failure also sets a nonzero report exit code. Missing board readings, host headroom, interaction timing, full usage, pending-work continuity and repetitions require separate evidence. A single pair cannot establish roster support.

#### Results on 30 December 2026

[Source e30ec4e](https://github.com/DanielssonThomas/Genisis/commit/e30ec4ec582c471fa971f93e85a3e7ec1b8e3468), UE 5.7 Development editor, labels `JourneyOne` and `JourneyTwo` above. Only the decision log had uncommitted edits. Each row covers one 180-second sample at 1×. The host used an i7-14700K, 32,451 MiB RAM and an RTX 4070 SUPER with 12,282 MiB on driver 610.88. Both local modes used cloud-disabled loopback `qwen3-vl:4b-instruct` Q4_K_M, digest `ee4b975b58c17ce268cd19d40db35d5edc64603035d2ffc1fee1968eb0947f7b`.

| Policy | Camps | World s | FPS | Frame p95 / p99 ms | Sim p95 ms | Oldest wait s | Calls / applied | Calls per world day | Participation | Reply p95 s | Replay final second |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Offline | 1 | 157 | 202.48 | 6.66 / 7.18 | 0.0031 | 0 | 0 / 0 | 0 | NA | NA | 379 |
| Offline | 2 | 161 | 202.92 | 6.48 / 6.98 | 0.0030 | 0 | 0 / 0 | 0 | NA | NA | 383 |
| Continuous | 1 | 173 | 117.09 | 10.42 / 11.95 | 0.0135 | 102.00 | 32 / 32 | 133.18 | 86.21% | 5.86 | 395 |
| Continuous | 2 | 169 | 115.27 | 11.52 / 13.38 | 0.0166 | 82.00 | 29 / 27 | 123.55 | 82.76% | 5.85 | 391 |
| Strict | 1 | 16 | 116.50 | 10.67 / 12.91 | 0.0312 | 46.93 | 33 / 32 | 1,485 | 81.25% | 5.02 | 182 |
| Strict | 2 | 9 | 113.86 | 11.86 / 14.68 | 0.0301 | 45.62 | 31 / 30 | 2,480 | 92.86% | 6.03 | 179 |

All six portable replays matched their own recorded outcomes. The two-camp strict run advanced only nine seconds, so its daily rate extrapolates 31 requests over a very short interval. No frame exceeded 100 ms. Peak process RSS reached 3,082 MiB, minimum board reserve was 2,530 MiB and recording sizes ranged from 337,646 to 365,427 bytes.

**Keep the cap at 30.** All six runs missed 99% speed. All four local runs exceeded eight seconds of pending time. Both continuous runs and one-camp strict missed 90% participation. No population increase was tested. System RAM headroom, input latency, complete token accounting, repeatability and the cause of the speed misses remain unverified.

The separate [offline observer check](../docs/validation.md) followed actor 6 in Camp 2 on seed 3 from second 300 to 356. The 54 m route estimate was 52 s. After switching to actor 3 in Camp 1 and restoring the loaded traveller from disk, the same three logs arrived in 56 s. Camp 1 stayed local. The [walking fixture](../Tools/ResourceRegionsTest.cpp) measured 134 s via the known valley (121 m) against 154 s on the direct climb (117.3 m). Two logs required two trips by hand or one with an axe.

### Distant work across camps • #80

A temporary instrumented build of `eb59099` timed each `sees` invocation on seed 731 before changing play. For 30 residents across two camps and 1,600 calls, sight tests averaged 213 µs per step out of 927 µs on terrain 3. Travel sweeps took 138 µs. Generation 4 measured 371 µs of 1,789 µs for sight and 120 µs for travel. The nested timers include clock reads and overlap other work. Use these numbers to locate cost. The paired measurements below omit the internal timers.

[Perception](../Source/Genisis/Perception.inl) batches fixed tree checks around each resident, including those in the other camps. Each slot has a five-world-second deadline. Travelling more than six metres on either axis triggers an early survey. During a tick, moving outside that margin forces the full scan immediately. Conversations, encounter turns and pending decisions use current obstructions. Buildings can change during work, so each sight line checks them immediately. The temporary candidates contain trunk locations only. A settler still has to see a tree to learn about it. Save files store the resulting memories and stocks. A cold load starts with empty candidate lists.

Run `./Tools/Release/Population.ps1 -Regions -Calls 1600`. The [population fixture](../Tools/Release/Population.cpp) compares full scans and scheduled checks in the same MSVC x64 process with precise floating point. Each pair starts in generation 3 and alternates which policy steps first. Timers exclude checkpoint comparison and reload. All eight complete windows matched the reference snapshot and restored exactly. Each row covers 1,600 offline calls per policy. The world clock can pause for choices during those calls.

| Adults | Camps | Seed | World s | Full / scheduled CPU wall ms | Full / scheduled p95 µs | Scheduled max µs | Snapshot bytes | Survey bytes |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 8 | 2 | 44 | 1,391 | 145.24 / 139.89 | 238.7 / 229.4 | 1,247.9 | 135,751 | 18,432 |
| 8 | 2 | 473 | 1,534 | 176.30 / 167.00 | 290.7 / 279.8 | 1,377.1 | 130,033 | 12,416 |
| 8 | 3 | 44 | 1,368 | 149.53 / 144.29 | 253.1 / 246.6 | 1,530.4 | 139,936 | 18,432 |
| 8 | 3 | 473 | 1,527 | 165.13 / 159.31 | 254.2 / 247.3 | 1,939.4 | 129,267 | 13,920 |
| 30 | 2 | 44 | 1,262 | 392.82 / 378.42 | 557.5 / 540.7 | 5,471.9 | 206,462 | 69,120 |
| 30 | 2 | 473 | 1,373 | 418.47 / 401.22 | 640.0 / 626.7 | 4,609.2 | 200,511 | 55,584 |
| 30 | 3 | 44 | 1,295 | 382.72 / 369.54 | 529.0 / 521.2 | 6,812.8 | 203,228 | 69,120 |
| 30 | 3 | 473 | 1,363 | 419.55 / 402.91 | 655.7 / 644.6 | 3,794.1 | 200,350 | 59,344 |

Scheduled steps cost 3.4–5.3% less wall time in this single paired sample. The longest step increased in two pairs. The survey column measures vector capacity at the checkpoint, excluding allocator overhead. Restore took 16.4–19.3 ms. Graphics, peak process memory, graphics reserve and model throughput are unknown for these portable samples. The offline checks used zero provider calls.

**The extended run stopped.** At call 6,555 and world second 6,240, resident 8 starved in both eight-person, two-camp worlds on seed 44. Their complete snapshots still matched. A separate fresh executable compiled from the unmodified parent reproduced the same loss at the same time. The 86,400-call trial ended there under the [growth rules](#growth-gates). The other long combinations remain untested. Keep the 30-adult ceiling and the earlier rendered misses.

[CampPartitionTest](../Tools/CampPartitionTest.cpp) records a full-step control and replays its inputs through scheduled checks on generations 3 and 4 with two and three camps. It switches away and back and reloads with a survey still pending. The threat fixture compares a guard choice with an outstanding turn. The [live journey](../docs/validation.md) checks the camera switch, disk save and receipt against uninterrupted exhaustive stepping. Both the 11-frame and 3,006-frame runs returned actor 6 with three units delivered at world second 356.

### Daily continuous allowance • #78

The owner approved an optional 124 calls per 720 world seconds shared by all camps. The [journey comparison](#one-versus-two-camps-at-30-adults--76) measured 123.55 continuous calls per day at two camps. The setting counts attempts, including retries. It starts off. Strict waits and offline play retain their original policies.

The fresh two-camp reference ran before the scheduler change on `164c44c`. Both runs used seed 731, 30 adults, 1920 × 1080 Medium 1×, a 60-second warmup, a 180-second window and a separate UE 5.9 Development profile. The verified loopback server had cloud disabled. The model was qwen3-vl:4b-instruct Q4_K_M, digest `ee4b975b58c17ce268cd19d40db35d5edc64603035d2ffc1fee1968eb0947f7b`. The host was an i7-14700K with 32,451 MiB RAM and an RTX 4070 SUPER (12,282 MiB, driver 610.88). [The validation guide](../docs/validation.md) includes the stress setting of 12 calls, chosen to reach exhaustion within this short capture.

| Continuous 1× | World seconds | Calls / accepted in sample | Frame p95 / p99 ms | Oldest wait s | Served / eligible | Tape |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Allowance78B, original | 169 | 20 / 19 | 20.51 / 21.48 | 79.32 | 16 / 28 | MATCH at 387 |
| Allowance78C, 12 calls | 171 | 2 / 3 | 8.86 / 9.15 | 58.00 | 3 / 30 | MATCH at 392 |

Ten capped calls started before the first sampled frame. One reply crossed the boundary. All twelve charged launches appeared once in the replay. Camp 1 received seven and deferred 118 choices to rules. Camp 2 received five and deferred 110. Both rows missed speed, queue age and participation gates. The baseline also missed frame p95, hitch and graphics reserve gates. The comparison covers one run per setting. The measured rates cannot establish a full-day throughput target or a larger roster.

The offline decision check used nine adults and three camps. With three calls available, seven updates produced one request and five rules deferrals in each camp. The same scheduler and a controlled transport exercised correction launches, pending sightings after reload and the last request in an encounter. Changing the allowance during a day requires a new world. The [portable scheduling check](../Tools/Release/SchedulingTest.cpp) verifies rollover at second 720.

### Reading the report

- Each cumulative count is the last sample minus the first. Rates divide by the exact sampled wall interval in seconds. Speed divides advancing world seconds by that same interval. A dialogue or a strict wait can hold time. Count decisions even if the clock stalls. Exclude the zero first frame. Frame, game-thread simulation and GPU timings are milliseconds with nearest-rank tails. Hitches exceed 100 ms. Simulation and GPU measurements can overlap.
- RSS is peak game working set sampled about once per capture second. VRAM is peak NVIDIA device 0 used MiB, sampled approximately once a second throughout launch across all processes. Short spikes can escape sampling. Metadata includes visible system RAM in MiB, CPU, GPU name, driver, board capacity in MiB, OS version, Git revision, launch UTC and installed model identity.
- Arrivals count new waits. Requests count provider dispatches. Decoded counts completed replies with a positive actor ID. Applied counts model decisions committed after validation. Decisions includes the simulation's other choices. Errors count scheduling or validation failures. Replies can cross a sample boundary. Subtracting these columns does not measure fallbacks. Queue peak counts simultaneous waiting actors including active work. Backlog is accumulated simulation time in seconds.
- Participants count distinct actors with an accepted decision in the sample. Latency p95 is dispatch to application in wall seconds for those accepted replies, rounded by the game to hundredths. The report slices the ordered validation log by the initial and final validated counters and requires matching totals. Queue age includes active work. Traces from #29 through #200 sampled the last running update at each draw. Earlier traces lack age. Rejected response latency remains unavailable. Missing counters appear as `NA`.
- Tokens sum combined prompt and generation usage from replay T records **including warmup**. A missing tape, no usage or an entry without a positive total yields `NA`. The replay lacks wall timestamps, token splits and in-flight work at exit. Keep this count separate from the sampled rates. Offline dispatch and acceptance counts are observable zeros. An idle local run or an offline run with provider traffic is invalid.

## Queue age and participation • #206

The first draw starts the window. Each CSV row reports the current age of the oldest pending choice in `queue_age_s`. This uses the same monotonic clock as admission and includes time in flight. A carried wait retains its original start. A retired wait stops aging. `queue_peak_s` also covers waits that ended after the preceding draw, up to the update that consumed, cancelled or expired them. The first peak equals the first age. The report takes the maximum of these interval peaks for `queue_age_s`.

`eligible_mask` accumulates one bit per adult seat, starting with bit zero for actor 1. Count pending choices and open controlled boundaries at entry. Then count controlled decision boundaries before party reservations, deferrals and fallback. The report counts each seat once. It excludes validations through the first row and includes those through the final row. Each accepted actor must be eligible by the draw that records the decision. With no eligible adults the percentage is `NA`. Earlier routes keep their recorded ages and accepted actor counts. The eligible count and percentage are unavailable for those runs.

### Same workload, fresh measurements

One 1× run per policy on 30 adults at [`b424370`](https://github.com/DanielssonThomas/Genisis/commit/b4243708b16b34c64ee551bc468a35677bdd33bc) on 29 December 2026. A fresh UE 5.7 Development editor used the #200 machine and model, cloud disabled on loopback. Run `./Tools/Route.ps1 population -Label Window206A` and report `Window206A/offline Window206A/continuous Window206A/strict` as in the [capture procedure](../docs/validation.md#measuring-a-settlement). Keep each policy’s raw files together.

| Policy | World s / wall s | FPS | Frame p95 / p99 / max ms | Sim p95 ms | Board reserve MiB | Requests / decoded / applied | Participants / eligible | Accepted p95 s | Peak pending / oldest s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Offline | 180 / 180.002 | 229.66 | 6.10 / 6.93 / 28.35 | 0.004 | 6,946 | 0 / 0 / 0 | 0 / 0 (NA) | NA | 0 / 0 |
| Continuous | 180 / 180.001 | 118.24 | 9.68 / 11.80 / 27.24 | 0.010 | 1,667 | 26 / 26 / 12 | 10 / 29 (34.48%) | 6.01 | 11 / 12.998 |
| Strict | 14 / 179.998 | 117.94 | 9.80 / 11.87 / 24.72 | 0.028 | 1,523 | 30 / 30 / 30 | 12 / 13 (92.31%) | 5.95 | 5 / 34.484 |

**Keep the limit at 30.** Both local policies exceeded eight seconds. Continuous missed 90% participation. Strict reached only 7.78% speed against 99%. Two strict board readings left less than 1,536 MiB free, with the lowest 13 MiB short. The offline run recorded no provider traffic. No frame exceeded 100 ms. Each profile covers one repetition. This comparison lacks the full repeat set, host memory coverage and separate interaction checks.

The time between completed replies while work was pending stayed below the 30 s stop condition. Count from entry or the first occupied row until the next increment of `completed`, a cleared queue or sample exit, then restart if work remains. The longest observed gaps were 7.006 s continuous and 6.111 s strict. A single actor can wait through several replies. On 71 continuous and 10 strict draws the current age was at most eight seconds but the interval peak exceeded eight.

Across 20,984 continuous and 19,515 strict occupied frame pairs with unchanged clock and counters, the change in age agreed with elapsed wall time to within 2.5 µs. A separate count of validation log actors matched all replay decisions, including two continuous and nine strict warmup decisions excluded from participation.

All three tapes replayed exactly. An independent check replayed controlled decision boundaries before each step and application, using the same counter slice and the closing snapshot. Strict had 12 distinct eligible actors across those events. At sample second 177.238, actor 7 entered the queue at world second 180. Requests and arrivals rose from 39 to 40 and completions stayed at 39. This pending decision adds the thirteenth eligible adult. Continuous reconstructed all 29. The actor sets matched the exported masks.

## Local waits at 30 adults • #200

**Keep the cap at 30.** Both local queues again exceeded eight seconds. Strict advanced 13 world seconds in three minutes, down from 21 in the [previous sample](https://github.com/DanielssonThomas/Genisis/issues/6#issuecomment-8177957474). The game spent 163 seconds waiting on dispatched strict requests. Starting a fresh model runner took over half of the HTTP time. Several people needed decisions at the same world second and shared one local worker.

### Unmodified comparison

One capture per policy on 29 December 2026. Fresh UE 5.7 Development editor at `353b3a6`, Windows 10.0.26300, Core i7-14700K, 32,451 MiB RAM, RTX 4070 SUPER (12,282 MiB), driver 610.88. Ollama 0.40.5, cloud disabled, one loopback model, `qwen3-vl:4b-instruct` Q4_K_M, 8,192 context, manifest digest `ee4b975b58c17ce268cd19d40db35d5edc64603035d2ffc1fee1968eb0947f7b`. The shipped adapter requests `keep_alive=0` on every call.

| Policy at 1× | World s / wall s | FPS | Frame p95 / p99 / max ms | Arrivals | Sent / decoded / applied | Decisions / errors | Actors applied | Accepted p95 s | Peak pending / oldest s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Offline | 180 / 180.002 | 234.08 | 5.82 / 6.93 / 188.42 | 0 | 0 / 0 / 0 | 406 / 0 | NA | NA | 0 / 0 |
| Continuous | 179 / 179.996 | 119.70 | 8.99 / 9.31 / 39.28 | 133 | 33 / 33 / 14 | 141 / 119 | 11 | 5.01 | 13 / 11.998 |
| Strict | 13 / 180.000 | 119.67 | 9.00 / 9.44 / 38.62 | 37 | 40 / 40 / 40 | 40 / 0 | 15 | 4.36 | 6 / 29.952 |

Continuous reached 99.45% speed. The oldest wait exceeded eight seconds for 41.01 s. Strict reached 7.22% against 99%, with 73.66 s above the queue limit. The offline control hit a 188.42 ms frame at 4.51 s, a separate failed gate [tracked in #201](https://github.com/DanielssonThomas/Genisis/issues/201). All three tapes replayed exactly through world seconds 402, 402 and 182 in policy order. No larger roster ran.

### Where the clock went

Weight each CSV interval by the **earlier** row. The local worker is occupied when calls exceed completions. A waiting actor stays in the queue while their request runs. This accounts for each wall interval once, to frame precision.

| Policy | Worker occupied s | Queue pending without a flight s | No queue or flight s | Slowest fully observed dispatch to consumption s |
| --- | ---: | ---: | ---: | ---: |
| Continuous | 147.00 | 31.99 | 1.00 | 5.01 |
| Strict | 162.88 | 4.21 | 12.90 | 4.54 |

- **Continuous** collected replies during ordinary one-second ticks. Each of the 33 gaps from completion to the next dispatch lasted 0.997–1.003 s. The peak pending choice spanned sample seconds 98.01–110.01. During that interval the worker spent 10.00 s on three successive calls. The eight-second expiry applies to unsent work outside ordinary conversations. The active call has a separate 12-second deadline.
- **Strict** held world time while requests were pending. The initial six-person queue already had 4.61 s of age at sample entry. Five completions and the start of a sixth preceded the first advance at 25.36 s. The oldest wait accumulated service for other people.
- **Repeated choices** added work. In the strict sample resident 4 chose rest at each world second from 169 through 181. The replay audit found zero fatigue and no need to warm up on each occasion. Those 13 calls occupied 51.92 s. Four others made 14 declines at four-second intervals costing a further 56.77 s. Together they used 60.4% of wall time. These choices all passed validation.

### Local service cost

Pair serial requests in dispatch order with the server's HTTP and runner logs. All 99 dispatches across the two launches started a fresh runner. All 97 consumed replies matched the corresponding replay usage totals, including warmup. Exclude the one request already in flight at each sample start and the one still open at each end. The table gives **mean seconds per fully observed request**, including rejected choices. Use the first change in each route counter to time dispatch and consumption. Boundary frames here were under 10 ms.

| Policy | Calls | Dispatch to consumption | Runner start to ready | Prompt | Generation | Other HTTP | Outside HTTP | Mean input / output tokens |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Continuous | 32 | 4.407 | 2.296 | 0.143 | 0.927 | 0.595 | 0.444 | 347 / 53 |
| Strict | 39 | 4.043 | 2.323 | 0.141 | 0.954 | 0.607 | 0.020 | 325 / 53 |

Time from the server’s `starting llama-server` event to its first `llama-server started` includes process startup and loading. Subtract that span and the runner's prompt and generation timings from the successful `/api/generate` POST duration for other HTTP work. Subtract the POST duration from dispatch to consumption for game and transport overhead. This residual includes polling and the two local checks. The figures cannot isolate disk reads, device transfer or unloading.

### Separate local timing capture

A temporary editor build added numeric timing probes in [Council](../Source/Genisis/Council.cpp) and [Local](../Source/Genisis/Local.cpp) for the two local policies. The continuous diagnostic advanced 180 s and the strict diagnostic 17 s, with peak pending ages 11.007 and 24.513 s. Sampling overhead and new stochastic choices can change the outcome. These captures supply attribution only.

| Policy | Fully observed calls | Wait before dispatch | Load | Prompt | Generation | Other server | Client | Dispatch to consumption | Total wait |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Continuous | 33 | 3.788 | 2.891 | 0.143 | 0.941 | 0.003 | 0.415 | 4.394 | 8.182 |
| Strict | 39 | 4.666 | 2.907 | 0.141 | 0.932 | 0.003 | 0.020 | 4.004 | 8.670 |

Means in wall seconds. **Load includes startup.** Ollama attributed about 73% of generation endpoint time to loading. The runner startup interval averaged 2.303 s in each mode. The rest of reported load includes unseparated setup. In continuous, the mean client cost included 0.398 s from the parsed HTTP response until the game collected it. Strict collected it in 0.004 s.

- **Continuous** admitted 141 waits, sent 34 calls, consumed 33 replies and applied 21. Of 124 errors, 112 expired before dispatch and 12 replies were stale or infeasible. All 15 waits first observed at or above eight seconds while still pending were already active. One choice spent 7.005 s awaiting dispatch and 4.999 s in service. The route samples age before the following update consumes the reply, so the end-to-end span can exceed the reported maximum. Thirteen of 29 eligible adults had a choice applied (44.8%, below 90%).
- **Strict** admitted 39 waits and consumed and applied 40 replies, including one in flight at entry. All 15 eligible adults participated. Six choices arrived together 7.89 s into the sample. The last spent **19.772 s** behind five calls, **0.783 s** between them and **3.967 s** on its own request. World time stayed fixed across the batch. Eleven of 19 pending choices reaching eight seconds were still awaiting dispatch.
- **Handoffs** between adjacent fully observed calls took 1.000–1.006 s in continuous. In 27 of 32 pairs the next actor had already entered the queue at consumption, totalling 27.007 idle seconds. In strict the analogous 23 of 38 gaps took 0.150–0.158 s each, totalling 3.599 s. [Council](../Source/Genisis/Council.cpp) sets a 150 ms delay after a normal local reply and admits work only on a running advance. [StormView](../Source/Genisis/StormView.cpp) retries a blocked second each frame. Once time advances at 1× the next opportunity ordinarily comes a second later. A queued choice can still require revalidation or lose priority.

### Reproduction and limits

1. Follow the [population procedure](../docs/validation.md#measuring-a-settlement) with the same model on a fresh isolated cloud-disabled server. Keep default server stdout and stderr separately. Run `./Tools/Route.ps1 population -Label Waits200`, then `python -B Tools/Report.py Waits200/offline Waits200/continuous Waits200/strict`. Keep the CSV, metadata, logs, board readings and replay private. Run `./Intermediate/Replay.exe` on each tape after the full source checks.
2. Rebuild separately for diagnostics. In `Council::advance` record monotonic time for queue entry, dispatch, expiry, consumption and acceptance. Join by slot and queue timestamp up to dispatch, then by request serial. Track controlled decision boundaries before reservation and deferral, including those open at sample entry. Count the union of eligible slots over the sample. Use the same first/last counter slices for accepted participants. In `Council::invoke` record only numeric durations and token counts on loopback. Keep prompts, replies, identities and private context out of the trace.
3. Repeat with `./Tools/Route.ps1 population -Label Probe200 -Policy continuous,strict`. Align events to changes in the capture counters within a frame. For the timing means select call ordinals strictly above the initial call count through the final completion count, inclusive (12–44 and 15–53 respectively). Divide response `load_duration`, `prompt_eval_duration`, `eval_duration` and `total_duration` by 10⁹. Other server time is total less the three named components. Client time is dispatch to consumption less total. Check each prompt and generation count against the runner and their sum against replay usage. Restore both files byte for byte and rebuild.

Investigate the zero-fatigue rest cycle in [#202](https://github.com/DanielssonThomas/Genisis/issues/202) and measure continuous handoffs separately in [#203](https://github.com/DanielssonThomas/Genisis/issues/203). The 27 gaps above include 22.957 s beyond the normal spacing. That is a bound for those gaps, with no guaranteed saving. Preserve all legal choices, validation, strict waits and per-call unload. Repeat the same comparison after each reviewed change. Strict generation alone consumed 37.20 s across 39 complete calls on the clean build. [Resident isolation](Inference.md) remains unresolved. Full token budgets, input timing, system headroom and repeatability remain open.

## Discarded continuous replies at 30 adults • #210

These are the existing 1× continuous recordings from [#200](https://github.com/DanielssonThomas/Genisis/issues/200) and [#206](https://github.com/DanielssonThomas/Genisis/issues/206). Counter deltas span 179.9955 and 180.000752 wall seconds after warm-up.

| Capture | Calls | Completed | Applied | Stale or infeasible | Queue expiries | Applied calls / time | Rejected calls / time |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Waits200 · `353b3a6` | 33 | 33 | 14 | 19 | 100 | 14 / 60.999 s | 18 / 80.010 s |
| Window206A · `b424370` | 26 | 26 | 12 | 14 | 114 | 12 / 72.004 s | 13 / 78.013 s |

Warm-up left 12 calls, 11 completions and four applications on the counters in #200 and 8, 7 and 2 in #206. In each sample the first completion was a rejection dispatched before entry. One call remained open at exit. Exclude both from timing. The failure counter rose by 119 and 128. [Council](../Source/Genisis/Council.cpp) also counts queue expiry. In #200 and #206 respectively, seven and nine accepted replies shared a frame with a failure. The sums include transport and polling from dispatch through consumption. They give no estimate of recoverable time.

**The reconstructed actor observation changed on all 31 fully timed rejections.** Across all 57 intervals the actors were still waiting at valid decision boundaries. On all 26 applications the observation matched and the recorded pair was available at both ends. In these non-fireside runs, continuous local decisions pass the dispatch snapshot to [commit](../Source/Genisis/Choices.inl). This check fails before the action and target lookup when the full options string differs.

| Change among rejected requests | #200 calls / seconds | #206 calls / seconds |
| --- | ---: | ---: |
| Identical ordered menu, changed actor information | 4 / 18.006 | 4 / 24.005 |
| Additions only, all original pairs retained | 3 / 15.004 | 2 / 12.001 |
| At least one pair removed, including replacements | 11 / 47.000 | 7 / 42.007 |

In the eight identical menus the actor's brief changed five times. In the other three the printed need flags, inventory or work changed. Compare the ordinary branch of `options` before its list of allowed pairs, including the brief and all four need flags. The fireside view and its need scores were absent. The [local decoder](../Source/Genisis/Local.cpp) checks the actor, serial and offered pair. For 13 rejections all original pairs survived. The tape records rejected usage without the chosen action. **Zero to 18** could have lost their selected pair. The two replies carried into the samples lack an observed dispatch.

### Reproduce offline

1. Export each metadata revision with `git archive`, compile [Replay.cpp](../Tools/Replay.cpp) and check the continuous tape. Both matched at second 402. Join consecutive log serials 2–45 and 2–34 to usage records (`T`) in order, matching the actor on each immediately following commit (`C`) and the world second on each rejection. Record the first frame of each dispatch and completion increment. Subtract the dispatch timestamp from the completion timestamp for the same call number. Both counters rose one at a time on a separate frame under 10 ms.
2. In disposable copies of [Replay](../Source/Genisis/Storage/Replay.h), inspect the actor identified by token usage at the dispatch step (`S`) before stepping and at `T` before applying the reply. The simulation second at either event equals the sampled world second minus one. Confirm a single step and the waiting actor at dispatch and match the tape time at completion. Approximate Council's admission observation by calling `observe` when a waiting bit rises. Deferral or expiry followed by readmission can hide an arrival. Observed rises left options unchanged. Compare `options` byte for byte and `menu` by action and target. Both final checkpoints still matched. Keep only aggregate numbers.
3. On isolated copies at each of the 57 completions, a feasible control passed with fresh options and failed with different options. The same validator rejected an invalid actor index, a member below adult age and a target missing from the current menu. All 26 removed pairs also failed against fresh options. These controls test rejection paths without applying any hypothetical reply to the replay.

Investigate whether less time in service reduces changes before consumption in a matched continuous run. Retain the full authorized observation, every legal choice, exact freshness and live validation, strict waits and all growth gates. The 30-adult wait failures still stand.

## Offline hydration at 30 adults • #178

On `e9d263f`, two early supply trips lost time against fixed obstacles. A legal step around a wall could reverse the previous step. The traveller kept moving, so the crowd counter never requested a detour. The urgent route search eventually found a way out. By then neither traveller could reach the spring before collapse.

| Seed and traveller | Delayed trip | Collapse at world second | Rescue countdown started | Death by thirst |
| --- | --- | ---: | ---: | --- |
| 44, Kit #25 | Water, 38.66 m from the spring at 1190 s and a best distance of 38.64 m by 1246 s | 1300, 5.25 m short | 1318 | 1336 s, call 1615 |
| 473, Leo #17 | Food, 5.51 m from the berries at 1633 s and still over 5.50 m away at 1677 s. Ate at 1692 s before heading to water. | 1733, 6.41 m short | 1751 | 1769 s, call 2013 |

Both had empty water packs and no household partner. The spring held 36 units at each collapse. Each resident spent 18 seconds collapsed and another 18 awaiting rescue. Thirst stayed above 1.18 throughout. Replaying the original version 7 recordings reproduced both losses exactly.

[HydrationTest](../Tools/HydrationTest.cpp) resumes both original approaches, then compares ordinary offline steps, saved continuations and version 8 recordings. Each traveller reached the spring and drank once before the original failing call. Both fresh 30-adult openings also retained all residents through those calls.

The unchanged `./Tools/Release/Population.ps1 -Calls 86400` verified 54 windows per combination, including forward replay and save reload. All four passed. The worst window p95 and longest single step were 141.8 / 1,381.5 µs and 148.7 / 1,573.4 µs for eight adults on seeds 44 and 473 respectively. At 30 adults the figures were 594.6 / 11,021.5 µs and 615.2 / 6,592.9 µs. The cap remains 30. The rendered offline, continuous and strict gates below still apply.

## Local recovery information • #202

The strict run failed the speed gate. In the first [#202 comparison](https://github.com/DanielssonThomas/Genisis/issues/202#issuecomment-8188072068) at `e7db9ea`, the prompt still said “Rest now:” among the choices. The subsequent revision places “Rest conditions:” beside the actor’s needs, before the choices. These measurements cover the earlier wording only.

`Recovery202` used 30 adults at 1× with one 180 s wall sample per policy. Both local runs used `qwen3-vl:4b-instruct` Q4_K_M. Each of the six recordings replayed exactly. The last columns give the final world second including warmup.

| Policy | World seconds advanced | Speed | Applied / decoded | Distinct actors with applied replies | Oldest sampled wait (s) | Waits200 replay | Recovery202 replay |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Offline | 180 | 1.000× | 0 / 0 | — | 0 | 402 | 402 |
| Continuous | 180 | 1.000× | 10 / 22 | 10 | 15.00 | 402 | 402 |
| Strict | 13 | 0.072× | 31 / 31 | 10 | 22.87 | 182 | 179 |

Continuous recorded 130 scheduling or validation failures. Ten different actors each chose rest once with fatigue remaining. Strict dispatched 30 requests and completed one more that was already in flight at entry. Of 28 rests, 11 began without fatigue or a need for warmth, 12 met an immediate interruption and five had fatigue remaining. In 21 cases the same actor’s previous accepted choice in the sample was also rest. The 27 rest requests fully inside the sample occupied 148.28 wall seconds. Neither policy applied a decline.

Both sampled waits exceeded eight seconds. The pre-[#206](https://github.com/DanielssonThomas/Genisis/issues/206) capture reused the age from the last running update and omitted the eligible population. The true peak between updates and the share of eligible actors who participated remain unknown. One trial per policy cannot establish an effect on behavior or support population growth.

## Opening construction surveys • #160

The first settlement plans concentrate many [lot surveys](../Source/Genisis/Construction/Sites.inl) into one step. At 30 adults on `2fca5ce`, all four isolated short runs missed once on seed 44 (18.63–21.01 ms maxima). On `5fc5d62` the same workload missed once in twelve runs. Each survey was testing the observer's view of the same neighbouring sites again for every candidate. The revised survey gathers visible neighbours once in roster order. Each new survey checks again, so later builders see earlier claims.

Run `./Tools/Release/Population.ps1 -Quick` on an idle host. For each side of the change at `5fc5d62`, the first run compiled the unchanged MSVC x64 optimized probe. Eleven further launches used `./Intermediate/Population.exe 512 <fresh.csv>` in sequence with no concurrent builds, editor or inference runs. Each row covers twelve windows. The maximum range shows the fastest and slowest of the twelve window maxima.

| Adults | Seed | Worst p95 µs before → after | Maximum range µs before → after | Steps ≥ 16,667 µs before → after |
| ---: | ---: | ---: | ---: | ---: |
| 8 | 44 | 174.9 → 161.0 | 1,758.7–3,479.2 → 1,414.6–2,140.7 | 0 → 0 |
| 8 | 473 | 166.6 → 134.8 | 1,957.7–2,602.1 → 1,614.3–2,254.0 | 0 → 0 |
| 30 | 44 | 538.7 → 440.9 | 9,881.1–19,269.6 → 6,056.5–8,869.5 | 1 → 0 |
| 30 | 473 | 473.5 → 429.4 | 6,002.8–10,670.2 → 4,167.4–7,394.4 | 0 → 0 |

Separate temporary builds recorded one-based step numbers, steady-clock spans and Windows thread cycles. In three profiles per version the opening work repeated at world second zero. The table gives medians. Visibility time is included in survey time. Instrumentation adds overhead. The ordinary CSV identifies a window, so the precise cause of the 19.27 ms wall-clock sample remains uncertain.

| Seed at 30 | Call | Surveys | Neighbour sight checks before → after | Sight ms before → after | Survey ms before → after | Whole step million thread cycles before → after |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 44 | 42 | 19 | 8,394 → 163 | 4.81 → 0.093 | 11.58 → 6.26 | 41.0 → 23.7 |
| 473 | 45 | 16 | 4,293 → 120 | 3.90 → 0.062 | 10.04 → 4.32 | 36.4 → 16.0 |

The repeatable thread work fell on both seeds. Wall time also varied independently. On `2fca5ce` one instrumented seed 44 call 43 took 5.91 ms for 4.7 million cycles with zero surveys, immediately after call 42 took 23.27 ms for 70.9 million. Scheduling and CPU frequency were uncontrolled.

All short runs passed roster, clock, forward replay and save round-trip checks. A separate offline comparison concatenated length-prefixed snapshots at settlement and after every call for each roster and seed. All four SHA-256 pairs matched across 2,052 states. `./Tools/Check.ps1` passed before and after, including historical replay, migration and invalid-save checks. The short diagnostic passed after the change. Growth stays blocked pending the full 86,400-call probe and all three rendered policies under the gates below.

## First growth decision • #45

**Stop at 30 adults.** No roster passed the combined growth requirements. The highest portable pass was 30. The first rendered failure was continuous at 30, where the oldest pending decision exceeded 8 seconds. Strict also failed queue age and world speed. The player limit remains 30. No growth trial from 40 through 100 ran. One full sample per policy sufficed to rule out promotion. Three passing repetitions per policy are required to advance.

### Portable results

Run `./Tools/Release/Population.ps1 -Calls 86400` on an idle machine. `Intermediate/Population-86400.csv` records 54 windows of 1,600 calls for each row below. Every window advanced time, retained its residents, reproduced the forward simulation and restored a byte-identical save. The table shows the largest window p95 and the single slowest step. No step reached 16,667 µs. Snapshot and restore columns give the median and maximum of 54 in-memory measurements each. They exclude step timing, comparison, file I/O and editor loading.

| Adults | Seed | World s advanced | Minimum s per window | Worst p95 / max step µs | Peak save bytes | Snapshot median / max ms | Restore median / max ms |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 8 | 44 | 85,861 | 1,529 | 160.6 / 1,759.5 | 146,586 | 2.88 / 4.33 | 16.11 / 23.77 |
| 8 | 473 | 85,344 | 1,539 | 226.2 / 2,017.8 | 160,011 | 3.00 / 6.01 | 16.39 / 31.84 |
| 30 | 44 | 82,167 | 1,281 | 702.1 / 9,997.5 | 307,271 | 7.06 / 10.45 | 20.09 / 22.84 |
| 30 | 473 | 82,524 | 1,380 | 696.6 / 6,105.7 | 302,181 | 6.81 / 9.83 | 19.83 / 29.33 |

The [admission fixture](../Tools/Release/RosterTest.cpp) round-tripped a 30-adult save, joined a real 31st resident through the fixture API and verified that the internal reader round-tripped the larger save. The public reader rejected it and preserved the active snapshot byte for byte. The original save reloaded and advanced identically to that active world. The public replay reader also rejected an oversized tape without changing its destination. The internal reader replayed the same tape exactly. Constructor probes above 30 checked clamping only.

### Rendered results at 30 adults

Capture label `Tier45` on 28 December 2026. Fresh Development editor and portable measurements at `43df0a7` (same tree as `cd11c16`, game from `363da75`). Use the [route and report commands](../docs/validation.md#measuring-a-settlement) with the three policy names under that label. Windows 10.0.26300, UE 5.7, Core i7-14700K, 32,451 MiB visible RAM, GeForce RTX 4070 SUPER 12,282 MiB, driver 610.88. Local runs used Ollama 0.40.5, cloud disabled, one loopback worker, `qwen3-vl:4b-instruct` digest prefix `ee4b975b58c1`, Q4_K_M, 8,192 context.

| Policy at 1× | Wall s | World s | Speed × | FPS | Frame p50 / p95 / p99 ms | Worst ms | Sim p95 ms | GPU p95 ms | RSS / board peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Offline | 180.003 | 180 | 0.99998 | 238.82 | 4.06 / 5.70 / 6.45 | 30.80 | 0.0028 | 5.22 | 2,753 / 4,514 |
| Continuous | 180.003 | 180 | 0.99998 | 119.53 | 8.55 / 9.00 / 9.72 | 45.42 | 0.0054 | 8.13 | 2,672 / 9,753 |
| Strict | 180.004 | 17 | 0.09444 | 119.13 | 8.58 / 9.02 / 10.92 | 40.52 | 0.0164 | 8.47 | 2,616 / 9,562 |

All three met frame and simulation budgets with zero hitches. Minimum sampled board reserve was 2,529 MiB. The companion `Saved/M4/Tier45-RAM.csv` recorded 732 system samples across the launches, with at least 6,481 MiB available. Both sampled reserves cleared the budgets.

| Policy | Arrivals | Queue peak | Age peak s | Requests | Decoded | Applied | All decisions | Errors | Requests / s | Applied / s | Participants / roster | Accepted p95 s | Launch tokens |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Offline | 0 | 0 | 0 | 0 | 0 | 0 | 403 | 0 | 0 | 0 | NA | NA | NA |
| Continuous | 133 | 12 | 11.996 | 31 | 31 | 13 | 154 | 118 | 0.172 | 0.072 | 9 / 30 | 5.00 | 14,964 |
| Strict | 39 | 5 | 29.299 | 39 | 39 | 39 | 39 | 0 | 0.217 | 0.217 | 16 / 30 | 4.92 | 18,270 |

- **Continuous** advanced at the requested rate while pending work exceeded the age limit. The sample log recorded 18 stale or infeasible decisions. The error counter includes queue expiry and other failures. Rules can take over while local work waits. The accepted latency excludes time awaiting dispatch.
- **Strict** held the clock while choices were pending. The queue was nonempty for approximately 163.13 wall seconds, summing each frame interval whose starting sample had a positive queue and one second of simulation backlog. The oldest pending choice exceeded 8 seconds even as other replies arrived. The longest observed pending interval without a decoded reply was 5.10 seconds. Queue age measures the wait of an individual choice, including time across replies to other actors.
- Both local tapes contained usage for every decoded reply including warmup, 40 continuous and 52 strict. Each launch ended with one more request than decoded reply. Full token budgets, distinct eligible actor coverage, duplicate pending identities and timed pause, follow, inspector and resume responses remain unverified. Separate offline editor checks exercised disk reloads without measuring their duration.

The full portable suite including historical migration passed. All three live recordings replayed exactly through world seconds 402, 402 and 183 in policy order. The decision applies to this 1× configuration. Keep growth blocked pending a passing 30-adult recheck.

## 30-adult reference • 28 December 2026

One full trial per policy on fresh GenisisEditor Development from `21b5467` with the reporting changes in this branch. Windows 10.0.26300, UE 5.7, Core i7-14700K, 32,451 MiB visible RAM, GeForce RTX 4070 SUPER 12,282 MiB, driver 610.88, D3D12. Both local launches used Ollama 0.40.5, cloud disabled on 127.0.0.1, installed `qwen3-vl:4b-instruct` digest `ee4b975b58c1` (prefix), Q4_K_M, 8,192 context, one worker. Local inference limits rendering to 120 FPS. Offline rendering ran uncapped.

| Policy at 1× | Wall s | World s | Speed × | FPS | Frame p50 / p95 / p99 ms | Worst ms | Sim p95 ms | GPU p95 ms | RSS / board peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Offline | 180.002 | 180 | 1.000 | 238.00 | 4.15 / 5.64 / 6.31 | 39.89 | 0.003 | 5.16 | 2,782 / 3,278 |
| Continuous | 179.998 | 25 | 0.139 | 119.50 | 8.36 / 9.34 / 9.98 | 41.72 | 0.018 | 8.29 | 2,620 / 8,519 |
| Strict | 180.000 | 13 | 0.072 | 119.13 | 8.40 / 9.47 / 11.09 | 42.67 | 0.017 | 8.67 | 2,612 / 8,626 |

| Policy | Arrivals | Queue peak | Requests | Decoded | Applied | All decisions | Errors | Requests / wall s | Applied / wall s | Participants / roster | Accepted p95 s | Launch tokens |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Offline | 0 | 0 | 0 | 0 | 0 | 403 | 0 | 0 | 0 | NA | NA | NA |
| Continuous | 39 | 13 | 38 | 38 | 36 | 38 | 2 | 0.211 | 0.200 | 23 / 30 | 4.63 | 17,556 |
| Strict | 36 | 5 | 35 | 35 | 35 | 35 | 0 | 0.194 | 0.194 | 13 / 30 | 5.80 | 15,980 |

Both local trials **failed** the 1× speed target. All three met the sampled frame, simulation and board targets with zero hitches. Both local tapes contained usage for every decoded reply through exit, 50 and 47 respectively, with one more dispatch than completion in each launch. Latency omits queueing. Queue age, eligible actor denominator, system RAM headroom, input responsiveness and repeatability remain **unverified**. The first growth probe is **blocked**.

The initial offline trial completed but the legacy packaged guard rejected Medium's `r.ShadowQuality=3`. The source route explicitly applies quality level 1, which resolves to that CVar on this engine. The rerun verified the editor setting while retaining the historical package check. Local discovery used a foreground loopback server and it exited before the repeated offline capture. To reproduce the recorded labels, use the [population commands](../docs/validation.md#measuring-a-settlement) with `-Label M6Local -Policy continuous,strict` and `-Label M6Rules -Policy offline` in separate captures. Report `M6Rules/offline M6Local/continuous M6Local/strict`.

The offline, continuous and strict tapes all reproduced byte-identical final states in `Intermediate/Replay.exe` at world seconds 402, 198 and 179 respectively. Full `./Tools/Check.ps1 -Replay Saved/Routes/M6Local/strict.replay` passed including the portable save and migration suite.

## Offline hitch at 30 adults • #201

**The original run failed the zero-hitch gate.** Neither repeat reproduced the stall. On 29 December 2026 all three used `353b3a6` and the same hardware, driver and [capture settings](#capture-contract). After `./Tools/Check.ps1` and a fresh Development editor build, run `./Tools/Route.ps1 population -Policy offline -Label Hitch201A`, then repeat with `Hitch201B`. Use [Report.py](../Tools/Report.py) on each label’s `offline` capture and `./Intermediate/Replay.exe` on its recording.

| 1× offline | Wall s | Frames | FPS | Frame p95 / p99 / max ms | >100 ms | World s | Speed × | RSS / board peak MiB | Requests | Exact replay end |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Waits200 | 180.00184 | 42,135 | 234.08 | 5.82 / 6.93 / 188.42 | 1 | 222–402 | 0.99999 | 2,746 / 5,486 | 0 | 402 |
| Hitch201A | 179.99910 | 46,026 | 255.70 | 5.05 / 5.55 / 24.49 | 0 | 222–402 | 1.00001 | 2,774 / 5,105 | 0 | 402 |
| Hitch201B | 180.00095 | 45,967 | 255.37 | 5.04 / 5.53 / 26.09 | 0 | 223–403 | 0.99999 | 2,791 / 4,599 | 0 | 403 |

In `Waits200/offline.csv` line 977, the first camera leg crossed world second 226 → 227 between 4.324714 and 4.513137 wall seconds. The 188.4228 ms frame includes a 0.1709 ms game-thread simulation sample covering scheduling and any snapshot copy. The route lacks separate worker and rendering CPU timings. The GPU reading was 3.3982 ms. These counters can overlap, so subtracting both cannot measure idle time. The adjacent frames took 5.7620 and 3.6098 ms. The log recorded no event in the gap.

All three recordings share the opening snapshot and first 93 step records through world second 257. Each 226 → 227 step added 19 steering requests and seven decisions. In A and B the matching frame took 3.86 and 2.78 ms, with simulation at 0.096 and 0.099 ms and GPU at 3.34 and 3.35 ms. The longest frames across world seconds 226–228 were 188.42, 16.46 and 17.17 ms in trial order. The same wall interval as the hitch peaked at 4.50 and 4.64 ms in the repeats. Each tape matched its own final snapshot.

The other original frames above 33.3 ms ended at 60.071 and 60.121 s (37.11 and 49.28 ms), 120.096 s (36.22 ms) and 138.054 s (69.88 ms). Across those four rows simulation peaked at 0.0101 ms and GPU at 3.49 ms. Both repeats slowed around 60 and 120 s, with peaks of 24.49 / 18.22 ms in A and 26.09 / 18.00 ms in B. Both stayed below 5 ms from 137.95 to 138.10 s.

The cause remains unknown. The route lacks per-thread waits, presentation timing and available system RAM. If the hitch recurs, capture a separate diagnostic Unreal Insights trace with CPU, task, frame and GPU timing and correlate the blocked interval with thread scheduling and presentation before changing code. Keep the failed sample and the 30-adult cap.

## Offline stalls at 30 adults • #213

**Keep the cap at 30.** The 29 December 2026 control missed the zero-hitch and 99% speed gates. It advanced 174 seconds at 0.96668× and recorded 15 frames above 100 ms across all five camera legs. Five exceeded one second and five crossed a world step. Two met both conditions. The separate traced diagnostic E recorded one 105.7729 ms frame with unchanged world counters. Neither run establishes a cause. Instrumented runs cannot qualify growth. Offline parity and strict waits still apply.

### Matched route and exact replay

Control A and diagnostic E used the [capture contract](#capture-contract) at `ab7a1c17ea7a84f6c0d72c892768c50e507c6760`. Both tapes have the same opening replay line (seed 731, world 165). Both logs confirm 30 adults, 1920 × 1080, 100% scale, shadows 3, VSync off and 1×. Both used isolated offscreen UE 5.7 Development profiles, offline lock, 60 s warmup and all five legs over 180 s. Warmup ended at different world seconds. The i7-14700K and RTX 4070 SUPER (610.88) ran all seven completed profiles with zero provider arrivals, requests, completions or validations. Replay matched each tape’s own final state. Replay checks state only.

[Report.py](../Tools/Report.py) returned PROFILE throughout. The first draw establishes the baseline. Control A recorded 34,508 draws ending at 180.000281 s and E recorded 39,566 ending at 180.002920 s. All intervals are retained.

| Route label / source | Wall s | Intervals | FPS | Frame p95 / p99 / max ms | >100 ms | World s | Replay MATCH t / decisions |
|---|---:|---:|---:|---:|---:|---:|---:|
| Waits200 · `353b3a6` | 180.00184 | 42,135 | 234.08 | 5.8244 / 6.9298 / 188.4228 | 1 | 222–402 | 402 / 1,090 |
| Hitch201A · `353b3a6` | 179.99910 | 46,026 | 255.70 | 5.0487 / 5.5468 / 24.4897 | 0 | 222–402 | 402 / 1,090 |
| Hitch201B · `353b3a6` | 180.00095 | 45,967 | 255.37 | 5.0397 / 5.5348 / 26.0918 | 0 | 223–403 | 403 / 1,093 |
| At206_6eb64b5 · `6eb64b5` | 180.00168 | 40,451 | 224.73 | 6.3120 / 7.3640 / 179.9463 | 2 | 222–402 | 402 / 1,090 |
| Offline213ControlA · `ab7a1c1` | 179.99739 | 34,507 | 191.71 | 7.6583 / 11.4092 / 2,340.5662 | 15 | 206–380 | 380 / 1,067 |
| Offline213DiagnosticB · `ab7a1c1` | 179.99870 | 40,511 | 225.06 | 6.3214 / 7.2797 / 82.9625 | 0 | 222–402 | 402 / 1,090 |
| Offline213DiagnosticE · `ab7a1c1` | 179.99939 | 39,565 | 219.81 | 6.5455 / 7.6526 / 105.7729 | 1 | 221–401 | 401 / 1,088 |

### Historical failures and diagnostic E

CSV lines include the header. Each row ends a draw interval. The opening camera uses leg 0 and the inspector uses leg 3. Each group stays on one leg. Paths count steering requests and decisions are cumulative. Simulation and GPU samples can overlap the draw interval and each other.

| Tape | Line | Leg | Wall s | Frame ms | World s | Paths | Decisions | Simulation ms | GPU ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Waits200 | 976 | 0 | 4.324714 | 5.7620 | 226 | 5827 | 710 | 0.00170 | 3.2830 |
| Waits200 | **977** | 0 | 4.513137 | **188.4228** | 227 | 5846 | 717 | 0.17090 | 3.3982 |
| Waits200 | 978 | 0 | 4.516747 | 3.6098 | 227 | 5846 | 717 | 0.00290 | 3.2771 |
| At206_6eb64b5 | 7972 | 0 | 34.070640 | 4.7916 | 257 | 6379 | 846 | 0.00240 | 3.5600 |
| At206_6eb64b5 | **7973** | 0 | 34.231344 | **160.7039** | 257 | 6379 | 846 | 0.01310 | 3.5600 |
| At206_6eb64b5 | 7974 | 0 | 34.239643 | 8.2989 | 257 | 6379 | 846 | 0.00340 | 8.6794 |
| At206_6eb64b5 | 31621 | 3 | 135.100111 | 8.8615 | 358 | 7957 | 1025 | 0.00410 | 5.5900 |
| At206_6eb64b5 | **31622** | 3 | 135.280058 | **179.9463** | 358 | 7957 | 1025 | 0.01280 | 7.8855 |
| At206_6eb64b5 | 31623 | 3 | 135.295120 | 15.0625 | 358 | 7957 | 1025 | 0.00410 | 12.1253 |
| E | 19743 | 2 | 88.563576 | 3.2860 | 310 | 7279 | 960 | 0.00240 | 3.8504 |
| E | **19744** | 2 | 88.669349 | **105.7729** | 310 | 7279 | 960 | 0.01290 | 6.3723 |
| E | 19745 | 2 | 88.676343 | 6.9945 | 310 | 7279 | 960 | 0.00320 | 3.9851 |

Both #201 repeats stayed below 100 ms. For each historical stall the pairs below give the largest frame overlapping its original wall interval and, independently, the largest frame with the same consecutive world readings. Matching a stationary second includes all intervals starting and ending on that second.

| Repeat | 226→227 wall / world ms | 257→257 wall / world ms | 358→358 wall / world ms |
|---|---:|---:|---:|
| Hitch201A | 4.4972 / 3.8643 | 4.8866 / 5.1622 | 4.5444 / 4.5444 |
| Hitch201B | 4.6393 / 2.7837 | 5.1959 / 5.2585 | 4.5017 / 4.8131 |
| Control A | 688.6807 / 4.1253 | 6.3332 / 8.3908 | 16.2842 / 17.3927 |
| Diagnostic B | 6.1818 / 4.4742 | 6.7087 / 8.0864 | 5.9958 / 8.5544 |
| Diagnostic E | 6.0667 / 3.2471 | 6.3114 / 63.0601 | 6.7780 / 7.1151 |

### Uninstrumented control

The first stall overlapped the Waits200 interval but crossed 210→211. The control crossed 226→227 at 20.665551 s. Its peak interval on second 257 ended at 53.591454 s on leg 1 and on second 358 at 158.184006 s on leg 4. The longest draw followed 6.2235 ms and preceded 2.6712 ms. Report.py prints the preceding camera leg. Line 13634 crosses the 72 s boundary.

| CSV line | Wall end s | Leg before→after | World before→after | Frame ms | Simulation ms | GPU ms |
|---:|---:|---:|---:|---:|---:|---:|
| 917 | 4.780703 | 0→0 | 210→211 | 688.6807 | 0.0929 | 4.5546 |
| 6020 | 29.007966 | 0→0 | 235→235 | 294.8415 | 0.0099 | 4.3895 |
| 8610 | 44.629954 | 1→1 | 248→249 | 2340.5662 | 0.1064 | 4.4761 |
| 10140 | 53.158132 | 1→1 | 256→256 | 1191.7504 | 0.0154 | 3.5319 |
| 11990 | 62.763546 | 1→1 | 266→266 | 348.0733 | 0.0111 | 3.8045 |
| 12222 | 64.079056 | 1→1 | 267→267 | 167.6160 | 0.0118 | 3.4951 |
| 12261 | 64.775882 | 1→1 | 267→268 | 502.9236 | 0.1340 | 3.7090 |
| 13634 | 72.911482 | 1→2 | 274→275 | 1464.2186 | 0.1072 | 3.5974 |
| 15423 | 82.742633 | 2→2 | 284→284 | 1083.7791 | 0.0180 | 3.9223 |
| 18494 | 97.638786 | 2→2 | 299→299 | 138.9798 | 0.0029 | 4.6727 |
| 23323 | 121.093755 | 3→3 | 322→322 | 601.7740 | 0.0128 | 3.9046 |
| 23946 | 123.838158 | 3→3 | 325→325 | 110.5897 | 0.0030 | 4.4056 |
| 26475 | 136.301268 | 3→3 | 337→337 | 433.8445 | 0.0142 | 3.1764 |
| 28850 | 147.548175 | 4→4 | 348→349 | 151.3966 | 0.1936 | 6.0199 |
| 28898 | 149.478517 | 4→4 | 349→349 | 1609.0681 | 0.0243 | 4.2353 |

### Capture and trace limits

The protected `./Tools/Check.ps1` suite and fresh UE 5.7 Development editor build passed at the capture revision. Use the [capture procedure](../docs/validation.md#measuring-a-settlement) with isolated offline profiles, cloud disabled, no provider and fresh labels. The control used `./Tools/Route.ps1 population -Policy offline -Label Offline213ControlA` with the stock 420 s timeout. For each complete label set `$base` to its private route path ending in `/offline`, run `python -B Tools/Report.py $base` and `./Intermediate/Replay.exe "$base.replay"`. Retain the CSV, sidecar, log, board readings and tape. Inspect consecutive rows from line 3 onward for every interval strictly above 100 ms and preserve both neighbours and each run’s maximum.

- Diagnostic A stopped at the 768 MiB growth guard with 806,397,305 bytes retained and no complete profile.
- B completed with `-OfflineLock-OfflineLock` and missing trace flags. Its largest frame took 82.9625 ms at 104.861913 s on leg 2, world 327. Only the timing and replay are usable.
- C produced a profile directory and shader autogeneration files at launch with no editor log or measured route. Its exit cause remains unresolved.
- D stopped at preflight. Its launch plan lacked direct channel status.
- E first stopped before launch with 3,403 MiB free GPU memory against a 3,500 MiB minimum. The reserved run started with 3,723 MiB free and exited successfully without a recorded watchdog trip.

For E, retain the control arguments with fresh paths under `Offline213DiagnosticE`. Append the following to the editor command in one invocation. Replace each `DIR` with a fresh private absolute directory without spaces. Require 16 GiB free disk at startup and 15 GiB during capture. Stop at 160 MiB per file or 480 MiB total. Reject any trace reaching 176 MiB or aggregate reaching 512 MiB.

```text
-NoTraceServer -trace=cpu,frame -tracetailmb=96 -traceautostart=false -ExecCmds="Trace.Status,CsvProfile FRAMES=31250" -csvExecCmds="15000:Trace.SnapshotFile DIR/Offline213DiagnosticE15000.utrace,23000:Trace.SnapshotFile DIR/Offline213DiagnosticE23000.utrace,31000:Trace.SnapshotFile DIR/Offline213DiagnosticE31000.utrace"
```

Startup reported a disconnected writer, Frame and Cpu enabled and 96.76 MiB trace memory. CSV profiler frames 15,000, 23,000 and 31,000 wrote 100,946,794, 100,946,519 and 100,946,451 bytes respectively. Each write logged 57 ms. CSV profiler indices and measured draw lines use different origins. Snapshot work can perturb timing. Keep all traces private.

The editor reported 4,308.82 MB free physical RAM at control startup and 9,257.64 MB at E startup. Peak sampled process RSS / board use in MiB was 2,699 / 6,786 in the control, 2,761 / 7,697 in B and 2,821 / 9,824 in E. E’s three adjacent readings each showed 2,795 MiB RSS. These samples cannot establish continuous available RAM or paging at the stall.

### Where the snapshots overlap the route

**E’s only stall falls after the last snapshot.** The final retained `CampStep` started at trace second 147.638802, about 80.777 s into measurement. Line 19744 spans 88.563576–88.669349 s. Its neighbours and unchanged world, path and decision counts appear above. Neither the historical stalls nor the control had matching traces.

To reproduce the private Insights comparison, export all GameThread `CampStep` events in each snapshot by increasing start time. Compare their durations in ms against consecutive E `gamems` readings at every zero-based offset that fits the entire sequence. Exclude two events at each end from fitting and require at least four steps lasting ≥0.1 ms. On those steps require median absolute error ≤0.05 ms and a runner-up more than 0.05 ms worse. The 15,000 tail spans warmup and measurement (41.754573–74.794770 trace s). Its best two errors were 0.1381 and 0.1385 ms. Leave that partial overlap unresolved.

For each unique fit, subtract step start from measured draw time and take the median over all fitted positions including short steps. Exclude one further event at each edge when selecting the maximum so both draw endpoints are interior. CSV line numbers include the header.

| Trigger | Row offset | Best / next error ms | Median draw minus trace s | Interior lines | Peak line | Previous / peak / next draw ms | Step start spacing at peak ms |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 23,000 | 2,270 | 0.00030 / 0.11155 | −66.86188125 | 2275–9808 | 5625 | 4.4378 / 71.2724 / 8.5148 | 71.4779 |
| 31,000 | 10,351 | 0.00050 / 0.12320 | −66.861815 | 10356–17808 | 13223 | 38.8732 / 48.1745 / 5.4119 | 47.5600 |

Lines 9809–10355 lie between the interiors. Coverage before 2275 and after 17808 also remains unverified. For each peak, subtract the median offset from both draw timestamps and export CPU events with 30 ms padding on both sides. The private window exports cover 91.93405525–92.06532725 and 126.916306–127.024480 trace seconds. These scopes overlap across threads and nest within each other.

- **Line 5625 at 25.173446 s.** The 71.4809 ms game tick included 69.1280 ms in `GameThreadWaitForTask`. Render spent 67.7801 ms in `WaitForVisibilityTasks`. Background Worker #4 recorded 67.7341 ms in the occlusion query GPU wait inside `OcclusionCullPipe`, including 67.7295 ms in `SyncPoint_Wait`. RHI recorded 67.3061 ms in `WaitForTasks`.
- **Line 13223 at 60.132665 s.** The 47.6161 ms game tick included 43.6025 ms in `GameThreadWaitForTask`. Render recorded 45.4580 ms in `WaitForTasks` under `LaunchVisibilityTasks`. RHI recorded 44.5449 ms in `RHI_SubmitToGPU`, including 44.4949 ms in `DeleteRHIResources`. The preceding tick already included a 34.2987 ms game thread wait.

Both windows contain viewport drawing but no explicit Present or swap-chain timer. Neither shows when the image reached the display. CPU wait names alone cannot measure GPU execution, task dependencies or time descheduled. Dedicated GPU, task and scheduler channels were absent. The two shorter draws cannot explain the missed stall. Keep the 30-adult cap, offline parity and strict waits. The next diagnostic should trigger a bounded snapshot immediately after a draw exceeds 100 ms, retain the preceding draw and align both endpoints before correlating CPU waits with GPU completion, presentation and scheduler events. Require direct attribution before proposing a repair.

## Growth gates

The owner requires **all three policies** to sustain at least 60 FPS and 99% of requested world speed before raising the cap. Continuous achieved 13.9% and strict 7.2% of the requested rate. Both independently block growth. The additional test budgets below apply at **every** probe. The present route hardcodes 30. A larger run requires evidence of the exact accepted count, seed, route and same measurements from the expanded simulation before it can count.

| Stage in adults | Required sequence in adults | Prior evidence required |
| --- | --- | --- |
| M6 reference | 8 portable control, 30 rendered | Reproducible source baseline and identified gaps |
| First growth | 40, 60, 80, 100 | 30 passes |
| Second growth | 150, 250, 500, 750, 1,000 | 100 passes |
| Third growth | 1,500, 2,500, 5,000, 7,500, 10,000 | 1,000 passes |

1. Stop at the first rejection, truncation, crash, lost resident, failed deterministic checkpoint, divergent replay, corrupt restore or stalled offline clock. Recheck old saves and 30 before each stage. For both portable seeds 44 and 473 use 86,400 step calls per roster with 1,600-call windows and a final remainder. Require p95 ≤ 2,000 µs per step and no step ≥ 16,667 µs. Record snapshot bytes and world seconds advanced in every window.
2. In each rendered offline, continuous and strict trial require ≥ 60 FPS, p95 ≤ 16.7 ms and p99 ≤ 33.3 ms per frame, p95 simulation ≤ 2 ms, zero hitches and achieved speed ≥ 99% of requested. Require ≥ 1,536 MiB board reserve and ≥ 4,096 MiB available system RAM throughout. A process working set alone cannot establish system headroom. Check pause, follow, inspector and resume separately at that roster, each visible response within 100 ms of input.
3. Offline requires zero provider work. Continuous requires positive dispatch and acceptance rates, ≥ 90% of eligible adults with at least one accepted decision over 180 s, accepted p95 ≤ 12 wall seconds and oldest pending age ≤ 8 wall seconds throughout. Count eligibility once per distinct actor reaching a controlled decision boundary. Stop on any starvation beyond that queue bound, unrecovered provider loss or duplicate pending entry per actor. Require complete token accounting before claiming a token budget.
4. Strict is mandatory at every probe. Apply the same provider thresholds as continuous. Record progress, time spent waiting and participation separately. Stop strict testing at a stalled clock or 30 wall seconds without a reply while pending. Any missed speed target in any policy blocks the next probe.

Use the worst trial per metric. A measured breach **fails** the corresponding gate. Mark an invalid capture **invalid** and repeat it. Missing mandatory data **blocks** promotion. Stop before the next count until the current gate has fresh passing evidence. A single PROFILE row documents a sample and cannot grant support.
