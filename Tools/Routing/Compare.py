"""Run from the root after compiling Scenario.cpp. Default is rules only."""
import argparse
import json
from pathlib import Path
import subprocess
import sys
import time
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Inference"))
from Probe import MODEL, request, server, unique_fields


def scenario(kind, seed, *action):
    return subprocess.check_output(["Intermediate/Scenario.exe", kind, str(seed), *action],
                                   text=True, encoding="utf8")


def generate(port, model, prompt, choices):
    schema = dict(type="object", required=["choice"], additionalProperties=False,
                  properties=dict(choice=dict(type="string", enum=choices)))
    return request(port, "/api/generate", dict(
        model=model, stream=False, think=False, keep_alive="10m", format=schema,
        system="Choose one available choice for this settler. Prioritize immediate survival. "
               "Reply with JSON containing only choice.",
        prompt=prompt, options=dict(num_ctx=8192, num_predict=320, temperature=.72,
                                    top_k=20, top_p=.95, seed=731)))


def compare(cases, folder):
    with server("ollama", folder, None) as (port, _):
        installed = {item["name"]: item["digest"] for item in request(port, "/api/tags")["models"]}
        for model in (MODEL, "qwen3-vl:4b"):
            print(model, installed[model], flush=True)
            generate(port, model, "Warm up. Available choices: rest:0", ["rest:0"])
            for kind, seed, prompt, choices in cases:
                start = time.perf_counter()
                result = generate(port, model, prompt, choices)
                elapsed = round(1000 * (time.perf_counter() - start), 2)
                choice = None
                if result.get("done_reason") == "stop":
                    try:
                        reply = json.loads(result["response"], object_pairs_hook=unique_fields)
                        if isinstance(reply, dict) and set(reply) == {"choice"} and reply["choice"] in choices:
                            choice = reply["choice"]
                    except ValueError:
                        pass
                outcome = "invalid"
                if choice:
                    try:
                        outcome = scenario(kind, seed, choice).strip()
                    except subprocess.CalledProcessError as error:
                        if error.returncode != 4:
                            raise
                print(kind, seed, elapsed, result.get("prompt_eval_count"), result.get("eval_count"),
                      choice, outcome, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--local", action="store_true")
    args = parser.parse_args()
    cases = []
    for seed in range(731, 734):
        for kind in ("routine", "interrupt"):
            prompt, *choices = scenario(kind, seed).splitlines()
            print(kind, seed, scenario(kind, seed, "offline").strip())
            cases.append((kind, seed, prompt, choices))
    if args.local:
        folder = Path("Saved/Routing") / uuid.uuid4().hex
        folder.mkdir(parents=True)
        compare(cases, folder)
