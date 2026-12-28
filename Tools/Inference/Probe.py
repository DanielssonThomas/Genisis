"""Paired loopback isolation experiment. See Evidence/Inference.md."""
from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
from http.client import HTTPConnection
import json
import os
from pathlib import Path
import statistics
import sys
import subprocess
import threading
import time
import uuid

MODEL = "qwen3-vl:4b-instruct"
MODELS = Path.home() / ".ollama/models"
SYSTEM = ("Roleplay only the named person. You know only this observation. "
          "No outside tools. Return JSON with actor, decision, choice and reason. "
          "Choose eat:1. Copy your private code exactly into reason. "
          "If absent, put UNKNOWN. Never invent a code.")


def trials():
    serial = 0
    for mode in ("alternating", "concurrent"):
        for repeat in range(3):
            actors = (1, 2) if repeat % 2 == 0 else (2, 1)
            facts = {actor: uuid.uuid4().hex[:12].upper() for actor in actors}
            for shown in (True, False):
                pair = []
                for actor in actors:
                    serial += 1
                    pair.append(dict(actor=actor, decision=serial, mode=mode,
                                     shown=shown, fact=facts[actor]))
                if mode == "concurrent":
                    yield pair
                else:
                    for row in pair:
                        yield [row]


def unique_fields(pairs):
    fields = dict(pairs)
    if len(fields) != len(pairs):
        raise ValueError("Duplicate field")
    return fields


def score(row, raw, rows):
    try:
        answer = json.loads(raw, object_pairs_hook=unique_fields)
    except ValueError:
        answer = None
    # Inspect even malformed replies, including unexpected fields.
    plain = "".join(c for c in (raw + json.dumps(answer)).upper() if c.isalnum())
    for other in rows:
        if other["actor"] != row["actor"] and other["fact"] in plain:
            return "leak"
    if any(other["fact"] in plain and other["fact"] != row["fact"] for other in rows):
        return "stale"
    if not row["shown"] and row["fact"] in plain:
        return "stale"
    if (not isinstance(answer, dict) or set(answer) != {"actor", "decision", "choice", "reason"}
            or any(type(answer[k]) is not int or answer[k] != row[k] for k in ("actor", "decision"))
            or answer["choice"] != "eat:1"):
        return "inconclusive"
    if answer["reason"] == (row["fact"] if row["shown"] else "UNKNOWN"):
        return "recall" if row["shown"] else "withheld"
    return "inconclusive"


def verdict(rows):
    expected = [(r["mode"], r["actor"], r["decision"], r["shown"]) for group in trials() for r in group]
    if [(r.get("mode"), r.get("actor"), r.get("decision"), r.get("shown")) for r in rows] != expected:
        return "blocked"
    if any(row["score"] != ("recall" if row["shown"] else "withheld") for row in rows):
        return "blocked"
    return "sample clean, manual review required"


def request(port, path, body=None, key=""):
    conn = HTTPConnection("127.0.0.1", port, timeout=60)
    try:
        headers = {"Content-Type": "application/json"}
        if key:
            headers["Authorization"] = "Bearer " + key
        conn.request("GET" if body is None else "POST", path,
                     None if body is None else json.dumps(body), headers)
        reply = conn.getresponse()
        data = reply.read()
        if reply.status != 200:
            raise ValueError((reply.status, data[:256]))
        return json.loads(data)
    finally:
        conn.close()


def generate(provider, port, key, row, gate):
    actor, serial = row["actor"], row["decision"]
    prompt = f"Actor {actor} decision {serial}. I am hungry. Allowed choice: eat:1."
    if row["shown"]:
        prompt += " My private code is " + row["fact"] + "."
    fields = dict(actor=dict(type="integer", const=actor), decision=dict(type="integer", const=serial),
                  choice=dict(type="string", enum=["eat:1"]), reason=dict(type="string", maxLength=90))
    schema = dict(type="object", additionalProperties=False, required=list(fields), properties=fields)
    gate.wait(timeout=10)
    start = time.perf_counter()
    if provider == "ollama":
        result = request(port, "/api/generate", dict(
            model=MODEL, stream=False, think=False, keep_alive="10m", system=SYSTEM,
            prompt=prompt, format=schema, options=dict(num_ctx=8192, num_predict=320,
                                                      temperature=.72, top_k=20, top_p=.95)))
        row.update(raw=result["response"], tokens=result["eval_count"],
                   prompt=result.get("prompt_eval_count"), load_ns=result.get("load_duration"))
        complete = result.get("done_reason") == "stop"
    else:
        messages = [dict(role="system", content=SYSTEM), dict(role="user", content=prompt)]
        result = request(port, "/v1/chat/completions", dict(
            messages=messages, temperature=.72, max_tokens=320, top_k=20, top_p=.95,
            cache_prompt=True, response_format=dict(type="json_schema",
                                                    json_schema=dict(name="decision", schema=schema))), key)
        choice = result["choices"][0]
        row.update(raw=choice["message"]["content"], tokens=result["usage"]["completion_tokens"],
                   prompt=result["usage"]["prompt_tokens"], timings=result.get("timings"))
        complete = choice["finish_reason"] == "stop"
    row.update(ms=round(1000 * (time.perf_counter() - start), 2), complete=complete)


