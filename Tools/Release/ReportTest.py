"""Exercise the settlement route through its public CSV report."""
import csv
import json
from pathlib import Path
from shutil import copyfile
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

    def record_window(self, masks, applied=(20, 1, 1, 2, 3)):
        capture = self.path.with_suffix('.csv')
        rows = capture.read_text().splitlines()
        # The flight ends after 8.125 s of waiting, before the next draw.
        suffix = ['queue_age_s,queue_peak_s,eligible_mask', '7.999,7.999', '8.02,8.02',
                  '2,8.125', '0,2.1', '0,0']
        capture.write_text(rows[0] + ',' + suffix[0] + '\n' + ''.join(
            f'{row},{age},{mask}\n' for row, age, mask in zip(rows[1:], suffix[1:], masks)))
        with self.path.with_suffix('.log').open('a') as log:
            for serial, actor in enumerate(applied):
                log.write(f'Local validated #{serial} actor {actor} qwen Q4 ctx=8192 33.3 tok/s 1.50s action=walk target=1\n')

    def test_window(self):
        self.record_window([1, 3, 7, 7, 15])
        row = self.run_report('continuous')
        self.assertEqual(row['queue_age_s'], '8.125')
        self.assertEqual((row['eligible'], row['participants'], row['participation_pct']), ('4', '3', '75.0'))

    def test_missing_evidence(self):
        self.record_window([1, 3, 7, 7, 15])
        path = self.path.with_suffix('.csv')
        original = path.read_text()
        for bad in ['nan', '-1', '1.999', 'missing']:
            path.write_text(original.replace('2,8.125,7', f'2,{bad},7'))
            row = self.run_report('strict')
            self.assertEqual((row['queue_age_s'], row['result']), ('NA', 'INVALID'))
        path.write_text(original.replace('2,8.125,7', '2,8.125,'))
        self.assertEqual(self.run_report('strict')['result'], 'INVALID')
        path.write_text('\n'.join(line.rsplit(',', 1)[0] for line in original.splitlines()))
        row = self.run_report('strict')
        self.assertEqual((row['eligible'], row['participation_pct'], row['result']), ('NA', 'NA', 'INVALID'))

    def test_new_capture_needs_roster_evidence(self):
        self.record_window([1, 3, 7, 7, 15])
        self.path.with_suffix('.json').write_text('{}')
        result = subprocess.run([sys.executable, '-B', self.report, self.path.relative_to(self.folder)],
                                check=True, text=True, capture_output=True)
        row = next(csv.DictReader(result.stdout.splitlines()))
        self.assertEqual((row['eligible'], row['participation_pct'], row['result']), ('NA', 'NA', 'INVALID'))

    def test_packaged_window_without_sidecar(self):
        # The public CLI recognizes packaged runs by bare name. Isolate that root too.
        root = self.path.parent
        report = root / 'Tools' / 'Report.py'
        report.parent.mkdir()
        copyfile(self.report, report)
        routes = root / 'Saved' / 'Routes'
        routes.mkdir(parents=True)
        self.record_window([1, 3, 7, 7, 15])
        log = self.path.with_suffix('.log').read_text().replace('shadows=3', 'shadows=1')
        for name, result in [('before', 'PROFILE'), ('rules-1-1', 'REVIEW'), ('test', 'PROFILE'),
                             ('continuous', 'INVALID')]:
            path = routes / name
            capture = self.path.with_suffix('.csv').read_text()
            if name in ('before', 'rules-1-1'):
                rows = [line.split(',') for line in capture.splitlines()]
                for row in rows[1:]:
                    row[8:12] = ['0'] * 4
                    row[14] = row[-3] = row[-2] = row[-1] = '0'
                capture = ''.join(','.join(row) + '\n' for row in rows)
            path.with_suffix('.csv').write_text(capture)
            path.with_suffix('.vram').write_text('100\n')
            for size in ('30', '31', 'unknown'):
                with self.subTest(name=name, size=size):
                    content = log if name in ('test', 'continuous') else log.splitlines()[0] + '\n'
                    path.with_suffix('.log').write_text(content + f'Route adults={size}\n')
                    run = subprocess.run([sys.executable, '-B', report, name],
                                         check=True, text=True, capture_output=True)
                    row = next(csv.DictReader(run.stdout.splitlines()))
                    self.assertEqual(row['result'], result if size == '30' else 'INVALID')
                    if name == 'test' and size == '30':
                        self.assertEqual((row['eligible'], row['participants']), ('4', '3'))

    def test_incomplete_window(self):
        self.record_window([1, 3, 7, 7, 15], (20, 1, 2))
        row = self.run_report('strict')
        self.assertEqual(row['participants'], 'NA')
        self.assertEqual(row['participation_pct'], 'NA')
        self.assertEqual(row['result'], 'INVALID')

    def test_nonmember_acceptance(self):
        self.record_window([1, 3, 7, 7, 15], (20, 1, 2, 3, 5))
        row = self.run_report('continuous')
        self.assertEqual(row['participation_pct'], 'NA')
        self.assertEqual(row['result'], 'INVALID')

    def test_invalid_window(self):
        self.record_window([1, 3, 7, 3, 15])
        self.assertEqual(self.run_report('continuous')['result'], 'INVALID')

    def test_rules_cannot_pass_as_local(self):
        self.assertEqual(self.run_report('offline')['result'], 'INVALID')

    def test_usage_and_actor_window(self):
        with self.path.with_suffix('.log').open('a') as log:
            for serial, actor in enumerate([20, 1, 1, 2, 3]):
                log.write(f'Local validated #{serial} actor {actor} qwen Q4 ctx=8192 33.3 tok/s {serial}.50s action=walk target=1\n')
        self.path.with_suffix('.replay').write_text('T 17 1 4 0 1 0 0 1 40 0 0\nT 18 1 4 0 1 0 0 2 52 0 0\n')
        row = self.run_report('continuous')
        self.assertEqual(row['participants'], '3')
        self.assertEqual((row['eligible'], row['participation_pct']), ('NA', 'NA'))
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
        self.record_window([0]*5, ())
        row = self.run_report('offline')
        self.assertEqual((row['eligible'], row['participants'], row['participation_pct']), ('0', '0', 'NA'))
        self.assertEqual(row['result'], 'PROFILE')

    def test_strict_is_separate(self):
        row = self.run_report('strict')
        self.assertEqual(row['mode'], 'strict')
        self.assertEqual(row['result'], 'PROFILE')

    def test_wrong_model(self):
        self.path.with_suffix('.log').write_text('Route 1920x1080 scale=100 vsync=0 shadows=3 rate=1 qwen-large setup\n')
        self.assertEqual(self.run_report('strict')['result'], 'INVALID')


if __name__ == '__main__':
    from RendererAnalysisTest import RendererAnalysisTest
    from SoundBudgetTest import SoundBudgetTest

    unittest.main()
