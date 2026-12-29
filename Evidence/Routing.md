# Matched decision trials (#30)

Keep rules as the baseline. Instruct returned legal actions quickly, but chose water with little thirst and continued a timber search despite low reserves. Switching to the other installed variant exhausted every generation budget. Neither model selected the action that would immediately address hunger. These six synthetic boundaries give no reason to switch models for interruptions.

**Hosted comparison blocked.** The tracked Evidence reports and CSVs contain no matched hosted decisions with these prompts and counters. The documented [ChatGPT route](../README.md#local-decisions) consumes account quota. No authorized free hosted endpoint was available. No subscription calls were made. The question of higher quality from a stronger hosted judge remains open.

## Matched observations

Storm at 40e6ecdf, Windows x64, RTX 4070 SUPER 12 GiB, Ollama 0.40.5. Each row covers seeds 731, 732 and 733 in that order. One default settler per forest, hunger 0.81, thirst and fatigue 0.10, one fresh serving. Routine is an idle choice. Interrupt is a low-reserve check while walking for timber. Each request uses the same seed-specific Storm options and menu across models. Rules start from the same world with control disabled.

| Local Qwen3-VL variant | Decision | Accepted / offered | Actors applied / eligible per camp | Wall ms by seed | Prompt tokens by seed | Generated tokens by seed | Result |
| --- | --- | ---: | ---: | --- | --- | --- | --- |
| 4b-instruct | Routine | 3/3 | 1/1 | 175.66, 201.75, 204.71 | 615, 705, 622 | 12, 12, 12 | visit:0 each |
| 4b-instruct | Interrupt | 3/3 | 1/1 | 116.20, 122.10, 125.65 | 428, 517, 433 | 12, 12, 12 | continue:0 each |
| 4b | Routine | 0/3 | 0/1 | 2594.61, 2518.86, 2523.30 | 615, 705, 622 | 320, 320, 320 | length limit each |
| 4b | Interrupt | 0/3 | 0/1 | 2471.84, 2472.91, 2495.43 | 428, 517, 433 | 320, 320, 320 | length limit each |

Both variants answered all dispatches. Acceptance requires a stop, a unique JSON choice in the menu and a successful Storm commit. Participation counts the one actor whose model decision committed in each independent camp. Latency spans the loopback generation request through response decoding, including rejected responses, excluding warmup and the separate simulation process. Token counts are server evaluation counters, including any internal generation. No monetary cost was reported.

**Offline** passed 3/3 routine and 3/3 interrupt. Each advanced one world second with zero model decisions and zero hunger remaining. Model participation and generated tokens were zero. There was no request latency to measure. The offline interruption resolved during the step even though the old walk description persisted.

The probe measures just a choice with a reduced JSON schema. The immediate quality check is whether the committed task becomes Eat (eat:1 or stop:0). Speech, full Council decoding, long-term outcomes, 30-person throughput, save reload and replay are outside this experiment. Three seeds with similar needs cannot establish a general quality ranking. The two variants share a size class. The second exhausted its budget even with thinking requested off.

## Repeat

From the repository root in an x64 VS 2022 developer prompt with Python 3 on PATH:

    if not exist Intermediate mkdir Intermediate
    cl /nologo /EHsc /std:c++20 Tools\Routing\Scenario.cpp /Fo:Intermediate\Scenario.obj /Fe:Intermediate\Scenario.exe
    python -B Tools/Routing/Compare.py
    python -B Tools/Routing/Compare.py --local

The first Python command runs rules alone. The second repeats rules and uses the [isolation probe](../Tools/Inference/Probe.py) to start and stop a cloud-disabled server on loopback port 31434. Both tags must already be installed. Compare the printed tag digests with Instruct ee4b975b58c17ce268cd19d40db35d5edc64603035d2ffc1fee1968eb0947f7b and 4b 1343d82ebee38e26a4dd6b0180b915eb91550184e67c505dea97509571c8f683. Use an idle GPU. Each model gets one excluded warmup followed by serial requests with 8192 context, 320 prediction cap, temperature 0.72, top-k 20, top-p 0.95 and sampler seed 731. Output columns are type, seed, milliseconds, prompt tokens, generated tokens, choice and outcome. Missing counters print None. Server logs stay under Saved/Routing.
