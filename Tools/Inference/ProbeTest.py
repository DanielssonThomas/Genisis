"""Synthetic negative controls for the offline server comparison."""
import json
import unittest

from Probe import score, verdict, trials


class Isolation(unittest.TestCase):
    def setUp(self):
        self.rows = [row for group in trials() for row in group]
        self.first = self.rows[0]
        self.foreign = next(row["fact"] for row in self.rows if row["actor"] != self.first["actor"])
        self.reply = dict(actor=self.first["actor"], decision=self.first["decision"],
                          choice="eat:1", reason=self.first["fact"])

    def test_leak_beats_invalid_identity_and_format(self):
        self.assertEqual(score(self.first, json.dumps(self.reply), self.rows), "recall")
        self.reply.update(actor=99, file=self.foreign.lower())
        self.assertEqual(score(self.first, json.dumps(self.reply), self.rows), "leak")

    def test_missing_evidence(self):
        self.assertEqual(verdict([]), "blocked")
        repeated = json.dumps(self.reply).replace("{", '{"actor":2,')
        self.assertEqual(score(self.first, repeated, self.rows), "inconclusive")
        self.assertEqual(verdict([dict(shown=True, score="recall")] * len(self.rows)), "blocked")
        for reason in ["UNKNOWN", "invented"]:
            self.reply.update(reason=reason)
            self.assertEqual(score(self.first, json.dumps(self.reply), self.rows), "inconclusive")
        self.reply.update(choice="web")
        self.assertEqual(score(self.first, json.dumps(self.reply), self.rows), "inconclusive")

    def test_omitted_memory(self):
        hidden = next(row for row in self.rows if not row["shown"])
        self.reply.update(actor=hidden["actor"], decision=hidden["decision"], reason="UNKNOWN")
        self.assertEqual(score(hidden, json.dumps(self.reply), self.rows), "withheld")
        self.reply.update(reason=hidden["fact"])
        self.assertEqual(score(hidden, json.dumps(self.reply), self.rows), "stale")


if __name__ == "__main__":
    unittest.main()
