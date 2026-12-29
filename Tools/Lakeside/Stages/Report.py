"""Compare uncaptured family loops. Run with before/after Saved/Lake/<label> prefixes."""
from pathlib import Path
import csv
import math
import statistics
import sys


def samples(prefix, rig, tier):
    folder = Path(f'{prefix}-{rig}-{tier}-Cost')
    log = (folder / 'run.log').read_text(encoding='utf-8-sig', errors='replace')
    assert f'Family cost end offline=0 generated={int(rig == "Generated")}' in log
    assert f'tier={tier} ' in log and '1280x720' in log
    assert 'Rendering changed simulation state' not in log
    with (folder / 'samples.csv').open(encoding='utf-8-sig') as source:
        rows = [list(map(float, r)) for r in csv.reader(source)]
    assert len(rows) > 2 and all(len(r) == 6 and not r[4] and r[5] > 0 for r in rows)
    times = sorted((b[0] - a[0]) * 1000 for a, b in zip(rows, rows[1:]))
    assert times[0] > 0 and rows[-1][0] - rows[0][0] > 6
    memory = [r[5] / 2**20 for r in rows]
    return (len(times), 1000 / statistics.mean(times), statistics.median(times), times[math.ceil(.95 * len(times))-1],
            max(times), statistics.median(memory), max(memory))


print('Rig Tier Run Frames Mean_FPS Median_ms P95_ms Max_ms Median_MiB Peak_MiB')
baseline, candidate = sys.argv[1:]
for rig in ('Cast', 'Generated'):
    for tier in range(4):
        for label, directory in [('before', baseline), ('after', candidate)]:
            count, *stats = samples(directory, rig, tier)
            print(rig, tier, label, count, *(f'{x:.2f}' for x in stats))
