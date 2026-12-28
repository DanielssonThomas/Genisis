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
