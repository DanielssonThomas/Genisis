"""Compare two -FollowScenery runs. Each argument is one isolated launch directory."""
import csv
from pathlib import Path
import re
import sys

from FrameReport import metric, stats


def capture(folder):
    log = (folder / 'follow.log').read_text(errors='replace')
    if 'CampPartition gate: PASS frame=3006' not in log or 'CampPartition gate: FAIL' in log:
        raise ValueError(f'Incomplete offline follow check in {folder}')
    header = re.findall(r'Follow t=(\d+) residents=(\d+) buildingPieces=(\d+) loads=(\d+) cover=(\d+)/(\d+)', log)
    if len(header) != 5:
        raise ValueError(f'Expected five scene checks in {folder}')
    tape, = folder.rglob('Follow.csv')
    with tape.open(encoding='utf-8-sig', newline='') as stream:
        frames = list(csv.DictReader(stream))
    expected = [(leg, sample) for leg in range(5) for sample in range(121, 601)]
    if [(int(r['leg']), int(r['sample'])) for r in frames] != expected:
        raise ValueError(f'Missing or reordered camera samples in {folder}')
    for row in frames:
        if row['time'] != header[int(row['leg'])][0]:
            raise ValueError(f'World advanced during a sweep in {folder}')
    return header, frames


def compare(before, after):
    old, new = capture(before), capture(after)
    if any(a[:4] != b[:4] or a[5] != b[5] for a, b in zip(old[0], new[0])):
        raise ValueError('Different settlement state or plant roster')
    if any(a['person'] != b['person'] for a, b in zip(old[1], new[1])):
        raise ValueError('Different follow subject')
    if not any(int(a[4]) > int(b[4]) for a, b in zip(old[0], new[0])):
        raise ValueError('No reduction in visible ground cover')
    for label, (scenes, rows) in zip(('before', 'after'), (old, new)):
        print(label, 'cover', ' '.join(f'{r[4]}/{r[5]}' for r in scenes))
        for field in ('frame_ms', 'gpu_ms', 'sight_ms', 'primitives'):
            samples = [metric(field, row[field]) for row in rows]
            measured = [v for v in samples if v is not None]
            if not measured:
                print(field, 'unavailable')
                continue
            summary = stats(field, measured)
            print(field, len(measured), 'mean', round(sum(measured)/len(measured), 5),
                  'median', summary['median'], 'p95', summary['p95'])


if __name__ == '__main__':
    compare(*map(Path, sys.argv[1:]))
