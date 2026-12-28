"""Run from the repository root after compiling Scenarios.cpp."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Inference"))
from Probe import MODEL, request, server, unique_fields


def trials():
    output = subprocess.check_output(["Intermediate/Scenarios.exe"]).decode("utf-8")
    menu, *rows = output.splitlines()
    choices = menu.split()
    if len(rows) != 4 or not {"eat:1", "drink:0"} <= set(choices):
        raise ValueError("Unexpected scenario")
    # Read the production instruction so both treatments track the same local role.
    local = Path("Source/Genisis/Local.cpp").read_text(encoding="utf-8")
    system, = [line.split('TEXT("system"),TEXT("')[1].split('"))')[0]
               for line in local.splitlines() if 'TEXT("system"),TEXT("' in line]
    fields = dict(actor=dict(type="integer", const=1), decision=dict(type="integer", const=1),
                  choice=dict(type="string", enum=choices), reason=dict(type="string", maxLength=90))
    schema = dict(type="object", additionalProperties=False, required=list(fields), properties=fields)
    for seed in (731, 732, 733):
        for index in (range(4) if seed % 2 else reversed(range(4))):
            goal, prompt = rows[index].split("\t")
            body = dict(model=MODEL, system=system, prompt="Actor 1 decision 1. " + prompt,
                        format=schema, stream=False, think=False, keep_alive=0,
                        options=dict(num_ctx=8192, num_predict=320, temperature=.72, seed=seed))
            yield seed, goal, ("excerpt", "fields")[index % 2], body


def score(result, choices):
    if result.get("done_reason") != "stop":
        return "incomplete"
    try:
        answer = json.loads(result["response"], object_pairs_hook=unique_fields)
    except ValueError:
        return "invalid"
    if (type(answer) is not dict or set(answer) != {"actor", "decision", "choice", "reason"}
            or any(type(answer[k]) is not int or answer[k] != 1 for k in ("actor", "decision"))
            or answer["choice"] not in choices or not isinstance(answer["reason"], str)
            or not 1 <= len(answer["reason"].strip()) <= 90):
        return "invalid"
    return answer["choice"]


def measure():
    plan = list(trials())
    with tempfile.TemporaryDirectory() as folder, server("ollama", Path(folder), None) as (port, _):
        installed, = [item for item in request(port, "/api/tags")["models"]
                      if item["name"] == MODEL and item["details"]["format"] == "gguf"
                      and "remote_host" not in item and "remote_model" not in item]
        print(MODEL, installed["digest"])
        print("seed goal variant bytes prompt_tokens generated_tokens choice match")
        for seed, goal, variant, body in plan:
            result = request(port, "/api/generate", body)
            action = score(result, body["format"]["properties"]["choice"]["enum"])
            print(seed, goal, variant, len(body["prompt"].encode()), result["prompt_eval_count"],
                  result["eval_count"], action, action == {"eat": "eat:1", "drink": "drink:0"}[goal],
                  flush=True)


if __name__ == "__main__":
    measure()
