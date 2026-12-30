"""Compare paired M6 editor captures using the settlement report and portable replay."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import Report


def profile(name, camps, policy):
    base = Report.folder / name
    meta = json.loads(base.with_suffix('.json').read_text(encoding='utf-8-sig'))
    log = base.with_suffix('.log').read_text(errors='replace')
    expected = f'Route camps={camps} seed=731 policy={policy}'
    if meta.get('camps') != camps or re.findall(r'\bRoute camps=.*$', log, re.M) != [expected]:
        raise ValueError(f'Expected {"one camp" if camps == 1 else "two camps"} at {name}')
    if re.findall(r'\bRoute adults=.*$', log, re.M) != ['Route adults=30']:
        raise ValueError(f'Expected 30 adults at {name}')
    row, packaged = Report.measure(str(name))
    if (packaged or row['mode'] != policy or row['adults'] != 30 or row['requested'] != 1
            or abs(row['seconds'] - 180) > .1 or row['world_s'] < 0):
        raise ValueError(f'Wrong policy, roster, speed or duration at {name}')
    # Keep launch-wide usage separate from dispatches inside the sample.
    row['calls_per_day'] = 720 * row['requests'] / row['world_s'] if row['world_s'] else 'NA'
    misses = []
    if row['result'] != 'PROFILE':
        misses.append('invalid')
    for field, threshold in [('fps', 60), ('speed', .99)]:
        if row[field] < threshold:
            misses.append(field)
    for field, limit in [('p95', 16.7), ('p99', 33.3), ('sim95', 2), ('hitches', 0), ('queue_age_s', 8)]:
        if row[field] == 'NA' or row[field] > limit:
            misses.append(field)
    if policy != 'offline':
        if row['participation_pct'] == 'NA' or row['participation_pct'] < 90:
            misses.append('participation_pct')
        if row['latency95_s'] == 'NA' or row['latency95_s'] > 12:
            misses.append('latency95_s')
        if not row['requests'] or not row['applied']:
            misses.append('provider')
    row['reserve_mib'] = 'NA'
    if row['vram_peak'] != 'NA' and row['gpu'] != 'NA':
        row['reserve_mib'] = int(row['gpu'].split(',')[-1]) - row['vram_peak']
        if row['reserve_mib'] < 1536:
            misses.append('reserve_mib')
    row['misses'] = misses
    return row


def compare(first, second, policy):
    rows = [profile(Path(label) / policy, camps, policy)
            for camps, label in enumerate((first, second), 1)]
    for field in ('revision', 'cpu', 'gpu', 'os', 'ram_mib', 'model', 'quant', 'digest'):
        if rows[0][field] != rows[1][field]:
            raise ValueError(f'Unmatched {field} for {policy}')
    for row in rows:
        tape = (Report.folder / row['run']).with_suffix('.replay')
        replay = subprocess.run([Report.root / 'Intermediate' / 'Replay.exe', tape],
                                capture_output=True, text=True)
        if replay.returncode or not replay.stdout.startswith('MATCH '):
            row['misses'].append('replay')
        print(row['run'], replay.stdout.strip() or 'Replay failed')
        fields = ('fps', 'p50', 'p95', 'p99', 'max_ms', 'hitches', 'sim95', 'gpu95', 'rss_peak',
                  'reserve_mib', 'world_s', 'seconds', 'speed', 'queue_age_s', 'requests',
                  'applied', 'calls_per_day', 'participation_pct', 'latency95_s')
        print(' '.join(f'{key}={round(row[key], 5) if isinstance(row[key], float) else row[key]}' for key in fields))
        print('Misses:', ', '.join(row['misses']) or 'none measured')
    return any('replay' in row['misses'] or 'invalid' in row['misses'] for row in rows)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('one')
    parser.add_argument('two')
    policies = ('offline', 'continuous', 'strict')
    parser.add_argument('-p', '--policy', choices=policies, action='append')
    args = parser.parse_args()
    try:
        invalid = [compare(args.one, args.two, policy) for policy in args.policy or policies]
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
    raise SystemExit(int(any(invalid)))
