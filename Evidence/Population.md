# M6 population comparison

The [route procedure](../README.md#measuring-a-settlement) exercises the 30-adult game. The [portable probes](../Tools/Release/Population.cpp) verify the constructor limit, deterministic stepping and reload. A request above the cap that produces 30 adults is **unsupported**. Only a rendered run with real provider traffic can supply model rates.

## Capture contract

Build the source revision under review. Use one fresh editor game process per policy on an otherwise idle machine. Keep hardware, model digest, driver, quality, provider order and speed fixed across repetitions. Start with offline rules, follow with continuous local choices and end with strict local waits. The engine selects the first eligible loopback GGUF. The harness requires cloud disabled, checks its ID and uses a separate route save slot. Restart with a fresh label on mismatch, launch error, incomplete output or a timeout after 420 wall seconds. Keep failed runs with their reason.

The [route](../Source/Genisis/Route.inl) starts seed 731 in woodland, takes rules to world second 165 and warms up at 1× for 60 wall seconds. Sample for 180 wall seconds over five equal camera legs including rain and the decision inspector. Use offscreen 1920 × 1080 Medium at 100%, VSync off. Repeat three times per policy at 1× for promotion. Record 5× and 25× separately for advertised faster speeds. Preserve the CSV, log, metadata, board samples and replay under the same name.

### Reading the report

- Each cumulative count is the last sample minus the first. Rates divide by the exact sampled wall interval in seconds. Speed divides advancing world seconds by that same interval. A dialogue or a strict wait can hold time. Count decisions even if the clock stalls. Exclude the zero first frame. Frame, game-thread simulation and GPU timings are milliseconds with nearest-rank tails. Hitches exceed 100 ms. Simulation and GPU measurements can overlap.
- RSS is peak game working set sampled about once per capture second. VRAM is peak NVIDIA device 0 used MiB, sampled approximately once a second throughout launch across all processes. Short spikes can escape sampling. Metadata includes visible system RAM in MiB, CPU, GPU name, driver, board capacity in MiB, OS version, Git revision, launch UTC and installed model identity.
- Arrivals count new waits. Requests count provider dispatches. Decoded counts completed replies with a positive actor ID. Applied counts model decisions committed after validation. Decisions includes the simulation's other choices. Errors count scheduling or validation failures. Replies can cross a sample boundary. Subtracting these columns does not measure fallbacks. Queue peak counts simultaneous waiting actors including active work. Backlog is accumulated simulation time in seconds.
- Participants count distinct actors with an accepted decision in the sample. Latency p95 is dispatch to application in wall seconds for those accepted replies, rounded by the game to hundredths. The report slices the ordered validation log by the initial and final validated counters and requires matching totals. Queue age, rejected response latency and unique actors offered work lack timestamps or IDs in the route. Missing counters appear as `NA`.
- Tokens sum combined prompt and generation usage from replay T records **including warmup**. A missing tape, no usage or an entry without a positive total yields `NA`. The replay lacks wall timestamps, token splits and in-flight work at exit. Keep this count separate from the sampled rates. Offline dispatch and acceptance counts are observable zeros. An idle local run or an offline run with provider traffic is invalid.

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

The initial offline trial completed but the legacy packaged guard rejected Medium's `r.ShadowQuality=3`. The source route explicitly applies quality level 1, which resolves to that CVar on this engine. The rerun verified the editor setting while retaining the historical package check. Local discovery used a foreground loopback server and it exited before the repeated offline capture. To reproduce the recorded labels, use the [README commands](../README.md#measuring-a-settlement) with `-Label M6Local -Policy continuous,strict` and `-Label M6Rules -Policy offline` in separate captures. Report `M6Rules/offline M6Local/continuous M6Local/strict`.

The offline, continuous and strict tapes all reproduced byte-identical final states in `Intermediate/Replay.exe` at world seconds 402, 198 and 179 respectively. Full `./Tools/Check.ps1 -Replay Saved/Routes/M6Local/strict.replay` passed including the portable save and migration suite.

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
