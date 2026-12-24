"""Summarize packaged measurements. Does not launch a game or change the captures."""
from pathlib import Path
from statistics import median, fmean
from math import ceil
import csv
import re
import sys

root = Path(__file__).resolve().parents[1]
folder = root / 'Saved' / 'Routes'
matrix = [f'{mode}-{speed}-{trial}' for mode in ('rules', 'local')
          for speed in (1, 5) for trial in range(1, 4)]


def percentile(values, fraction):
    ordered = sorted(values)
    return ordered[ceil(len(values) * fraction) - 1]


def measure(name):
    with (folder / (name + '.csv')).open() as stream:
        reader = csv.reader(stream)
        columns = next(reader)
        data = dict(zip(columns, zip(*(map(float, row) for row in reader))))
    sec = data['seconds']
    duration = sec[-1] - sec[0]
    frame = data['frame'][1:]
    gpu = data['gpu'][1:]
    sim = data['gamems'][1:]
    log = (folder / (name + '.log')).read_text(errors='replace')
    screen = 'Route 1920x1080 scale=100 vsync=0 shadows=1' in log
    vram = max(map(int, (folder / (name + '.vram')).read_text().split()))
    change = lambda col: int(data[col][-1] - data[col][0])
    rate = int(re.search(r'shadows=1 rate=(\d+)', log)[1])
    local = name.startswith('local') or name in ('strict', 'test')
    stalls = [i for i, t in enumerate(frame, 1) if t > 100]
    for i in stalls:
        print(f'{name} hitch at {sec[i]:.2f}s leg {data["leg"][i-1]:g}, '
              f'frame {frame[i-1]:.2f} ms, GPU {gpu[i-1]:.2f} ms, simulation {sim[i-1]:.3f} ms', file=sys.stderr)
    fps = len(frame) / duration
    p95, p99 = [percentile(frame, f) for f in (.95, .99)]
    work = percentile(sim, .95)
    speed = change('time') / duration
    full = name in matrix or name in ('strict', 'stress')
    valid = (screen and len(set(data['leg'])) == 5 and (not full or duration >= 179.9)
             and (not local or change('validated') > 0) and min(gpu) >= 0 and max(gpu) > 0)
    budget = (fps >= 60 and p95 <= 16.7 and p99 <= 33.3 and work <= 2 and
              not stalls and vram <= 12282 - 1536 and speed >= rate * .99)
    return dict(run=name, seconds=duration, frames=len(frame), fps=fps, p50=median(frame), p95=p95, p99=p99,
                max_ms=max(frame), hitches=len(stalls), sim95=work, sim_max=max(sim),
                gpu_avg=fmean(gpu), gpu95=percentile(gpu, .95), speed=speed,
                backlog_max=max(data['backlog']), paths=change('paths'), rss_peak=int(max(data['rss'])),
                vram_peak=vram, queue_peak=int(max(data['queue'])), arrivals=change('arrivals'),
                requests=change('calls'), decoded=change('completed'), applied=change('validated'),
                decisions=change('decisions'), errors=change('failed'), incoming_s=change('arrivals') / duration,
                decoded_s=change('completed') / duration, applied_s=change('validated') / duration,
                result='INVALID' if not valid else 'PROFILE' if name not in matrix else 'PASS' if budget else 'REVIEW')


def groups(rows):
    for mode in ('rules', 'local'):
        for rate in (1, 5):
            prefix = f'{mode}-{rate}'
            group = [row for row in rows if row['run'].startswith(prefix)]
            if len(group) != 3:
                continue
            for key, func in (('median', median), ('worst', max)):
                row = dict(run=f'{prefix}-{key}')
                for col in list(group[0])[1:-1]:
                    reduce = min if key == 'worst' and col in ('fps', 'speed', 'applied', 'applied_s') else func
                    row[col] = reduce(x[col] for x in group)
                row['result'] = 'PASS' if all(x['result'] == 'PASS' for x in group) else 'REVIEW'
                yield row


if __name__ == '__main__':
    names = sys.argv[1:] or ['before', 'after', *matrix, 'stress', 'strict']
    rows = [measure(n) for n in names if (folder / (n + '.vram')).exists() and (folder / (n + '.csv')).exists()]
    if not rows:
        raise SystemExit('No finished runs')
    writer = csv.DictWriter(sys.stdout, fieldnames=rows[0].keys(), lineterminator='\n')
    writer.writeheader()
    for row in rows + list(groups(rows)):
        writer.writerow({k: round(v, 5) if isinstance(v, float) else v for k, v in row.items()})
