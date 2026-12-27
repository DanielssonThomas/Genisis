"""Compare the matched High maximum-range camera with a local reference."""
from pathlib import Path
import csv
import math
import sys

root = Path(__file__).resolve().parents[2] / "Saved/Ecology"

def overview(label):
    folder = root / (label + "2Bench")
    assert not (folder / "competition.txt").exists()
    with (folder / "samples.csv").open(encoding="utf-8-sig") as file:
        rows = [list(map(float, row[1:])) for row in csv.reader(file) if row[0] == "Overview"]
    time, game, render, gpu, calls, ram = zip(*rows)
    assert time[-1] - time[0] > 4 and max(calls) == 0
    intervals = sorted(1000 * (b-a) for a,b in zip(time,time[1:]))
    def median(values):
        return sorted(values)[(len(values)-1)//2]
    print(label, "frames", len(intervals), "frame p50/p95, game/render/GPU p50 ms",
          *(round(x,3) for x in (median(intervals),intervals[math.ceil(.95*len(intervals))-1],
                                 median(game),median(render),median(gpu))))
    return median(intervals)

if __name__ == "__main__":
    baseline, candidate = map(overview, sys.argv[1:3])
    if candidate > baseline * 1.10:
        sys.exit("Overview median exceeds the matched reference by more than ten percent")
