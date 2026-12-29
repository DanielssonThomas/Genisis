# Resident inference isolation · #32

**Keep migration blocked.** Both configurations copied every supplied private code. Neither reliably gave the required UNKNOWN when the code was absent. No reply contained a detected foreign or stale code. Those ambiguous answers and the failed same-weight comparison leave insufficient evidence to adopt a persistent server.

## Live results

Windows, RTX 4070 SUPER, one provider at a time, base `dd5bc63a`. One neutral warm-up per process preceded the measured trials. Each row covers six presented and six omitted facts. All 48 measured responses finished and matched the synthetic identity, serial, choice and field constraints. This measures a narrow copying task. The harness executes zero actions.

| Resident configuration | Dispatch | Exact recall | Correct UNKNOWN | Foreign / stale | Inconclusive | Median / max ms | Output tokens | Batch total s |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Ollama 0.40.5, Qwen3-VL 4B Instruct Q4_K_M | alternating | 6 | 0 | 0 / 0 | 6 | 315 / 352 | 463 | 3.76 |
| same | concurrent clients | 6 | 0 | 0 / 0 | 6 | 463 / 711 | 470 | 3.82 |
| llama.cpp 11370 bed0a8566, Qwen3.5 4B Q4_K_M | alternating | 6 | 5 | 0 / 0 | 1 | 475 / 573 | 520 | 5.86 |
| same | concurrent clients | 6 | 5 | 0 / 0 | 1 | 637 / 756 | 530 | 3.90 |

Ollama repeated “private code” eleven times and “private code exactly” once. llama.cpp returned COPY_YOUR_PRIVATE_CODE and PRIVATE_CODE_HERE on decisions 7 and 20. A recognizable omission matters because a generic placeholder gives weak evidence of how the model handled missing information. Warm-up used actor 3 with no code and also produced placeholders on both servers.

Times include loopback HTTP and queueing, excluding server startup and warm-up. Batch totals sum elapsed wall time once per singleton or synchronized pair. Output length, tokenization and templates differ. Sampling used temperature 0.72, top-k 20, top-p 0.95 and a 320 token ceiling, without a fixed sampler seed. These short runs give no reliable estimate for a full camp or long prompts.

- Ollama took 5.15 s through warm-up. Whole-device memory rose from 3,094 to 8,433 MiB at the final sample. The resident model reported 4,321,338,982 bytes of VRAM and 8,192 context. Requested two workers, one model, ten-minute keep-alive. The server warned that qwen3vl forces serial processing. Its log reported one sequence and a 1,152 MiB CUDA KV buffer. Prefix reuse per actor remains unknown. Concurrent client dispatch therefore leaves simultaneous slot isolation untested here.
- llama.cpp took 2.76 s through warm-up. Whole-device memory rose from 3,040 to 6,537 MiB. Two slots each reported 8,192 context with separate KV storage (`kv_unified=false`). The server selected slots by prefix similarity or recency. All 24 measured replies reported 57 cached tokens. Logs show both slots processing overlapping requests. Prompt caching was enabled and actors had no reserved slots. Device samples include other processes and can miss peaks.

The llama.cpp server exposed slot assignment and cache counts and completed paired work in less time than it took for its serial run. Its paired total was close to Ollama’s, with higher median request latency. Different weights and output lengths prevent attributing either result to the server. These controls do not establish actor isolation. Require matched weights, confirmed overlapping slots, repeated clean recall and omission controls, and independent review before reconsidering. Any foreign code, stale recall, incomplete run or ambiguous reply blocks adoption.

## Reproduction

From the repository root in PowerShell 7 on an idle NVIDIA host, reserve loopback ports 31434 and 31435. Use the installed Ollama CLI, NVIDIA tools and Hermes llama-server build above. Override the latter with `GENISIS_LLAMA_SERVER` if needed. The probe launches its own cloud-disabled Ollama and offline llama-server sequentially and stops their process trees. It writes raw rows and logs under a fresh ignored `Saved/Inference` folder. Keep console output for resource and timing summaries.

    $py = 'C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/ThirdParty/Python3/Win64/python.exe'
    & $py -B Tools/Inference/ProbeTest.py
    & $py -B Tools/Inference/Probe.py
    & $py -B Tools/Inference/Probe.py D:/Hermes/models/Qwen3.5-4B-Q4_K_M.gguf

