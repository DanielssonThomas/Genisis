"""Summarize packaged measurements. Does not launch a game or change the captures."""
from pathlib import Path
from statistics import median, fmean
from math import ceil, isfinite
import csv
import json
import re
import sys

root = Path(__file__).resolve().parents[1]
folder = root / 'Saved' / 'Routes'
matrix = [f'{mode}-{speed}-{trial}' for mode in ('rules', 'local')
          for speed in (1, 5) for trial in range(1, 4)]


def percentile(values, fraction):
    ordered = sorted(values)
    return ordered[ceil(len(values) * fraction) - 1]


def route_window(data, accepted, adults):
    """Match the first/last counter slice to the eligible seats at each draw."""
    counts = data['validated']
    masks = data.get('eligible_mask', ())
    eligible = participants = pct = 'NA'
    if type(adults) is not int or adults != 30 or len(masks) != len(counts):
        return eligible, participants, pct, False
    previous = 0
    for value in masks:
        if not value.is_integer() or not 0 <= value < 1 << adults or previous & ~int(value):
            return eligible, participants, pct, False
        previous = int(value)
    eligible = previous.bit_count()
    if len(accepted) != counts[-1] or counts[0] < 0 or not all(n.is_integer() for n in counts):
        return eligible, participants, pct, False
    seen = set()
    for before, after, mask in zip(counts, counts[1:], masks[1:]):
        if after < before:
            return eligible, participants, pct, False
        for actor, _ in accepted[int(before):int(after)]:
            seat = int(actor) - 1
            if not 0 <= seat < adults or not int(mask) & (1 << seat):
                return eligible, participants, pct, False
            seen.add(seat)
    return eligible, len(seen), 100 * len(seen) / eligible if eligible else 'NA', True


def provider_metrics(path, log, data, adults):
    """Council logs each validated actor once. Replay usage covers the complete launch."""
    first, last = int(data['validated'][0]), int(data['validated'][-1])
    accepted = re.findall(r'Local validated #\d+ actor (\d+) .*? tok/s ([\d.]+)s action=', log)
    actors = latency = tokens = eligible = pct = 'NA'
    valid = True
    age = max(data.get('queue_age_s', ()), default='NA')
    if len(accepted) == last and last > first:
        rows = accepted[first:last]
        actors = len({actor for actor, _ in rows})
        latency = percentile([float(seconds) for _, seconds in rows], .95)
    if 'eligible_mask' in data or 'queue_peak_s' in data:
        eligible, actors, pct, valid = route_window(data, accepted, adults)
        ages, peaks = data.get('queue_age_s', ()), data.get('queue_peak_s', ())
        if len(ages) == len(peaks) == len(data['seconds']) and all(
                isfinite(peak) and 0 <= age <= peak for age, peak in zip(ages, peaks)):
            age = max(peaks)
        else:
            age = 'NA'
            valid = False
    if path.exists():
        with path.open('rb') as stream:
            usage = [int(line.split()[9]) for line in stream if line.startswith(b'T ')]
        if usage and min(usage) > 0:
            tokens = sum(usage)
    return dict(participants=actors, latency95_s=latency, tokens=tokens, queue_age_s=age,
                eligible=eligible, participation_pct=pct), valid


