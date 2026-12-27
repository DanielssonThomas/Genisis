"""Check this fixed, smooth 361-frame camera path for an isolated scenery pop."""
from pathlib import Path
import subprocess
import sys

def check(movie):
    filters='scale=320:180,signalstats,metadata=print:key=lavfi.signalstats.YDIF:file=-'
    data=subprocess.check_output(['ffmpeg','-v','error','-i',str(movie),'-vf',filters,'-f','null','-'],text=True)
    diff=[float(line.split('=')[1]) for line in data.splitlines() if line.startswith('lavfi.signalstats.YDIF=')]
    if len(diff)!=361:
        raise ValueError(f'Expected 361 frames in {movie}, got {len(diff)}')
    # Compensate for camera velocity using adjacent intervals. The old spruce
    # obstruction produced isolated jumps of 1.44 and 1.85 luma levels.
    jumps=[(diff[i]-.5*(diff[i-1]+diff[i+1]),i) for i in range(2,len(diff)-2)]
    peak,index=max(jumps)
    print(f'{movie.name}: peak excess luma change {peak:.3f} at frame {index}')
    if peak>1:
        raise SystemExit('Inspect zoom frames '+str([i for d,i in jumps if d>1]))

for argument in sys.argv[1:]:
    check(Path(argument))