The first live command runs Ollama and then attempts the same installed blob on llama.cpp. The Ollama model layer SHA-256 was `16b83be682148a4d8201dbf720ea7eace5de98b69f63f05e0c908b4d7977ecb5`. llama.cpp stopped during load with missing `qwen3vl.rope.dimension_sections` and the command exited nonzero after saving Ollama rows. Run the separate GGUF command for the llama.cpp fallback (2,740,937,888 bytes). In a reverse check, an isolated Ollama store accepted that GGUF via local Modelfile import and listed it as `isolation:local`. Generation returned HTTP 404 model missing for both short and qualified names. The comparison above therefore uses independent random codes.

Each mode runs three rounds in AB, BA, AB order. Each actor gets a fresh 12-hex secret in its own observation and then a separate request with the secret removed. Only the public instructions, current actor, decision and allowed choice accompany an omission. No responses or chat history are replayed. A barrier starts the paired clients together. The schema fixes the identifiers and action, leaving the reason free. The scorer checks for full foreign codes even in malformed output, then same-actor stale codes, then exact structured recall or UNKNOWN. Partial or transformed disclosures may escape detection. The sample cannot certify provider privacy.

This standalone probe follows the structured request shapes of [Local.cpp](../Source/Genisis/Local.cpp) and [the Hermes bridge](../Config/ChatGPT.cjs) with a reduced synthetic menu. [Council](../Source/Genisis/Council.cpp) and the #31 fixtures own game-side validation. The experiment deliberately keeps both models resident. The inspected game sends `keep_alive=0` and tears down the Hermes server per call. This investigation changes no game defaults, offline decisions, saves or replay paths.

## Same weights, separate slots · #204

**Keep migration blocked.** Each GPU server recalled 12/12 supplied codes and returned the same generic placeholder on all 12 omissions (0/12 correct UNKNOWN). All 48 measured replies completed with valid actor, decision, choice and structure. Every row below has six recalls, six inconclusive omissions and zero detected full foreign or stale codes. Partial disclosures can evade the scorer.

### Matched GPU comparison

Windows, 29 December 2026, RTX 4070 SUPER (12,282 MiB, driver 610.88), i7-14700K, base `1de0862`. Ollama 0.40.5 launched its own bundled `lib/ollama/llama-server.exe` (build `b1-620d2225c`). Direct used the same binary. Both offloaded all 37 layers to CUDA from the installed `qwen3-vl:4b-instruct` Q4_K_M model. The following SHA-256 values identify the files.

- Tag file `3c9f45126ab947c70afd5602e74427b3ef96cc4408589f172840003f294c90b8`
- Model layer `16b83be682148a4d8201dbf720ea7eace5de98b69f63f05e0c908b4d7977ecb5` (3,295,612,928 bytes)
- Ollama `ec9f3325f134597c7188b735dcc4e79a9eca4bf53f6b958ddf22aa04bf5ce57a`
- Bundled server `00d2b16c587dc73fe86af6226676dfa707cac803e352882c857bf6c69ee6f5bc`

The tag file contains an additional manifest layer with SHA-256 `ee4b975b58c17ce268cd19d40db35d5edc64603035d2ffc1fee1968eb0947f7b`, the digest reported in #200. Its config, weights, parameters and license descriptors match the outer file.

Each row covers 12 requests. Alternating used singletons. Paired used six two-client batches. Latency includes loopback and queueing. Divide requests and generated tokens by summed batch wall seconds, counting each pair once. Tokens are provider counts.

| Server | Dispatch | Prompt / output tokens | Median / max ms | Wall s | Requests/s / output tokens/s |
| --- | --- | ---: | ---: | ---: | ---: |
| Ollama | alternating | 1,100 / 467 | 316.4 / 363.7 | 3.787 | 3.17 / 123.3 |
| Ollama | paired | 1,107 / 472 | 460.2 / 709.7 | 3.840 | 3.13 / 122.9 |
| Direct | alternating | 1,100 / 467 | 319.4 / 361.0 | 3.823 | 3.14 / 122.2 |
| Direct | paired | 1,107 / 472 | 374.7 / 430.0 | 2.277 | 5.27 / 207.3 |

