"""Run with python Tools/Release/FrameReportTest.py."""
import csv
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from FrameReport import summarize


def row(phase, wall, frame='', **changes):
    return dict(dict(phase=phase, wall_s=wall, world_s=10, calls=20, decisions=3,
                     accepted=2, requests=4, errors=1, speed=5, frame_ms=frame,
                     game_ms=0, render_ms='', gpu_ms=-1, rss_mib=42, ram_free_mib='',
                     vram_mib=-1, vram_free_mib='', sim_ms=0, visual_ms=0,
                     actor_ms=0, loads=7, extra='ignored'), **changes)


class FrameReportTest(unittest.TestCase):
    def capture(self, *rows):
        folder = Path(__file__).resolve().parents[2] / 'Intermediate'
        folder.mkdir(exist_ok=True)
        temp = tempfile.TemporaryDirectory(dir=folder)
        self.addCleanup(temp.cleanup)
        path = Path(temp.name) / 'frames.csv'
        with path.open('w', encoding='utf-8', newline='') as stream:
            writer = csv.DictWriter(stream, fieldnames=rows[0])
            writer.writeheader()
            writer.writerows(rows)
        return path

    def test_stalled_clock(self):
        path = self.capture(row('warmup', 0, 900), row('base', 2, 800),
                            row('sample', 2.01, 10), row('sample', 2.02, 10, gpu_ms=0))
        report = summarize(path)
        self.assertEqual(report['frames'], 2)
        self.assertEqual(report['delivered_fraction'], 0)
        self.assertEqual(report['frame_ms']['max'], 10)
        for key in ('gpu_ms', 'game_ms', 'render_ms', 'vram_mib'):
            self.assertEqual(report[key]['n'], 0)
            self.assertIsNone(report[key]['median'])
        self.assertEqual(report['sim_ms']['median'], 0)
        output = subprocess.check_output([sys.executable, Path(__file__).with_name('FrameReport.py'), path])
        self.assertEqual(json.loads(output), report)
        json.dumps(report, allow_nan=False)

    def test_outlier(self):
        samples = [row('sample', i, i, rss_mib=i) for i in range(1, 100)]
        samples.append(row('sample', 100, 1000, rss_mib=100, world_s=410, calls=620, loads=9,
                           accepted=3, decisions=5, errors=3, requests=9, gpu_ms=4))
        report = summarize(self.capture(row('base', 0), *samples))
        self.assertEqual(report['frame_ms'], dict(n=100, median=50.5, p95=95, p99=99, max=1000))
        self.assertEqual(report['rss_mib'], dict(n=100, median=50.5, first=1, last=100, min=1, max=100))
        self.assertEqual(report['deltas'], dict(world_s=400, calls=600, loads=2, accepted=1,
                                                decisions=2, errors=2, requests=5))
        self.assertEqual(report['steps_per_s'], 6)
        self.assertEqual(report['delivered_fraction'], .8)
        self.assertEqual(report['over_33_333_ms'], 67)
        self.assertEqual(report['over_50_ms'], 50)
        self.assertEqual([f['wall_s'] for f in report['top_frames']], [100, 99, 98, 97, 96])
        self.assertEqual(report['top_frames'][0]['loads'], 2)

    def test_invalid(self):
        base = row('base', 1)
        sample = row('sample', 2, 10)
        for rows in ([base], [sample], [base, base, sample], [base, sample, base],
                     [base, sample, row('sample', 1.5, 5)]):
            with self.assertRaises(ValueError):
                summarize(self.capture(*rows))
        for key, value in dict(speed=2, calls=19, errors=1.5, wall_s=1, gpu_ms='nan',
                               frame_ms='inf', loads=-1).items():
            with self.subTest(key=key), self.assertRaises(ValueError):
                summarize(self.capture(base, {**sample, key: value}))


if __name__ == '__main__':
    unittest.main()
