"""Run from the root after compiling Scenario.cpp. Default is rules only."""
import argparse
from contextlib import redirect_stdout
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import time
import uuid

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Inference"))
from Probe import MODEL, request, server, unique_fields

LOCAL = (MODEL, "qwen3-vl:4b")
SLUG = "gpt-6-luna"
HOST = "ChatGPT / " + SLUG


def scenario(kind, seed, *action):
    return subprocess.check_output(["Intermediate/Scenario.exe", kind, str(seed), *action],
                                   text=True, encoding="utf8")


def payload(prompt, choices, serial):
    fields = dict(actor=dict(type="integer", const=1),
                  decision=dict(type="integer", const=serial),
                  choice=dict(type="string", enum=choices))
    schema = dict(type="object", required=list(fields), additionalProperties=False,
                  properties=fields)
    return dict(stream=False, think=False, keep_alive="10m", format=schema,
                system="Choose one available choice for this settler. Prioritize immediate survival. "
                       "Reply with JSON containing only actor, decision and choice.",
                prompt=f"Actor 1 decision {serial}. {prompt}",
                options=dict(num_ctx=8192, num_predict=320, temperature=.72,
                             top_k=20, top_p=.95, seed=731))


def bridge(argument):
    result = subprocess.run([str(Path(os.environ["ProgramFiles"]) / "nodejs/node.exe"),
                             "Config/ChatGPT.cjs", argument], capture_output=True,
                            encoding="utf8", timeout=120, check=True)
    data = json.loads(result.stdout, object_pairs_hook=unique_fields)
    if not isinstance(data, dict):
        raise ValueError("Invalid bridge response")
    return data


def generate(port, folder, model, body):
    if model != HOST:
        return request(port, "/api/generate", dict(body, model=model))
    path = folder / (uuid.uuid4().hex + ".json")
    try:
        path.write_text(json.dumps(dict(body, model=HOST)), encoding="utf8")
        return bridge(str(path))
    finally:
        path.unlink(missing_ok=True)


def decode(result, model, fields):
    if model != HOST and result.get("done_reason") != "stop":
        return None
    raw = result.get("response")
    if not isinstance(raw, str):
        return None
    try:
        reply = json.loads(raw, object_pairs_hook=unique_fields)
    except (ValueError, RecursionError):
        return None
    if not isinstance(reply, dict) or reply.keys() != fields.keys():
        return None
    for key in ("actor", "decision"):
        if type(reply[key]) is not int or reply[key] != fields[key]["const"]:
            return None
    if reply["choice"] in fields["choice"]["enum"]:
        return reply["choice"]


def measure(port, folder, model, digest, kind, seed, body):
    start = time.perf_counter()
    try:
        result = generate(port, folder, model, body)
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        # Keep the failed dispatch visible and never retry or expose provider output.
        result = {}
        failure = type(error).__name__
    else:
        failure = None
    elapsed = round(1000 * (time.perf_counter() - start), 2)
    choice = decode(result, model, body["format"]["properties"])
    outcome = "invalid"
    if choice:
        try:
            outcome = scenario(kind, seed, choice).strip()
        except subprocess.CalledProcessError as error:
            if error.returncode != 4:
                raise
            outcome = "rejected"
    applied = int(outcome in ("eat", "other"))
    fingerprint = hashlib.sha256(json.dumps(body, sort_keys=True).encode()).hexdigest()
    print(json.dumps(dict(kind=kind, seed=seed, model=model, digest=digest, request_sha256=fingerprint,
                          eligible=1, applied=applied, valid=bool(applied), ms=elapsed,
                          input_tokens=result.get("prompt_eval_count"), output_tokens=result.get("eval_count"),
                          cost_usd=result.get("cost_usd"), choice=choice, outcome=outcome, error=failure)),
          flush=True)
    return failure is None


def compare(cases, folder, hosted):
    # Probe prints its startup version. Keep it separate from the case records.
    output = sys.stdout
    with redirect_stdout(sys.stderr), server("ollama", folder, None) as (port, _), redirect_stdout(output):
        installed = {item["name"]: item["digest"] for item in request(port, "/api/tags")["models"]}
        if not all(installed.get(model) for model in LOCAL):
            raise RuntimeError("Both local models must be installed")
        models = bridge("list").get("models") if hosted else []
        if hosted and (not isinstance(models, list) or SLUG not in models):
            raise RuntimeError("Exact Luna model unavailable")
        warmup = payload("Warm up. Available choices: rest:0", ["rest:0"], 0)
        for model in LOCAL:
            generate(port, folder, model, warmup)
            for case in cases:
                if not measure(port, folder, model, installed[model], *case):
                    raise RuntimeError("Local request failed")
    if hosted:
        for case in cases:
            if not measure(None, folder, HOST, None, *case):
                raise RuntimeError("Hosted request failed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument("--local", action="store_true")
    parser.add_argument("--hosted-luna", action="store_true")
    args = parser.parse_args()
    if args.hosted_luna and not args.local:
        parser.error("--hosted-luna requires --local")
    cases = []
    for seed in range(731, 734):
        for kind in ("routine", "interrupt"):
            prompt, *choices = scenario(kind, seed).splitlines()
            outcome = scenario(kind, seed, "offline").strip()
            print(json.dumps(dict(kind=kind, seed=seed, model="rules", outcome=outcome)), flush=True)
            cases.append((kind, seed, payload(prompt, choices, len(cases) + 1)))
    if args.local:
        folder = Path("Saved/Routing") / uuid.uuid4().hex
        folder.mkdir(parents=True)
        compare(cases, folder, args.hosted_luna)
