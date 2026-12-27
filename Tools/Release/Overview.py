"""Guard the exposed sides of the fixed, centred Lakeside maximum-zoom frame.

This catches the previous nearly uniform charcoal void. It cannot assess
composition, readability, exploration or continuity. Inspect the flight too.
"""
import json
from pathlib import Path
import statistics
import subprocess
import sys


def measure(path):
    frame = subprocess.check_output(['ffmpeg', '-v', 'error', '-i', str(path),
        '-frames:v', '1', '-vf', 'scale=320:180:flags=area', '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-'])
    if len(frame) != 320 * 180 * 3:
        raise ValueError(f'No complete frame in {path}')
    def region(left, right, start, end):
        samples = []
        for y in range(start, end):
            for x in range(left, right):
                i = 3 * (320 * y + x)
                r, g, b = frame[i:i+3]
                samples.append((54*r + 183*g + 19*b) / 256)
        return dict(luma=round(statistics.mean(samples), 3),
                    deviation=round(statistics.pstdev(samples), 3))
    return dict(left=region(4, 76, 8, 172), right=region(244, 316, 8, 172),
                inside=region(95, 225, 28, 152))


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit('Pass one or more full-size, HUD-free, centred maximum zoom PNGs')
    failures = []
    for value in sys.argv[1:]:
        data = measure(Path(value))
        print(json.dumps(dict(path=value, **data)))
        if min(data[side]['deviation'] for side in ('left', 'right')) < 2:
            failures.append(value)
    if failures:
        sys.exit('Flat outer field at maximum zoom in ' + ', '.join(failures))