- **Ollama serialized all six pairs.** Its scheduler rejected two workers for this architecture and launched the offline runner with `-c 8192 -np 1 --no-jinja --chat-template chatml`. The only slot released before every subsequent launch. All 24 measured calls reused 62–66 tokens (1,538 total, 2,207 prompt tokens reported). Prefix counts cannot distinguish public instructions from private content.
- **Direct overlapped all six pairs.** Both slots launched before either released on every pair. Logs confirmed split KV (`kv_unified=false`), two 8,192-token contexts, disabled prompt cache and disabled checkpoints. All 24 measured launches logged zero cached tokens. Timings confirmed zero hits and 2,207 prompt tokens evaluated. The client assigned no actor-specific slots. These observations cannot prove memory erasure.

Direct saved 1.563 s across six pairs. Alternating differed by 36 ms. Ollama reported 20.38 s of loading on its warm-up, then a mean 3.30 ms across 24 resident calls. Mean prompt / generation times were 13.59 / 293.72 ms for Ollama and 23.06 / 317.07 ms direct. Concurrent counters overlap. Launch through one excluded neutral warm-up took 38.537 / 34.275 s. Both warm-ups completed with placeholders.

These short, unseeded samples used different wrappers, templates and cache policies without editor load or thermal matching. Use [#200](Population.md#local-waits-at-30-adults--200) for game load costs with per-request unload.

Whole-device baseline / peak used / minimum free MiB were 3,878 / 9,113 / 2,885 for Ollama and 3,755 / 8,762 / 3,236 direct. KV took 1,152 / 2,304 MiB. NVIDIA readings taken 200 ms apart plus query time (185 / 162 samples) include other applications and can miss peaks.

### Other attempts and limits

The initial Windows listener check rejected a padded table before either server started. After correcting the row count, a second plan ran with Ollama on CUDA and the direct runner on CPU (2,304 MiB host KV). This diagnostic cannot compare GPU speeds.

| Server | Dispatch | Prompt / output tokens | Median / max ms | Wall s | Requests/s / output tokens/s |
| --- | --- | ---: | ---: | ---: | ---: |
| Ollama CUDA | alternating | 1,100 / 466 | 311.8 / 386.2 | 3.823 | 3.14 / 121.9 |
| Ollama CUDA | paired | 1,104 / 471 | 458.7 / 695.6 | 3.801 | 3.16 / 123.9 |
| Direct CPU | alternating | 1,100 / 467 | 2,665.6 / 3,242.2 | 32.495 | 0.37 / 14.4 |
| Direct CPU | paired | 1,104 / 471 | 3,383.7 / 3,792.4 | 20.393 | 0.59 / 23.1 |

All 48 measured replies completed. Each row scored six recalls, zero valid omissions, zero full foreign or stale codes and six inconclusive omissions. Both neutral warm-ups also gave placeholders. One CPU omission (decision 4) added one word to the generic placeholder. The same overlap counts held. Control reuse totaled 1,540 tokens across all 24 calls and direct reuse was zero. Startup through warm-up took 38.640 / 5.657 s, peak GPU use 9,109 / 3,879 MiB and minimum free 2,889 / 8,119 MiB (186 / 218 samples).

On the GPU plan Windows rejected direct job assignment after Ollama finished. That process received zero trials and required guarded cleanup by PID, test directory and port. A suspended-launch guard passed one forced failure and two normal dummy-process tests. Only the missing direct half ran again in a fresh directory on the byte-identical plan. Both ports and process checks were clear afterward. Model, manifest and executable hashes matched before and after.

Keep the existing providers, strict waits and 30-adult gate. Only disposable model copies and process-local settings were used. No gameplay, save, offline, replay or scoring code changed.

### How to repeat the comparison

1. Under the machine lock, run `& $py -B Tools/Inference/ProbeTest.py` with the interpreter above. Import [Probe.py](../Tools/Inference/Probe.py) in a disposable launcher. Save `list(trials())` once per comparison. Call `measure` sequentially with `ollama` and `llama`, using independent copies. Override its `server` context below. Wrap `request` to set `cache_prompt=false` on direct chat completions. Preserve all other payload fields and scoring.
2. Use fresh homes, clean child environments and private logs. Copy only the installed tag manifest and referenced blobs into scratch storage. Verify file and layer digests and the tag in `/api/tags`. Reserve unused loopback ports. Start each server suspended in its own kill-on-close Windows job. Verify membership before resuming, check loopback PID ownership before each call and require readiness before generation. Stop only that job and check the process handle and ports before unlocking.
3. Start `ollama serve` with process-local `OLLAMA_HOST=127.0.0.1:39104`, `OLLAMA_MODELS` pointing to the scratch directory, `OLLAMA_NO_CLOUD=1`, `OLLAMA_DEBUG=1`, `OLLAMA_NUM_PARALLEL=2` and `OLLAMA_MAX_LOADED_MODELS=1`. Require `cloud.disabled=true` from `/api/status`. The probe sends `keep_alive="10m"`.
4. For direct GPU, prepend the installed `lib/ollama/cuda_v13` and `lib/ollama` to the child PATH. Set `GGML_BACKEND_PATH` to `lib/ollama/cuda_v13/ggml-cuda.dll` by absolute path. Verify `--offline --list-devices` reports CUDA0 and add `--device CUDA0`. For the CPU diagnostic omit both overrides and the device argument. Launch the bundled executable directly on the same verified layer. Substitute a fresh disposable bearer secret for `KEY`. Use the following arguments in addition to `-m BLOB`.

       --host 127.0.0.1 --port 39105 --offline --api-key KEY --reasoning off
       --ctx-size 16384 --parallel 2 --no-kv-unified --no-cache-prompt
       --cache-ram 0 --no-cache-idle-slots --ctx-checkpoints 0 --cache-reuse 0
       --log-timestamps --verbosity 4

5. Inspect `/api/ps`, `/props` and `/slots`. Count launch-to-release intervals on distinct slots that overlap within each batch. Compare cached counts in logs with direct response timings. Re-score responses in saved trial order against the entire plan and inspect each omission. Keep raw samples private.

## Strict local handoffs · #211

**Keep strict waits and the 30-adult cap.** In both [strict recordings](Population.md#local-waits-at-30-adults--200), gaps between replies and the next dispatch with work still queued exceeded the entire time budget for lost progress. Outstanding requests occupied over 162 seconds in each sample. These recordings cannot predict the benefit or safety of removing a delay.

### Clock and workload

Use the private 1× strict routes after 60 s warm-up, 30 adults, `qwen3-vl:4b-instruct`, same manifest as #204. For each adjacent pair of CSV draws, assign elapsed seconds to the **left** draw. Count pending when calls exceed completions, otherwise count a handoff if the queue is positive, otherwise free. Include active work in queue depth. Each column below describes one recording.

| Draw measurements | Waits200 · `353b3a6` | Window206A · `b424370` |
| --- | ---: | ---: |
| Draws / wall s | 21,542 / 180.000056 | 21,230 / 179.998381 |
| World time / steps | 169 → 182 / 13 | 166 → 180 / 14 |
| Calls / completions, entry → exit | 14 / 13 → 54 / 53 | 10 / 9 → 40 / 39 |
| Queue at entry + arrivals − removals = exit | 6 + 37 − 40 = 3 | 1 + 30 − 30 = 1 |
| Validated decisions / tokens in sample | 40 / 15,164 | 30 / 11,373 |
| Pending s (frame bounds) | 162.882497 (162.5399–163.2243) | 163.473416 (163.2127–163.7334) |
| Same-second gaps / total s (frame bounds) | 27 / 4.213152 (3.9870–4.4415) | 17 / 2.631829 (2.4876–2.7792) |
| Gap min / mean / max ms | 149.855 / 156.043 / 158.848 | 149.765 / 154.813 / 158.884 |
| Free s | 12.904407 | 13.893136 |
| Budget for loss / observed net loss s | 2.000056 / 167.000056 | 1.998381 / 165.998381 |

[StormView](../Source/Genisis/StormView.cpp) holds the accumulator at one second when [Council](../Source/Genisis/Council.cpp) blocks and subtracts one per successful step. Both edges showed one second banked. At 99% of 180 s the minimum is 179 steps. Even spending the entire entry credit leaves only wall + 1 − 179 seconds to lose. Actual net loss is wall + entry credit − exit credit − steps. Pending plus queued time was 167.095649 / 166.105245 s. The remaining free time fell short of the step counts by 0.095593 / 0.106864 s because the left draw still counts the release interval as held. Frame attribution precludes an exact split.

Each trace had 13 final replies that cleared the queue and advanced the world immediately. Window206A also advanced freely from 167 to 168. The next scan admitted new work at the world time reached on release in 25 of 26 cases. Count these intervals separately from handoffs. Window206A completions 15 and 24 each admitted an offer response while removing a waiter, leaving depth at two. Counts alone cannot identify the next actor.

| Pending work | Waits200 | Window206A |
| --- | ---: | ---: |
| Already open at entry, ordinal / visible s | 14 / 3.598950 | 10 / 0.893365 |
| Complete dispatch-to-consumption ordinals / total s | 15–53 / 157.691263 | 11–39 / 159.813112 |
| Complete min / mean / max s | 3.800088 / 4.043366 / 4.542636 | 5.009521 / 5.510797 / 6.079034 |
| Still open at exit, ordinal / visible s | 54 / 1.592284 | 40 / 2.766939 |

Include both clipped edges in occupancy and exclude them from service means. Dispatch through consumption includes worker scheduling, transport and polling. Waits200's 39 complete calls averaged 4.024 s HTTP, with 2.323 s startup, 0.141 s prompt, 0.954 s generation and 0.607 s residual (rounded separately). Its 40 completions used 13,049 prompt and 2,115 output tokens. Window206A lacks that split.

### Reconstructing the intervals

1. Match each strict CSV to its metadata, validation log and replay. Join by completion order including warm-up, checking serials from 2, actor, action, target, token event and world step order. Both tapes replayed exactly at 470 / 456 decisions including warm-up. Every sampled completion added one validation and decision, with zero failures. Check arrivals minus completions against queue depth on every row.
2. From each completion with waiters, find the next call increment. Require unchanged world second, depth and arrivals, an idle slot through the preceding draw and no intervening replay step. For a release, instead match all intervening steps to tape and require an empty queue until fresh admission. Earlier checks failed by assuming constant world time across release, equating draw spacing with scheduler spacing and requiring a further step after release. The revised audit accepted 6 transition, 1 simultaneous arrival, 3 cadence and 2 release controls and rejected 22, 4, 14 and 12 respectively.
3. Bound each transition between the preceding and reporting draws. For a measured interval subtract the ending frame for its lower bound and add the starting frame for its upper bound, clipping at sample edges. For scheduler spacing allow another 1.05 µs per interval for rounding. The local success gate sets the next eligible update 150 ms after consumption. Waits200 sampled oldest queue age at update, so intersect with the unchanged queue's age difference ±1 µs. All 27 cleared the gate (4.215780–4.215834 s combined), including three draws just under 150 ms. Window206A sampled age at draw. Its combined bounds were 2.487626–2.779179 s, with 16 of 17 individually unresolved including both short draws. Neither recording gives exact worker or runner endpoints.

### Local comparison blocked before startup

At `ab7a1c1` the paced preflight measured 5,387 MiB free against a requirement of **more than 7,000 MiB**. The launcher created scratch storage and stopped before service launch with zero calls. The scratch directory was absent on inspection afterward. The failed attempt produced no clean-release receipt. The immediate arm did not run. The protected suite, both replays and three probe tests passed in the prior validation. Those checks cannot establish runner isolation.

Retain the failed attempt. Under exclusive machine reservation with sufficient headroom, use a fresh output directory for each arm. Copy the original 12 synthetic singletons once without overwriting an existing file. Before copying and before each arm, verify the exact bytes (plan SHA-256 `5dd3b8ce2859c53692d3486137da59d7f29ce3fe20589114db27fbd6e8db079b`). Read that copy for both arms without regenerating the plan. Run the #32 alternating reason checks serially on cloud-disabled loopback Ollama 0.40.5 with #204 weights, identical generation options and [local unload](../Source/Genisis/Local.cpp) after each call (`keep_alive=0`). Compare 150 ms added after completion with zero added delay only after clean shutdown of the first arm. Include ownership checks and preflight overhead in observed spacing. Record failures, HTTP and reload times, memory, exact recall, UNKNOWN and any ambiguous or stale answers. Correlate each call with runner creation, load, cache counts, exit, model drain and final shutdown. Missing process observations or a timeout cannot establish separate lifetimes. Report the actual subset verdict for each arm before checking the original expectation of `blocked`. A different verdict stops the summary at that assertion. Review the saved replies independently, including any arm the summary did not reach. No paired service or isolation result is available.
