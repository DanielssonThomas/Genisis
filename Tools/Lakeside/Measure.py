"""Percentiles of frame intervals and Unreal work counters. Input comes from -LakeBench."""
import csv,math,sys
from pathlib import Path

def stats(folder):
    base=Path(folder)
    rows=[list(map(float,row)) for row in csv.reader((base/'timing.csv').read_text(encoding='utf-8-sig').splitlines()) if row]
    wall,game,render,gpu,clock,calls=zip(*rows)
    elapsed=wall[-1]-wall[0]
    assert elapsed>19 and max(calls)==0 and min(gpu)>=0
    peak=max(map(int,(base/'vram.txt').read_text(encoding='utf-8-sig').splitlines()))
    print(base.name,len(wall),'frames','VRAM',peak,'MiB','achieved',round((clock[-1]-clock[0])/elapsed,3))
    for label,seq in [('frame',[(b-a)*1000 for a,b in zip(wall,wall[1:])]),
                      ('game',game),('render',render),('GPU',gpu)]:
        ordered=sorted(seq)
        print(label,*(round(ordered[math.ceil(q*len(seq))-1],3) for q in (.5,.95,.99,1)))

for folder in sys.argv[1:]: stats(folder)
