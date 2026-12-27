from pathlib import Path
import csv,json,subprocess
src=Path(__file__).resolve().parent
root=src.parents[1]/'Saved/Ecology'
rows=list(csv.DictReader((root/'Performance.csv').open()))
assert len(rows)==64
for frame in (240,1250,1540,2280,2990,3420):
    subprocess.run(['ffmpeg','-v','error','-y','-ss',str(frame/24),'-i',str(root/'Final2Tour.mp4'),
                    '-frames:v','1',str(root/f'Field{frame}.png')],check=True)
template=(src/'Review.html').read_text(encoding='utf-8')
(root/'Review.html').write_text(template.replace('/*METRICS*/[]',json.dumps(rows)),encoding='utf-8')
