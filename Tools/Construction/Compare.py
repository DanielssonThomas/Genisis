"""Summarize -ConstructionBench runs without counting the camera cut."""
from pathlib import Path
import math,csv,re
root=Path(__file__).resolve().parents[2]/'Saved'/'Lake'
def rank(values,q):
    return sorted(values)[math.ceil(len(values)*q)-1]
print('| Run | Camera | Frames | Median ms | P95 ms | Peak RSS MiB | Device MiB | Pre-roll ms/step | Active | Roofs |')
print('|---|---|---:|---:|---:|---:|---:|---:|---:|---:|')
for people in (8,30):
    for run in ('Before','After'):
        path=root/(run+str(people)+'FieldBench')
        def read(name):
            return (path/name).read_text(encoding='utf-8-sig',errors='replace')
        times=[list(map(float,row)) for row in csv.reader(read('timing.csv').splitlines()) if row]
        assert times[-1][0]>29 and max(t[-1] for t in times)==0
        stats=re.search(r'Construction bench at (\d+), (\d+) active, (\d+) roofs, ([.\d]+) ms for (\d+) steps',read('log.txt'))
        t,sites,roofs,cpu,steps=stats.groups()
        rss=max(map(int,read('resident.txt').splitlines()))/2**20
        vram=max(map(int,read('vram.txt').splitlines()))
        for name,lo,hi in [('Close',10,20),('Overview',20.5,30)]:
            frames=[1000*(b[0]-a[0]) for a,b in zip(times,times[1:]) if lo<a[0] and b[0]<hi]
            print(f'| {run} / {people} | {name} | {len(frames)} | {rank(frames,.5):.2f} | {rank(frames,.95):.2f} | {rss:.0f} | {vram} | {float(cpu)/int(steps):.4f} | {sites} | {roofs} |')
