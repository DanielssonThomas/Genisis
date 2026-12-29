# Genisis • Milestone 4

**The twelve continuous runs met the performance budgets. The local model cannot cover all 30 settlers' requests.** At 5× it supplied 216 of 1,233 decisions. Use continuous mode for uninterrupted play. Strict mode is useful for observing individual choices.

Tested on 24 December 2026 using Win64 Development builds 5188339 for rules and cae0dce for the revised local trials, UE 5.7.4 CL 51494982, Windows 11 Home build 26300, Core i7-14700K, 32 GB RAM, GeForce RTX 4070 SUPER 12,282 MiB, driver 610.88 and D3D12. Native 1920 × 1080 windowed, Medium, 100% render scale, no dynamic resolution, VSync or frame generation. The game used its standard lighting and rain. Rules ran uncapped. Local inference used a 120 FPS ceiling to reserve time on the same GPU. An existing editor session remained open. Ollama 0.40.5 used the installed qwen3-vl:4b-instruct GGUF Q4_K_M model, 2,048 context, 96 output tokens, cloud disabled, one concurrent request. No model downloads.

## Continuous play

Each cell gives the median of three trials followed by the least favorable measurement. Different columns can have different worst trials. The [full per-run table](Runs.csv) includes maximum frame time, path requests, resident memory, decision rates, queue depth, backlog and achieved speed. See the [procedure](../docs/validation.md#packaged-matrix-and-profiles) for commands, sampling and route.

| Mode | Average FPS | p95 frame ms | p99 frame ms | p95 sim ms | Mean GPU ms | Peak game MiB | Peak device MiB |
|---|---:|---:|---:|---:|---:|---:|---:|
| Rules 1× | 296 / 277 | 4.40 / 4.91 | 5.01 / 5.38 | .0012 / .0013 | 3.06 / 3.24 | 1390 / 1393 | 4511 / 4558 |
| Rules 5× | 312 / 295 | 4.03 / 4.38 | 4.64 / 5.23 | .0057 / .0058 | 2.91 / 3.06 | 1396 / 1406 | 4633 / 4664 |
| Local 1× | 120 / 120 | 8.56 / 8.56 | 8.64 / 8.64 | .0012 / .0013 | 3.25 / 3.26 | 1375 / 1375 | 8250 / 8255 |
| Local 5× | 120 / 120 | 8.59 / 8.59 | 8.68 / 8.70 | .0064 / .0066 | 3.94 / 3.95 | 1375 / 1377 | 8206 / 8213 |

No measured frame exceeded 100 ms. The longest was 60.38 ms during rules 1× trial 1. The worst measured simulation frame was 0.3979 ms. Sampled device headroom was at least 4,027 MiB. All trials achieved the requested speed to two decimal places. The largest observed accumulator was one simulated second. The camera route uses wall time, so participation can alter what is built in each shot.

| Continuous local | Median requests arriving/s | Median decoded replies/s | Median applied/s | Applied / all decisions across trials | Peak queued |
|---|---:|---:|---:|---:|---:|
| 1× | 0.417 | 0.378 | 0.278 | 157 / 362 (43.4%) | 8 |
| 5× | 1.567 | 0.872 | 0.406 | 216 / 1,233 (17.5%) | 22 |

Arrivals count newly queued boundaries. Only syntactically valid replies count as decoded. In-flight work can cross the warm-up boundary. A reply still needs a matching snapshot and a feasible action. Failures include stale or infeasible choices and timeouts. Some actions are automatic emergency responses. The queue holds at most one entry per settler. The first 165 seconds are rules-only for all runs. The local runs are mixed-policy observations, and cannot establish fully model-driven population capacity.

## Speed under pressure

The 25× rules stress trial achieved 25.00× over 180 seconds, averaging 328 FPS with p99 of 3.77 ms. It completed 127,666 local steering requests. The simulation p95 was 0.020 ms. No hitch crossed 100 ms.

The strict 30-settler trial at a requested 5× achieved **1.04×**. In the 180-second capture the simulation advanced 187 seconds. The provider returned 146 decoded responses and the game applied 108 decisions. It rejected 38 responses and held the simulation while waiting. The remaining simulation decisions include emergency actions. The renderer averaged 120 FPS with p99 of 8.63 ms. Strict mode misses the requested speed.

The [original local trials](OriginalLocal.csv) used the same route without frame pacing or the new menu constraint. Strict mode advanced only two seconds with three applied choices and 148 failures. Repeating settler 6's exact request elicited an unavailable forage action. Constraining the reply to a single listed action and target pair fixed that case. Two uncapped follow-up attempts still hit transport timeouts. A 120 FPS limit left headroom for the model. The same settler then chose eat and build. The new runs reflect both changes and the model's natural variability. They do not isolate either change's effect.

## Profiling

The short profiles used the same route, scene seed, 30 settlers, 5× speed and trace channels. Each measured 100 simulated seconds, 3,000 path requests and 53 decisions. The first measured simulation seconds were 168 and 169 because startup time differed. The baseline e9995de added instrumentation and staging to 27736e7. The optimized trace was taken after the visual and simulation changes, before the final precise-arithmetic and replay changes. Only the longer runs above are acceptance measurements.

| Short profile | Before | After |
|---|---:|---:|
| Mean visual update scope, ms | 0.302 | 0.041 |
| Mean simulation scope, ms | 0.002 | 0.001 |
| Average FPS | 263.4 | 309.0 |
| p95 frame, ms | 5.27 | 4.12 |
| Mean RHI GPU frame, ms | 2.95 | 2.96 |

Unreal Insights showed repeated scene updates costing much more game-thread time than needs and movement. GPU timing highlighted post-processing, especially temporal super resolution. Mean RHI time barely changed. The main gain was reducing CPU work. No rendering quality reduction or custom engine changes were needed. The packaged baseline also triggered an uninitialized UV density ensure on procedural meshes during startup. The generated planar material now sets its density explicitly.

At five fixed phases per simulated second, the world staggers sight checks across stable IDs, then advances weather, needs, movement and ordered work once per second. Terrain checks steer one local segment at a time. Flooding changes the next segment without a path queue. A 26 m grid indexes stands and dropped material. Camera distance only affects presentation. The game interpolates positions and limits cosmetic updates to about 60 Hz or 24 Hz at stress speed, with additional refreshes on state changes. The time accumulator caps at 1.4 seconds. At overload the requested speed may fall without jumping past survival updates.

## Persistence and checks

[Storage evidence](Storage.txt) covers ten daily checkpoints with 30 people and a deliberately truncated current payload. The previous generation restored successfully. The final snapshot took 124,221 uncompressed bytes and 30,182 packed bytes. The entire slot with one manual generation, three autosaves, 30 editable profiles and personal exports took **195,821 bytes**. The separate strict replay occupied 208,335 bytes and reproduced all 401 simulation decisions, including pre-roll, warm-up and 128 validated model choices, with byte-identical final state. A fast-math build previously diverged at the last decimal places. Game and verifier now both use precise arithmetic.

The [routine fixture](Memory.txt) uses two settlers, no new discoveries and alternating reed tasks. Before rotation the old 10,000-action world had 10,003 event records and used 418,591 bytes. Now it uses 56,406 bytes after 1,000 actions and 56,437 after 10,000. The personal buffer holds 12 entries. The fixed prompt was 414 bytes initially and 413 after both 12 and 10,000 actions. A second 10,000-interaction pass retained 476 facts and a live promise with its cause. Both survived reload and the promise could still be closed. The obsolete task disappeared. Relationship evidence, outstanding work, landmarks and current ownership are kept separately from the recent observer details. Ten rolling day summaries remain available even where individual details have expired. The default storage check made zero provider calls. No graph files or graph maintenance paths were present.

[Soak results and hashes](Soak.txt) cover 27 combinations of seeds 731, 97 and 882, three biomes and populations 1, 8 and 30. Each ran for 7,200 seconds with 30 reloads and an uninterrupted control. No failed seeds. Checks cover wood creation, stock leases, bed capacity, reciprocal guests, obligations, mentor skills, collapse duration, event bounds and access to water at least once per two days. The forced failed pickup test caught and fixed duplicate timber. The water check can miss deadlocks unrelated to water. Separate decision and village fixtures test private knowledge, interrupted teaching, strain and joint design.

## One playtest

Two ten-day woodland runs used seed 731 and eight settlers. Only the giving field changed. Cold means the same threshold that triggers shivering. Sleep includes time heading to bed. Mood is the mean across all person-seconds, including time outdoors. A solo household is a completed home whose owner has neither a guest nor another assigned bed.

| Giving | First dry roof | Cold person-hours | Sleep under cover | Kept haul, lesson or design agreements | Solo households | Taught techniques | Mean mood |
|---|---:|---:|---:|---:|---:|---:|---:|
| 0.1 | 339 s | 0.403 | 61.4% | 6 | 4 | 3 | 0.461 |
| 0.9 | 323 s | 0.938 | 49.3% | 10 | 1 | 4 | 0.406 |

In the more generous run, settler 1 started a lesson with 6 at [708 s, event 21](#lesson). A little later, 1 gave food to 8. An invitation followed in the same second at [862 s, events 24–25](#food). By [1,101 s, event 28](#design), 1 and 7 were designing a home together. The earlier first roof and extra agreements coincided with more time cold and a lower average mood. Two runs cannot establish a general effect of generosity.

### Lesson
Event 21 recorded the lesson from 1 to 6. Event 22 recorded a kept commitment at 732 s.

### Food
Event 24 recorded the food transfer from 1 to 8. Event 25 recorded the invitation from 8 to 1. An invitation alone does not establish acceptance.

### Design
Event 28 recorded joint design by 1 and 7. Event 29 recorded a kept commitment at 1,141 s.

## Windows handoff

The [disk audit](Footprint.txt) measured 833,239,682 bytes of cooked payload including the Development binaries. Build intermediates used 5.05 GB. The 6.59 GB Ollama blob store and shared Unreal caches were measured in place. The project keeps [selected timer statistics](Timers.csv), raw route measurements under Saved/Routes and small [gate excerpts](Checks.txt). The two temporary profiling traces and verbose server diagnostics were removed after export. The 1.05 GB of traces still in Saved predates this milestone. The cleanup preview in the launch guide excludes those traces.

Use the [launch guide](../docs/play.md#watch-your-first-settlement) and start the eight-person demo with D. The packaged launcher passed the scripted selection test. At second 600 the selected helper still remembered the other settler and the delivery at second 25. The 30-person wetland trial reached second 1,200 with 136 flood diversions. The final package repeated the decision and storage checks offline after the local model server was stopped. Host firewall isolation remains unverified.

The in-engine PNGs live in the local workspace at Saved/Milestone4. Observer12 shows the unbuilt starting clearing. Weather360 shows the storm, Observer10008 shows the selected helper and Chronicle shows the inspector. VillageDay shows the 30-person settlement at second 1,140. These captures used 5188339 before the local provider changes. The wetland shot shows some heads clipping through roof panels and regular spacing between homes. No change to the approved art direction was attempted here.