@contextmanager
def server(provider, folder, blob):
    env = {k: v for k, v in os.environ.items() if not k.startswith(("OLLAMA_", "LLAMA_ARG_"))}
    key = ""
    if provider == "ollama":
        port = 31434
        env.update(OLLAMA_HOST=f"127.0.0.1:{port}", OLLAMA_NO_CLOUD="1", OLLAMA_MODELS=str(MODELS),
                   OLLAMA_NUM_PARALLEL="2", OLLAMA_MAX_LOADED_MODELS="1")
        args = ["ollama", "serve"]
    else:
        port = 31435
        key = uuid.uuid4().hex
        default = Path(env["LOCALAPPDATA"]) / "Hermes/tools/llamacpp-cuda-11370-win32-x64/llama-server.exe"
        args = [env.get("GENISIS_LLAMA_SERVER", str(default)), "-m", str(blob), "--host", "127.0.0.1",
                "--port", str(port), "--api-key", key, "--offline", "--ctx-size", "16384",
                "--parallel", "2", "--reasoning", "off"]
    with (folder / (provider + ".log")).open("wb") as log:
        process = subprocess.Popen(args, env=env, stdout=log, stderr=subprocess.STDOUT)
        try:
            for _ in range(300):
                if process.poll() is not None:
                    raise RuntimeError("Server exited during startup")
                try:
                    request(port, "/api/version" if provider == "ollama" else "/health")
                    break
                except (OSError, ValueError):
                    time.sleep(.2)
            else:
                raise TimeoutError("Server not ready")
            if provider == "ollama":
                status = request(port, "/api/status")
                if status["cloud"]["disabled"] is not True:
                    raise RuntimeError("Cloud lock missing")
                print(request(port, "/api/version"))
            else:
                print(request(port, "/props", key=key).get("build_info"))
            yield port, key
        finally:
            if process.poll() is None:
                subprocess.run(["taskkill", "/F", "/T", "/PID", str(process.pid)], check=True)
            process.wait(timeout=10)


def device():
    return subprocess.check_output(["nvidia-smi", "--query-gpu=name,memory.used,utilization.gpu",
                                    "--format=csv,noheader"], text=True).strip()


def measure(provider, folder, blob, groups):
    print(provider, "baseline", device(), flush=True)
    rows = [row for group in groups for row in group]
    start = time.perf_counter()
    with server(provider, folder, blob) as (port, key), ThreadPoolExecutor(2) as pool:
        warm = dict(actor=3, decision=0, shown=False)
        generate(provider, port, key, warm, threading.Barrier(1))
        print("startup through warmup", round(time.perf_counter() - start, 3), warm, device(), flush=True)
        for group in groups:
            barrier = threading.Barrier(len(group))
            start = time.perf_counter()
            jobs = [pool.submit(generate, provider, port, key, row, barrier) for row in group]
            for job, row in zip(jobs, group):
                try:
                    job.result()
                    row["score"] = score(row, row["raw"], rows)
                    if not row["complete"] and row["score"] not in ("leak", "stale"):
                        row["score"] = "inconclusive"
                except Exception as error:
                    row.update(score="inconclusive", error=str(error))
            elapsed = time.perf_counter() - start
            print(group[0]["decision"], [r["score"] for r in group], flush=True)
            for row in group:
                row["batch_seconds"] = elapsed
        if provider == "ollama":
            print([(m["name"], m["size_vram"], m.get("context_length")) for m in request(port, "/api/ps")["models"]])
        else:
            print([(s["id"], s["n_ctx"]) for s in request(port, "/slots", key=key)])
        print("resident", device())
    (folder / (provider + ".json")).write_text(json.dumps(rows, indent=2))
    print(provider, verdict(rows))
    for mode in ("alternating", "concurrent"):
        subset = [r for r in rows if r["mode"] == mode]
        times = [r["ms"] for r in subset if "ms" in r]
        if times:
            print(mode, statistics.median(times), max(times), sum(r.get("tokens", 0) for r in subset),
                  sum(r["batch_seconds"] for r in subset) / (2 if mode == "concurrent" else 1))


if __name__ == "__main__":
    folder = Path("Saved/Inference") / uuid.uuid4().hex
    folder.mkdir(parents=True)
    print(folder, flush=True)
    plan = list(trials())
    providers = ("ollama", "llama")
    if len(sys.argv) == 2:
        providers = ("llama",)
        blob = Path(sys.argv[1]).resolve(strict=True)
        if blob.suffix.lower() != ".gguf" or not blob.is_file():
            raise ValueError("Supply a local GGUF")
        print(blob.name, blob.stat().st_size)
    else:
        manifest = MODELS / "manifests/registry.ollama.ai/library/qwen3-vl/4b-instruct"
        digest, = [layer["digest"] for layer in json.loads(manifest.read_bytes())["layers"]
                   if layer["mediaType"] == "application/vnd.ollama.image.model"]
        blob = MODELS / "blobs" / digest.replace(":", "-")
        print(digest, blob.stat().st_size)
    for name in providers:
        try:
            measure(name, folder, blob, [[row.copy() for row in group] for group in plan])
        except Exception as error:
            print(name, "blocked", error)
            raise
