"""Compose the silent 30 fps review exclusively from M3 and current Unreal captures."""
from pathlib import Path
import json,shutil,subprocess,sys

root=Path(__file__).resolve().parents[2]
lake=root/'Saved/Lake'
work=root/'Saved/Wildlife'
out=work/'Review'
out.mkdir(parents=True,exist_ok=True)
original=Path(sys.argv[1]) if len(sys.argv)>1 else root.parent/'Genisis-M3/Saved/Lake'
chapters=[]
inputs=[]
filters=[]
frames=0
def add(file,title,seconds):
    global frames
    i=len(chapters)
    chapters.append([title,frames/30,seconds])
    inputs.extend(['-i',str(file)])
    filters.append(f"[{i}:v]trim=end_frame={seconds*30},setpts=PTS-STARTPTS,setsar=1,drawtext=fontfile='C\\:/Windows/Fonts/segoeui.ttf':text='{title}':fontsize=21:fontcolor=white:x=28:y=23:box=1:boxborderw=9:boxcolor=0x192a26@0.80[v{i}]")
    frames+=seconds*30

def still(file,t,name):
    subprocess.run(['ffmpeg','-v','error','-y','-ss',str(t),'-i',str(file),'-frames:v','1','-q:v','2',str(out/name)],check=True)

for code,name in enumerate(('Bear','Boar','Deer'),12):
    if name!='Deer':
        ref=original/(name+'.mp4')
        add(ref,name+'   /   Milestone 3',6)
        still(ref,1.8,name+'Old.jpg')
    take=lake/f'Wild{code}.mp4'
    add(take,name+'   /   Motion study',24)
    for i,t in enumerate([.03,.82,1.5,3.0]):
        still(take,t,f'{name}{i}.jpg')
    assert all((out/'Orbit'/f'{name}{i}.jpg').is_file() for i in range(48))
    shutil.copyfile(work/(name+'Audit.jpg'),out/(name+'Audit.jpg'))
    for mode in ('Hover',''):
        shutil.copyfile(lake/'Run3Targets'/(mode+name+'.png'),out/(mode+name+'.png'))
add(lake/'Wild15.mp4','Scale study   /   Ultra',12)
add(lake/'Low15.mp4','Scale study   /   Low',12)
add(lake/'Game16.mp4','Generated camp   /   Wildlife',15)
add(lake/'Game10.mp4','Generated camp   /   Settler follow',15)
filters.append(''.join(f'[v{i}]' for i in range(len(chapters)))+f'concat=n={len(chapters)}:v=1:a=0[reel]')
movie=out/'Wildlife.mp4'
subprocess.run(['ffmpeg','-v','error','-y',*inputs,'-filter_complex',';'.join(filters),
    '-map','[reel]','-an','-c:v','libx264','-preset','fast','-crf','16','-pix_fmt','yuv420p',
    '-movflags','+faststart',str(movie)],check=True)
probe=subprocess.check_output(['ffprobe','-v','error','-select_streams','v','-count_frames',
    '-show_entries','stream=nb_read_frames,width,height,r_frame_rate','-of','json',str(movie)])
stream=json.loads(probe)['streams'][0]
assert int(stream['nb_read_frames'])==frames and stream['r_frame_rate']=='30/1',stream
page=Path(__file__).with_name('Review.html').read_text(encoding='utf-8')
(out/'index.html').write_text(page.replace('CHAPTER_LIST',json.dumps(chapters)),encoding='utf-8')
print(stream,chapters)
