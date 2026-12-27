"""Matched editor views. Exclude warm-up and omit cross-view intervals."""
from pathlib import Path
import math, csv, collections
root = Path(__file__).resolve().parents[2]/'Saved/Ecology'

def quantiles(values):
    seq = sorted(values)
    return [round(seq[math.ceil(q*len(seq))-1], 3) for q in (.5,.95)]

def rows(folder):
    views = collections.defaultdict(list)
    for view, *values in csv.reader((folder/'samples.csv').read_text(encoding='utf-8-sig').splitlines()):
        views[view].append(list(map(float,values)))
    assert len(views)==8
    for view, samples in views.items():
        t,game,render,gpu,calls,ram=zip(*samples)
        assert t[-1]-t[0]>4 and max(calls)==0
        frame=[1000*(b-a) for a,b in zip(t,t[1:])]
        yield [view,len(frame),*quantiles(frame),*quantiles(game),*quantiles(render),*quantiles(gpu),
               round(max(ram)/1048576),max(map(int,(folder/'gpu.txt').read_text(encoding='utf-8-sig').split()))]

def measure(filename,prefix=''):
    with (root/filename).open('w',newline='') as out:
        table=csv.writer(out)
        table.writerow('tier,population,build,view,intervals,median,p95,game50,game95,render50,render95,gpu50,gpu95,peakMiB,devicePeakMiB'.split(','))
        for i,level in enumerate(['Low','Medium','High','Ultra']):
            for build in ['Before','After']:
                folder=root/f'{prefix}{build}{i}Bench'
                if not (folder/'samples.csv').exists(): continue
                for row in rows(folder):
                    table.writerow([level,30 if i%2 else 8,build,*row])

measure('Performance.csv')
if (root/'NearAfter2Bench/samples.csv').exists():
    measure('Range500.csv','Near')
