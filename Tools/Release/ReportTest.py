"""Exercise the settlement route through its public CSV report."""
import csv
import json
from pathlib import Path
from shutil import copyfile
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch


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

    def test_journey_pair(self):
        self.record_window([1, 3, 7, 7, 15])
        self.run_report('continuous')
        metadata = json.loads(self.path.with_suffix('.json').read_text())
        metadata.update(camps=2, revision='sample', digest='same', gpu='Board, driver, 8192')
        evidence = self.path.with_suffix('.log')
        evidence.write_text(evidence.read_text() + 'Route adults=30\nRoute camps=2 seed=731 policy=continuous\n')
        script = self.report.parent / 'Release' / 'Journey.py'
        self.path.with_suffix('.json').write_text(json.dumps(metadata))
        for extension in ('.log', '.json', '.csv', '.vram'):
            copyfile(self.path.with_suffix(extension), self.path.with_name('continuous' + extension))
        pair = subprocess.run([sys.executable, '-B', script, self.path.parent.name, self.path.parent.name,
                               '-p', 'continuous'], text=True, capture_output=True)
        self.assertNotEqual(pair.returncode, 0)
        self.assertIn('Expected one camp', pair.stderr)
        sys.path.insert(0, str(script.parent))
        self.addCleanup(sys.path.pop, 0)
        from Journey import compare, profile
        row = profile(self.path.relative_to(self.folder), 2, 'continuous')
        self.assertEqual(row['calls_per_day'], 48)
        self.assertEqual(row['queue_age_s'], 8.125)
        self.assertEqual(row['p95'], 12)
        self.assertEqual(set(row['misses']), {'fps', 'queue_age_s', 'participation_pct'})
        with self.assertRaisesRegex(ValueError, 'Expected one camp'):
            profile(self.path.relative_to(self.folder), 1, 'continuous')
        other = self.path.parent / 'control'
        other.mkdir()
        for extension in ('.csv', '.json', '.log', '.vram'):
            copyfile(self.path.with_suffix(extension), other / ('continuous' + extension))
        (other / 'continuous.json').write_text(json.dumps(dict(metadata, camps=1)))
        (other / 'continuous.log').write_text(evidence.read_text().replace('camps=2', 'camps=1'))
        with patch('Journey.subprocess.run') as replay, patch('builtins.print'):
            replay.side_effect = [subprocess.CompletedProcess([], code, text) for code, text in
                                  [(0, 'MATCH t=180'), (1, 'DIVERGED t=26')]]
            self.assertTrue(compare(other.relative_to(self.folder), self.path.parent.relative_to(self.folder),
                                    'continuous'))
            self.assertEqual(replay.call_count, 2)
        capture = self.path.with_suffix('.csv')
        rows = list(csv.reader(capture.read_text().splitlines()))
        for sample in rows[1:]:
            sample[5] = '165'
        with capture.open('w', newline='') as stream:
            csv.writer(stream).writerows(rows)
        stalled = profile(self.path.relative_to(self.folder), 2, 'continuous')
        self.assertEqual(stalled['calls_per_day'], 'NA')
        self.assertIn('speed', stalled['misses'])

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

    def packaged_capture(self, name='after', duration=19.999175, intervals=4644):
        # Reconstruct the #51 offline window from its summary. Only the settings
        # and totals are observed. Intermediate samples and the new tag are synthetic.
        root = self.path.parent
        report = root / 'Tools' / 'Report.py'
        report.parent.mkdir(exist_ok=True)
        copyfile(self.report, report)
        path = root / 'Saved' / 'Routes' / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.with_suffix('.vram').write_text('100\n')
        with path.with_suffix('.csv').open('w', newline='') as stream:
            writer = csv.writer(stream)
            writer.writerow(self.path.with_suffix('.csv').read_text().splitlines()[0].split(',')
                            + ['queue_age_s', 'queue_peak_s', 'eligible_mask'])
            for i in range(intervals + 1):
                seconds = duration * i / intervals
                writer.writerow([f'{seconds:.6f}', 4.3 if i else 0, 1, 2, 0,
                                 168 + round(seconds * 5), i, 500, 0, 0, 0, 0, i, 0, 0, 1,
                                 min(4, int(seconds * 5 / duration)), 0, 0, 0])
        return path

    def packaged_result(self, path, log):
        path.with_suffix('.log').write_text(log)
        report = self.path.parent / 'Tools' / 'Report.py'
        run = subprocess.run([sys.executable, '-B', report, path.name],
                             check=True, text=True, capture_output=True)
        return next(csv.DictReader(run.stdout.splitlines()))

    settings = 'Route 1920x1080 scale=100 vsync=0 shadows=3 rate=5 '
    identity = 'package=v1 sg.ShadowQuality=1 mode=offline quick=1'
    roster = 'Route adults=30\n'

    def test_medium_package(self):
        path = self.packaged_capture()
        original = self.settings + ' \n' + self.roster
        self.assertEqual(self.packaged_result(path, original)['result'], 'INVALID')
        log = self.settings + self.identity + '  \n' + self.roster
        row = self.packaged_result(path, log)
        self.assertEqual(row['result'], 'PROFILE')
        self.assertEqual((row['frames'], row['requested'], row['world_s'], row['requests']),
                         ('4644', '5', '100', '0'))
        self.assertAlmostEqual(float(row['seconds']), 19.999175, delta=.0000051)
        self.assertFalse(path.with_suffix('.json').exists())

    def test_package_identity_conflicts(self):
        path = self.packaged_capture(intervals=5)
        route = self.settings + self.identity + '  \n'
        log = route + self.roster
        for field, wrong in [('1920x1080', '1280x720'), ('scale=100', 'scale=1000'),
                             ('vsync=0', 'vsync=1'), ('rate=5', 'rate=50'),
                             ('shadows=3', 'shadows=1'), ('shadows=3', 'shadows=30'),
                             ('package=v1', ''), ('package=v1', 'package=v1 package=v1'),
                             ('package=v1', 'package=v2'), ('sg.ShadowQuality=1', ''),
                             ('sg.ShadowQuality=1', 'sg.ShadowQuality=2'),
                             ('mode=offline', 'mode=continuous'), ('quick=1', 'quick=0'),
                             (self.roster, ''), (self.roster, self.roster * 2),
                             (self.roster, self.roster + 'Route adults=unknown\n'),
                             ('adults=30', 'adults=30x'), ('adults=30', 'adults=31'),
                             (route, route * 2), (route, route + 'Route 1920x1080 scale=100 vsync=0 shadows=1 rate=5  \n')]:
            with self.subTest(field=field, wrong=wrong):
                self.assertEqual(self.packaged_result(path, log.replace(field, wrong))['result'], 'INVALID')
        path.with_suffix('.json').write_text(json.dumps(dict(mode='offline', adults=30, rate=5)))
        self.assertEqual(self.packaged_result(path, log)['result'], 'INVALID')

    def test_current_matrix_has_no_budget_result(self):
        log = self.settings + self.identity.replace('quick=1', 'quick=0') + '  \n' + self.roster
        path = self.packaged_capture('rules-5-1', duration=180, intervals=10800)
        self.assertEqual(self.packaged_result(path, log)['result'], 'PROFILE')
        legacy = self.settings.replace('shadows=3', 'shadows=1') + ' \n' + self.roster
        self.assertEqual(self.packaged_result(path, legacy)['result'], 'PASS')

    def test_package_measurement_conditions(self):
        path = self.packaged_capture(intervals=5)
        log = self.settings + self.identity + '  \n' + self.roster
        capture = path.with_suffix('.csv')
        with capture.open() as stream:
            rows = list(csv.DictReader(stream))
        for column, value in [('seconds', '10'), ('leg', '3'), ('calls', '1'), ('arrivals', '1'),
                              ('completed', '1'), ('validated', '1'), ('queue_peak_s', '-1'),
                              ('eligible_mask', '-1')]:
            with self.subTest(column=column):
                with capture.open('w', newline='') as stream:
                    writer = csv.DictWriter(stream, fieldnames=rows[0].keys())
                    writer.writeheader()
                    writer.writerows(rows[:-1])
                    writer.writerow({**rows[-1], column: value})
                self.assertEqual(self.packaged_result(path, log)['result'], 'INVALID')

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