def measure(name):
    with (folder / (name + '.csv')).open() as stream:
        reader = csv.reader(stream)
        columns = next(reader)
        # A short row must not silently truncate the actor history.
        data = {col: [] for col in columns}
        window = 'eligible_mask' in columns or 'queue_peak_s' in columns
        for row in reader:
            for i, col in enumerate(columns):
                if window and col in ('queue_age_s', 'queue_peak_s', 'eligible_mask'):
                    try:
                        value = float(row[i])
                    except (IndexError, ValueError):
                        value = float('nan')
                else:
                    value = float(row[i])
                data[col].append(value)
    sec = data['seconds']
    duration = sec[-1] - sec[0]
    frame = data['frame'][1:]
    gpu = data['gpu'][1:]
    sim = data['gamems'][1:]
    log = (folder / (name + '.log')).read_text(errors='replace')
    path = folder / name
    metadata = path.with_suffix('.json')
    meta = json.loads(metadata.read_text(encoding='utf-8-sig')) if metadata.exists() else {}
    shadow = 3 if meta else 1
    screen = f'Route 1920x1080 scale=100 vsync=0 shadows={shadow}' in log
    board = path.with_suffix('.vram')
    vram = max(map(int, board.read_text().split()), default=None) if board.exists() else None
    change = lambda col: int(data[col][-1] - data[col][0])
    rate = int(re.search(r'shadows=\d+ rate=(\d+)', log)[1])
    legacy_mode = 'strict' if name == 'strict' else 'continuous' if name.startswith('local') or name == 'test' else 'offline'
    mode = meta.get('mode', legacy_mode)
    local = mode in ('continuous', 'strict')
    stalls = [i for i, t in enumerate(frame, 1) if t > 100]
    for i in stalls:
        print(f'{name} hitch at {sec[i]:.2f}s leg {data["leg"][i-1]:g}, '
              f'frame {frame[i-1]:.2f} ms, GPU {gpu[i-1]:.2f} ms, simulation {sim[i-1]:.3f} ms', file=sys.stderr)
    fps = len(frame) / duration
    p95, p99 = [percentile(frame, f) for f in (.95, .99)]
    work = percentile(sim, .95)
    speed = change('time') / duration
    full = bool(meta) or name in matrix or name in ('strict', 'stress')
    provider = (change('calls') > 0 and change('validated') > 0 if local else
                not any(max(data[col]) for col in ('calls', 'completed', 'validated', 'arrivals')))
    if local and meta:
        provider = provider and meta.get('model', 'NA') != 'NA' and f"rate={rate} {meta['model']} " in log
    adults = meta.get('adults')
    # Packaged profiles and the historical matrix have no population sidecar.
    if not metadata.exists() and name in (*matrix, 'before', 'after', 'test', 'stress', 'strict'):
        roster = re.findall(r'Route adults=(\d+)$', log, re.MULTILINE)
        if len(roster) == 1:
            adults = int(roster[0])
    metrics, window_valid = provider_metrics(path.with_suffix('.replay'), log, data, adults)
    valid = (screen and window_valid and mode in ('offline', 'continuous', 'strict')
             and set(data['leg']) == set(range(5)) and (not full or duration >= 179.9)
             and rate == meta.get('rate', rate) and provider and min(gpu) >= 0 and max(gpu) > 0)
    # Only the historical packaged matrix used a fixed 12,282 MiB reference board.
    budget = (name in matrix and not meta and fps >= 60 and p95 <= 16.7 and p99 <= 33.3 and work <= 2 and
              not stalls and vram is not None and vram <= 12282 - 1536 and speed >= rate * .99)
    return dict(run=name, seconds=duration, frames=len(frame), fps=fps, p50=median(frame), p95=p95, p99=p99,
                max_ms=max(frame), hitches=len(stalls), sim95=work, sim_max=max(sim),
                gpu_avg=fmean(gpu), gpu95=percentile(gpu, .95), speed=speed,
                backlog_max=max(data['backlog']), paths=change('paths'), rss_peak=int(max(data['rss'])),
                vram_peak=vram if vram is not None else 'NA', queue_peak=int(max(data['queue'])), arrivals=change('arrivals'),
                requests=change('calls'), decoded=change('completed'), applied=change('validated'),
                decisions=change('decisions'), errors=change('failed'), incoming_s=change('arrivals') / duration,
                decoded_s=change('completed') / duration, applied_s=change('validated') / duration,
                requests_s=change('calls') / duration, decisions_s=change('decisions') / duration,
                requested=rate, world_s=change('time'), mode=mode,
                **{col: meta.get(col, 'NA') for col in ('revision', 'utc', 'os', 'adults', 'cpu', 'ram_mib',
                                                       'gpu', 'model', 'quant', 'digest')},
                **metrics,
                result='INVALID' if not valid else 'PROFILE' if meta or name not in matrix else 'PASS' if budget else 'REVIEW')


def groups(rows):
    for mode in ('rules', 'local'):
        for rate in (1, 5):
            prefix = f'{mode}-{rate}'
            group = [row for row in rows if row['run'] in matrix and row['run'].startswith(prefix)]
            if len(group) != 3:
                continue
            for key, func in (('median', median), ('worst', max)):
                row = dict(run=f'{prefix}-{key}')
                for col in list(group[0])[1:-1]:
                    values = [x[col] for x in group]
                    if not all(isinstance(value, (int, float)) for value in values):
                        row[col] = values[0] if len(set(values)) == 1 else 'NA'
                        continue
                    reduce = min if key == 'worst' and col in ('fps', 'speed', 'applied', 'applied_s', 'participation_pct') else func
                    row[col] = reduce(values)
                row['result'] = 'PASS' if all(x['result'] == 'PASS' for x in group) else 'REVIEW'
                yield row


if __name__ == '__main__':
    names = sys.argv[1:] or ['before', 'after', *matrix, 'stress', 'strict']
    rows = []
    for name in names:
        if (folder / (name + '.csv')).exists() and (
                (folder / (name + '.vram')).exists() or (folder / (name + '.json')).exists()):
            rows.append(measure(name))
        elif sys.argv[1:]:
            raise SystemExit(f'Missing capture: {name}')
    if not rows:
        raise SystemExit('No finished runs')
    writer = csv.DictWriter(sys.stdout, fieldnames=rows[0].keys(), lineterminator='\n')
    writer.writeheader()
    for row in rows + list(groups(rows)):
        writer.writerow({k: round(v, 5) if isinstance(v, float) else v for k, v in row.items()})
