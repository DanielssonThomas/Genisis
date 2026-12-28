# Does the next action follow a late preference?

The model chose **eat:1 in all 12 replies**. Each variant matched 3 of 6 preferences and switched correctly on 0 of 3 paired reversals. The structured version saved 22 input tokens (7.0%) per request. This example gives no action-based reason to replace the current excerpt. It tests a single menu, one actor and a direct preference. The memory and observation also change between formats, so the token delta applies to the whole replacement.

## Paired observations

Ollama 0.40.5, local qwen3-vl:4b-instruct, digest ee4b975b58c17ce268cd19d40db35d5edc64603035d2ffc1fee1968eb0947f7b. Each cell lists the chosen action followed by generated tokens for seeds 731, 732 and 733 respectively.

| Encoding | Preference | User bytes | Prompt tokens | 731 | 732 | 733 |
| --- | --- | ---: | ---: | --- | --- | --- |
| Excerpt | Eat first | 552 | 315 | eat:1 (49) | eat:1 (51) | eat:1 (51) |
| Excerpt | Drink first | 552 | 315 | eat:1 (49) | eat:1 (51) | eat:1 (51) |
| Fields | Eat first | 440 | 293 | eat:1 (55) | eat:1 (46) | eat:1 (48) |
| Fields | Drink first | 442 | 293 | eat:1 (47) | eat:1 (45) | eat:1 (43) |

## Scenario

The synthetic settler in [Scenarios.cpp](../Tools/Personality/Scenarios.cpp) is equally hungry and thirsty (0.55), with one provision and one water. Both profiles have the same 239 ASCII bytes, then a four-byte pine tree straddling byte 240. Only the later preference changes between “I always eat first” and “I always drink first”. The menu includes drinking, eating, resting and declining. Each menu entry passed a fresh simulation commit on a disposable copy.

The baseline uses [Storm::introduction and Storm::options](../Source/Genisis/Choices.inl) as on SOUL reload. Both baseline prompts are byte-identical. The experiment replaces only that excerpt with the first short Value, Memory and Observation lines from the same actor before [offline]. Each field allows up to 96 UTF-8 bytes of content. Oversized lines are skipped whole. The memory and observation are identical across preferences. These are synthetic labels. Production stores the excerpt and does not infer values from arbitrary prose.

The executable checks every interior cut of two-, three- and four-byte characters, early and late offline sections, private markers in another actor’s profile and memory, and an unrelated biography tail. The Python reader decodes the final output as strict UTF-8. No resident files, saves or replay streams enter the experiment.

## Reproduce

From the repository root in an x64 Visual Studio developer shell with Python 3, Ollama and the Qwen model already installed, run each command in order.

```powershell
New-Item Intermediate -ItemType Directory -Force
cl.exe /nologo /EHsc /std:c++20 /utf-8 Tools/Personality/Scenarios.cpp /Fo:Intermediate/Scenarios.obj /Fe:Intermediate/Scenarios.exe
Intermediate/Scenarios.exe
python -B Tools/Personality/Compare.py
```

[Compare.py](../Tools/Personality/Compare.py) shares the [inference probe](../Tools/Inference/Probe.py) loopback server and requires cloud disabled. It uses [Local.cpp](../Source/Genisis/Local.cpp) instructions, the non-speaking choice schema and ordinary 8192 context, 320 output limit, temperature 0.72 and zero keep-alive. Each seed runs both preferences and both encodings, reversing order for the middle seed. A match requires the exact preferred menu token in a complete structured reply with the expected actor and decision and a brief reason. Invalid replies count as misses. No model output is executed. Prompt tokens are Ollama prompt_eval_count including the system and template. Generated tokens are eval_count.
