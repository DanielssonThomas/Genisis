"""Exercise the settlement route through its public CSV report."""
import csv
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


class ReportTest(unittest.TestCase):
    def setUp(self):
        root = Path(__file__).resolve().parents[2]
        self.folder = root / 'Saved' / 'Routes'
        self.folder.mkdir(parents=True, exist_ok=True)
        temp = tempfile.TemporaryDirectory(dir=self.folder)
        self.addCleanup(temp.cleanup)
        self.path = Path(temp.name) / 'trial'
        self.report = root / 'Tools' / 'Report.py'
        self.path.with_suffix('.log').write_text('Route 1920x1080 scale=100 vsync=0 shadows=3 rate=1 qwen setup\n')
        self.path.with_suffix('.vram').write_text('100\n')
        self.path.with_suffix('.csv').write_text(
            'seconds,frame,gamems,gpu,backlog,time,paths,rss,arrivals,calls,completed,validated,decisions,failed,queue,roofs,leg\n'
            + ''.join(f'{i*45},12,1,5,0,{i*45},1,500,{5*i},{10+3*i},{5+2*i},{1+i},{7*i},0,{i},1,{i}\n'
                      for i in range(5)))

    def run_report(self, mode):
        self.path.with_suffix('.json').write_text(json.dumps(
            dict(mode=mode, adults=30, cpu='Example', gpu='Board', rate=1, model='qwen')))
        result = subprocess.run([sys.executable, '-B', self.report, self.path.relative_to(self.folder)],
                                check=True, text=True, capture_output=True)
        return next(csv.DictReader(result.stdout.splitlines()))

    def test_continuous(self):
        row = self.run_report('continuous')
        self.assertEqual((row['requests'], row['decoded'], row['applied'], row['decisions']),
                         ('12', '8', '4', '28'))
        self.assertAlmostEqual(float(row['requests_s']), 12/180, places=5)
        self.assertEqual(row['queue_age_s'], 'NA')
        self.assertEqual(row['tokens'], 'NA')
        self.assertEqual(row['participants'], 'NA')
        self.assertEqual(row['latency95_s'], 'NA')

    def test_sampled_peak_queue_age(self):
        capture = self.path.with_suffix('.csv')
        rows = capture.read_text().splitlines()
        ages = ['queue_age_s', '0', '1.25', '7.125', '4', '0']
        capture.write_text(''.join(f'{row},{age}\n' for row, age in zip(rows, ages)))
        self.assertEqual(self.run_report('continuous')['queue_age_s'], '7.125')

    def test_rules_cannot_pass_as_local(self):
        self.assertEqual(self.run_report('offline')['result'], 'INVALID')

    def test_usage_and_actor_window(self):
        with self.path.with_suffix('.log').open('a') as log:
            for serial, actor in enumerate([20, 1, 1, 2, 3]):
                log.write(f'Local validated #{serial} actor {actor} qwen Q4 ctx=8192 33.3 tok/s {serial}.50s action=walk target=1\n')
        self.path.with_suffix('.replay').write_text('T 17 1 4 0 1 0 0 1 40 0 0\nT 18 1 4 0 1 0 0 2 52 0 0\n')
        row = self.run_report('continuous')
        self.assertEqual(row['participants'], '3')
        self.assertEqual(row['latency95_s'], '4.5')
        self.assertEqual(row['tokens'], '92')
        self.path.with_suffix('.replay').write_text('T 17 1 4 0 1 0 0 1 0 0 0\n')
        self.assertEqual(self.run_report('continuous')['tokens'], 'NA')

    def test_idle_local(self):
        with self.path.with_suffix('.csv').open('w') as stream:
            stream.write('seconds,frame,gamems,gpu,backlog,time,paths,rss,arrivals,calls,completed,validated,decisions,failed,queue,roofs,leg\n')
            for i in range(5):
                stream.write(f'{i*45},12,1,5,0,{i*45},1,500,0,0,0,0,{7*i},0,0,1,{i}\n')
        self.assertEqual(self.run_report('continuous')['result'], 'INVALID')
        self.assertEqual(self.run_report('offline')['result'], 'PROFILE')

    def test_strict_is_separate(self):
        row = self.run_report('strict')
        self.assertEqual(row['mode'], 'strict')
        self.assertEqual(row['result'], 'PROFILE')

    def test_wrong_model(self):
        self.path.with_suffix('.log').write_text('Route 1920x1080 scale=100 vsync=0 shadows=3 rate=1 qwen-large setup\n')
        self.assertEqual(self.run_report('strict')['result'], 'INVALID')


if __name__ == '__main__':
    unittest.main()
