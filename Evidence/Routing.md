# Matched decision trials (#30)

## Bounded comparison on 527c308, 29 December 2026

One actor at a time, one request per model per case. This snapshot predates #202 and integration. On the two scorable routine pairs, Luna chose food twice and Instruct chose gathering twice. All three scored interruptions continued the timber walk on both models. The base tag hit the 320-token limit every time. Five matched cases leave the broader routing and cost question open.

Each cell gives **choice · wall ms · input + output tokens**. A choice means Storm accepted and applied it. The SHA-256 prefixes identify matching requests across all three routes before provider translation, including actor, decision number and menu. Each hosted dispatch marker matches both local request hashes for its seed and kind.

| Decision | request_sha256 | qwen3-vl:4b-instruct | qwen3-vl:4b | ChatGPT / gpt-6-luna |
| --- | --- | --- | --- | --- |
| Routine 731 | fe2753173817 | visit:0 · 283.48 · 631+26 | invalid · 2449.05 · 631+320 | unscored · unknown · 6187+25 |
| Routine 732 | 1fcebc226f00 | gather:11 · 318.94 · 721+27 | invalid · 2483.93 · 721+320 | eat:1 · 4469.09 · 6267+25 |
| Routine 733 | 7a20c029ccc5 | gather:11 · 310.51 · 638+27 | invalid · 2481.81 · 638+320 | eat:1 · 2839.60 · 6195+25 |
| Interrupt 731 | d569d6c94fef | continue:0 · 320.36 · 444+27 | invalid · 2432.71 · 444+320 | continue:0 · 3378.56 · 5907+25 |
| Interrupt 732 | 3bbbf7fd03c4 | continue:0 · 303.66 · 533+26 | invalid · 2450.74 · 533+320 | continue:0 · 3967.42 · 5989+25 |
| Interrupt 733 | 1d2030f890a6 | continue:0 · 329.27 · 449+27 | invalid · 2432.58 · 449+320 | continue:0 · 3542.42 · 5915+25 |

On routine seeds 732–733, valid choices and applied/eligible actors were 2/2 for Instruct, 0/2 for base and 2/2 for Luna. Across the three interrupts these counts were 3/3, 0/3 and 3/3 respectively. Routine 731 adds 1/1 for Instruct and 0/1 for base. Offline rules cleared hunger with zero model decisions in all six cases.

**Six hosted requests, five scores.** The first response exceeded the operator’s 3,500-token review threshold. The guard stopped the run after recording usage and before the timer returned or Storm could validate or apply the reply. No model action reached the actor. The counters alone cannot establish validity or choice. After review the operator checked the input hashes again and ran only the five untouched cases, with no retry. Together the six requests used 36,460 input + 150 output = 36,610 tokens. The provider supplied no price. Adapter startup and transport contribute to elapsed time. Provider token counts can include different overheads. Storm scoring and one warmup per local tag are excluded. Luna had no warmup.

The operator wrapped the unmodified comparison with dispatch guards and isolated copies of the local models. The outer tag digests began with 3c9f45126ab9 and f7bcaa390df8 respectively. Their embedded manifests matched the historical digests below, with the same configuration and layers. The standard command below lacks those operator guards and the continuation step.

## Historical local-only trial, 28 December 2026

The original run used a choice-only schema and made no subscription calls. Its measurements are separate from the later identity-checked requests.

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
    cl /nologo /EHsc /std:c++20 /O2 /fp:precise Tools\Routing\Scenario.cpp /Fo:Intermediate\Scenario.obj /Fe:Intermediate\Scenario.exe
    python -B Tools/Routing/Compare.py
    python -B Tools/Routing/Compare.py --local

The first command after compilation runs rules alone, even with credentials present. The second runs those controls and both installed variants on an isolated cloud-disabled [Ollama server](../Tools/Inference/Probe.py). Use an idle GPU. Compare the printed outer digests with the snapshot above. For the original manifests, the historical digests were Instruct ee4b975b58c17ce268cd19d40db35d5edc64603035d2ffc1fee1968eb0947f7b and 4b 1343d82ebee38e26a4dd6b0180b915eb91550184e67c505dea97509571c8f683. Each local model gets one excluded warmup, 8192 context, 320 prediction cap, temperature 0.72, top-k 20, top-p 0.95 and sampler seed 731. Server logs stay under Saved/Routing.

The hosted command below repeats the same six cases on this revision. Do not rerun them. For a separately authorized fresh set of inputs, use it once in place of the local run. It uses ChatGPT plan quota and requires the installed Node.js bridge and connected account.

    python -B Tools/Routing/Compare.py --local --hosted-luna

Both tags and the exact installed gpt-6-luna slug must be available. The [game bridge](../Config/ChatGPT.cjs) gets at most six serial requests after local shutdown, with fresh context, no hosted warmup or script retry. A failed dispatch stops the run. Each model sees the same system text, Storm observation, actor, decision number and choice menu. The bridge translates constants into singleton enums. Hosted sampling and token limits are controlled by the CLI. The new identity fields change the historical choice-only task.

Read lines starting with `{` as JSON records. Windows may also print server shutdown messages. Match request_sha256 per seed and kind across models before pooling measurements. Each row represents one independent actor. Count applied over eligible for participation. Valid requires exact integer identities, unique fields, an allowed choice, normal local stop where applicable and a successful Storm commit. Invalid replies never control the actor. Wall ms includes transport and bridge startup where applicable, excludes Storm validation and warmup. Token counts are provider counters. Null means unavailable. Compare immediate Eat outcomes separately from legal choices.
