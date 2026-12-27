"""Summarize one cumulative telemetry capture. Run python FrameReport.py frames.csv."""
import argparse
import csv
import json
from math import ceil, isfinite
from statistics import median

COUNTERS = 'world_s calls decisions accepted requests errors loads'.split()
THREADS = 'game_ms render_ms gpu_ms'.split()
TIMES = ['frame_ms', *THREADS, 'sim_ms', 'visual_ms', 'actor_ms']
MEMORY = 'rss_mib ram_free_mib vram_mib vram_free_mib'.split()


def metric(key, raw):
    if raw == '' and key != 'frame_ms':
        return None
    value = float(raw)
    if (value == -1 and key != 'frame_ms') or (value == 0 and key in THREADS):
        return None
    if not isfinite(value) or value < 0:
        raise ValueError(f'Invalid {key}: {raw}')
    return value


def stats(key, values):
    ordered = sorted(values)
    n = len(ordered)
    result = dict(n=n, median=median(ordered) if n else None, max=ordered[-1] if n else None)
    if key in MEMORY:
        result.update(min=ordered[0] if n else None, first=values[0] if n else None,
                      last=values[-1] if n else None)
    else:
        for rank in (95, 99):
            result[f'p{rank}'] = ordered[ceil(n * rank / 100) - 1] if n else None
    return result


def summarize(path):
    values = {key: [] for key in TIMES + MEMORY}
    top = []
    previous = base = None
    with open(path, encoding='utf-8-sig', newline='') as stream:
        reader = csv.DictReader(stream)
        required = {'phase', 'wall_s', 'speed', *COUNTERS, *values}
        missing = required.difference(reader.fieldnames or [])
        if missing:
            raise ValueError(f'Missing columns: {sorted(missing)}')
        for row in reader:
            if None in row or None in row.values():
                raise ValueError(f'Malformed row {reader.line_num}')
            phase = row['phase']
            wall = float(row['wall_s'])
            speed = float(row['speed'])
            counters = {key: int(row[key]) for key in COUNTERS}
            if not isfinite(wall) or wall < 0 or not isfinite(speed) or speed <= 0:
                raise ValueError('Invalid wall clock or speed')
            if previous and (wall < last_wall or speed != last_speed):
                raise ValueError('Wall clock reversed or speed changed')
            if any(value < (previous[key] if previous else 0) for key, value in counters.items()):
                raise ValueError('Negative or decreasing counter')
            frame = {key: metric(key, row[key]) for key in values
                     if phase == 'sample' or row[key] != ''}
            if phase == 'base' and base is None:
                base = counters
                start = wall
            elif phase == 'sample' and base is not None:
                for key, value in frame.items():
                    if value is not None:
                        values[key].append(value)
                top.append(dict(wall_s=wall, frame_ms=frame['frame_ms'],
                                loads=counters['loads'] - previous['loads'],
                                **{key: frame[key] for key in THREADS}))
                top.sort(key=lambda item: item['frame_ms'], reverse=True)
                del top[5:]
            elif phase != 'warmup' or base is not None:
                raise ValueError(f'Unexpected phase at row {reader.line_num}: {phase}')
            previous, last_wall, last_speed = counters, wall, speed

    frames = values['frame_ms']
    if not frames or wall <= start:
        raise ValueError('Need a base and samples spanning positive wall time')
    duration = wall - start
    deltas = {key: counters[key] - base[key] for key in COUNTERS}
    rate = deltas['world_s'] / duration
    report = dict(frames=len(frames), duration_s=duration, speed=speed, deltas=deltas,
                world_seconds=deltas['world_s'], world_per_s=rate,
                steps_per_s=deltas['calls'] / duration, delivered_fraction=rate / speed,
                over_33_333_ms=sum(t > 33.333 for t in frames),
                over_50_ms=sum(t > 50 for t in frames), top_frames=top,
                **{key: stats(key, samples) for key, samples in values.items()})
    json.dumps(report, allow_nan=False)
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture')
    try:
        print(json.dumps(summarize(parser.parse_args().capture), allow_nan=False, indent=2))
    except (ValueError, OSError, csv.Error, OverflowError) as error:
        parser.error(str(error))
