"""Run from the checkout after the captures in Evidence/Motion-3.md."""
from pathlib import Path
import subprocess as sp
import os,json

lake=Path(__file__).resolve().parents[2]/'Saved'/'Lake'
feelings='Neutral Agreement Disagreement Disapproval Anger Disbelief Confusion Concern Happiness Sadness Fear Explanation'.split()
reel=['Game1','Game3','Game2','PairFilm','Game11','GroupFieldRun','Game4','Game5','Game6','Game7','Game8','Camp4-9','Camp4-10']

def encode(name,options):
    print(name,flush=True)
    sp.run(['ffmpeg','-hide_banner','-loglevel','error','-y',*options,'-an','-c:v','libx264','-preset','fast',
            '-crf','16','-pix_fmt','yuv420p','-movflags','+faststart',name+'.mp4'],check=True)

def segment(source,target,start,length,filters='null'):
    encode(target,['-ss',str(start),'-i',source+'.mp4','-vf',f'trim=duration={length},setpts=PTS-STARTPTS,'+filters])

def info(name,fps=30):
    meta=sp.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries',
                          'stream=codec_name,width,height,nb_frames,r_frame_rate','-of','json',name+'.mp4'])
    s=json.loads(meta)['streams'][0]
    assert s['codec_name']=='h264' and s['r_frame_rate']==f'{fps}/1',s
    return int(s['nb_frames'])

def preview():
    os.chdir(lake)
    for k,name in enumerate(feelings):
        segment('Game2',name,k*3,3)
        assert info(name)==90
    segment('Game2','Arms',9,9,'crop=640:460:320:36,setpts=2*PTS')
    segment('Game1','Feet',0,8,'crop=484:360:398:304,setpts=2*PTS')
    segment('Game4','Belly',0,12,'crop=760:606:260:38,setpts=2*PTS')
    segment('Game1','Turns',1,6)
    segment('Game7','Build',6,3)
    segment('Game5','Boar',0,6)
    segment('Game5','Bear',6,6)
    for old,new,name in [('BeforeTrack','WalkerTrack','WalkCompare'),('BeforeFilm','PairFilm','TalkCompare')]:
        assert info(old)==info(new)
        encode(name,['-i',old+'.mp4','-i',new+'.mp4','-filter_complex',
                     '[0:v][1:v]hstack=inputs=2,scale=1920:540'])
    # Every shot retains elapsed time. The extended injury follow is a separate study.
    parts=reel[:-1]
    frames=0
    with open('chapters.txt','w') as notes:
        for i,name in enumerate(parts):
            print('%02d:%05.2f  %s'%(frames//1800,(frames%1800)/30,name),file=notes)
            frames+=info(name)
    assert 90*30<=frames<=180*30
    inputs=[item for name in parts for item in ('-i',name+'.mp4')]
    encoding=''.join(f'[{i}:v]setsar=1,setpts=PTS-STARTPTS[v{i}];' for i in range(len(parts)))
    join=''.join(f'[v{i}]' for i in range(len(parts)))+f'concat=n={len(parts)}:v=1:a=0,setpts=N/(30*TB)'
    encode('Genisis-M3',inputs+['-filter_complex',encoding+join])
    assert info('Genisis-M3')==frames
    print(frames,'frames',frames/30,'seconds')

if __name__=='__main__':preview()
