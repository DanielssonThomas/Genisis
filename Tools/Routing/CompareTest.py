"""Offline route controls. Compile Scenario.cpp first. Never launch a provider."""
import contextlib
import io
import json
from pathlib import Path
import subprocess
import runpy
import sys

import unittest
from unittest.mock import patch

import Compare
import Probe

CASES = [(kind, seed) for seed in range(731, 734) for kind in ("routine", "interrupt")]
LOCAL = (Compare.MODEL, "qwen3-vl:4b")
HOST = "ChatGPT / gpt-6-luna"
RUN = subprocess.run


class Routing(unittest.TestCase):
    def setUp(self):
        self.calls = []
        self.paths = []
        self.models = ["gpt-6-luna"]
        self.failure = None
        self.tags = list(LOCAL)

    def answer(self, body):
        self.calls.append(body)
        fields = body["format"]["properties"]
        values = {key: fields[key]["const"] for key in ("actor", "decision")}
        values["choice"] = fields["choice"]["enum"][0]
        reply = dict(response=json.dumps(values), done_reason="stop",
                     prompt_eval_count=123, eval_count=8)
        if self.failure and values["decision"] != 0:
            self.failure(values, reply)
        return reply

    def request(self, port, path, body=None):
        if path == "/api/tags":
            return dict(models=[dict(name=name, digest="a" * 64) for name in self.tags])
        self.assertEqual(path, "/api/generate")
        return self.answer(body)

    def run_process(self, args, **kwargs):
        if args[0] == "Intermediate/Scenario.exe":
            return RUN(args, **kwargs)
        self.assertEqual(Path(args[1]).as_posix(), "Config/ChatGPT.cjs")
        if args[2] == "list":
            result = dict(models=self.models, hermes=[])
        else:
            path = Path(args[2])
            self.paths.append(path)
            body = json.loads(path.read_text(encoding="utf8"))
            self.assertEqual(body["model"], HOST)
            result = self.answer(body)
            result.pop("done_reason", None)
        return subprocess.CompletedProcess(args, 0, json.dumps(result), "")

    def compare(self, *flags):
        output = io.StringIO()
        with contextlib.redirect_stdout(output),\
                patch.object(Probe, "server", return_value=contextlib.nullcontext((1, None))) as self.server,\
                patch.object(Probe, "request", self.request),\
                patch.object(subprocess, "run", self.run_process),\
                patch.object(sys, "argv", ["Compare.py", *flags]):
            runpy.run_module("Compare", run_name="__main__")
            if not flags:
                self.server.assert_not_called()

        return [json.loads(line) for line in output.getvalue().splitlines()]

    def test_rules_only(self):
        rows = self.compare()
        self.assertFalse(self.calls)
        self.assertEqual([(r["kind"], r["seed"]) for r in rows], CASES)
        for row in rows:
            self.assertEqual(row["outcome"], "hunger 0 models 0")

    def test_requires_exact_opt_in(self):
        for flags in (("--hosted-luna",), ("--local", "--hosted-lun"), ("--loc",)):
            with self.subTest(flags=flags), contextlib.redirect_stderr(io.StringIO()), \
                    patch.object(self, "run_process") as process, patch.object(self, "request") as request:
                with self.assertRaises(SystemExit) as rejected:
                    self.compare(*flags)
                self.assertEqual(rejected.exception.code, 2)
                self.server.assert_not_called()
                request.assert_not_called()
                process.assert_not_called()
                self.assertFalse(self.calls)
                self.assertFalse(self.paths)

    def test_provider_identity(self):
        for self.models in ([], ["gpt-6-luna-preview"], ["gpt-6-sol"]):
            with self.assertRaises(RuntimeError):
                self.compare("--local", "--hosted-luna")
            self.assertFalse(self.paths)
        self.tags.pop()
        with self.assertRaises(RuntimeError):
            self.compare("--local", "--hosted-luna")
        self.assertFalse(self.paths)

    def test_matched_requests(self):
        menus = {(kind, seed): RUN(["Intermediate/Scenario.exe", kind, str(seed)],
                                   capture_output=True, text=True, encoding="utf8",
                                   check=True).stdout.splitlines()[1:]
                 for kind, seed in CASES}
        rows = self.compare("--local", "--hosted-luna")
        self.assertEqual(len(self.paths), 6)
        self.assertFalse(any(path.exists() for path in self.paths))
        inputs = []
        for model in (*LOCAL, HOST):
            calls = [b for b in self.calls if b["model"] == model]
            measured = calls if model == HOST else calls[1:]
            self.assertEqual(len(measured), 6)
            inputs.append([(b["system"], b["prompt"], b["format"]) for b in measured])
            records = [r for r in rows if r["model"] == model]
            self.assertEqual([(r["kind"], r["seed"]) for r in records], CASES)
            for row, body in zip(records, measured):
                choices = body["format"]["properties"]["choice"]["enum"]
                self.assertEqual(len(choices), 26 if row["kind"] == "routine" else 2)
                self.assertEqual(choices, menus[(row["kind"], row["seed"])])
                self.assertEqual((row["eligible"], row["applied"], row["valid"]), (1, 1, True))
                self.assertEqual((row["input_tokens"], row["output_tokens"]), (123, 8))
                self.assertGreaterEqual(row["ms"], 0)
                self.assertIn(row["outcome"], ("eat", "other"))
        self.assertEqual(inputs[0], inputs[1])
        self.assertEqual(inputs[0], inputs[2])

    def test_invalid_is_never_applied(self):
        def corrupt(values, reply):
            index = values["decision"] - 1
            if index == 0:
                values["actor"] = True
            elif index == 1:
                values["decision"] += 1
            elif index == 2:
                values["choice"] = "offline"
            elif index == 3:
                values["extra"] = "private"
            elif index == 4:
                reply["response"] = json.dumps(values).replace("{", '{"actor":1,')
                return
            else:
                self.assertEqual(index, 5)
                reply.clear()
                reply["diagnostic"] = "private"
                return
            reply["response"] = json.dumps(values)

        self.failure = corrupt
        rows = self.compare("--local", "--hosted-luna")
        self.assertEqual(len(self.paths), 6)
        self.assertFalse(any(path.exists() for path in self.paths))
        for model in (*LOCAL, HOST):
            decisions = [b["format"]["properties"]["decision"]["const"]
                         for b in self.calls if b["model"] == model]
            self.assertEqual(decisions, list(range(1 if model == HOST else 0, 7)))
            records = [r for r in rows if r["model"] == model]
            self.assertEqual(len(records), 6)
            self.assertEqual([(r["kind"], r["seed"]) for r in records], CASES)
            for row in records:
                self.assertIsNone(row["choice"])
                self.assertEqual(row["outcome"], "invalid")
                self.assertEqual((row["eligible"], row["applied"], row["valid"]), (1, 0, False))
                self.assertNotIn("private", json.dumps(row))
            for row in records[:-1]:
                self.assertEqual((row["input_tokens"], row["output_tokens"]), (123, 8))
            self.assertIsNone(records[-1]["output_tokens"])
            self.assertIsNone(records[-1]["input_tokens"])


if __name__ == "__main__":
    unittest.main()
