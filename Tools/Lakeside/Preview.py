"""Join the recorded viewport passes for a silent, portable review cut."""
import subprocess
from pathlib import Path

root=Path(__file__).resolve().parents[2]/'Saved'/'Lake'
cut=root/'M2Cut'
cut.mkdir(exist_ok=True)
shots=[
    ('M2FinalFieldRun.mp4','Ordinary camp    /    Seed 473',0,4),
    ('M2BaseR2Atlas/World731.png','Before    /    500 m range',0,2.1),
    ('M2FinalR2Atlas/World731.png','After    /    500 m range',0,2.8),
    ('M2FinalCampZoom.mp4','Camp    /    Continuous zoom',0,12),
    ('M2FinalZoom.mp4','Reference clearing    /    Continuous zoom',0,12),
    ('M2FinalTrack.mp4','Hover, click and follow',0,3.8),
    ('M2FinalWalkTrack.mp4','Settler    /    In motion',9,3.3),
    ('M2FinalTrack.mp4','Hare    /    In motion',8.4,3.9),
    ('M2FinalTargets/Overlap.png','Front settler',0,1.8),
    ('M2FinalTargets/Cycle.png','Z    /    Next settler',0,1.8),
    ('M2FinalTargets/HoverTree.png','Hover    /    Timber stand',0,1.7),
    ('M2FinalTargets/Tree.png','Selected    /    Timber stand',0,1.8),
    ('M2FinalTargets/Forest.png','One instance    /    Woodland',0,2),
    ('M2FinalTargets/Loose.png','Loose stone',0,1.7),
    ('M2FinalTargets/Depleted.png','After gathering',0,1.7),
    ('M2FinalStills/Quarry.png','Outcrop    /    One shelf',0,1.8),
    ('M2FinalStills/Site.png','Surveyed site',0,1.8),
    ('M2FinalTargets/Rack.png','Storage rack',0,1.8),
    ('M2FinalAgedFieldBench/Settlement.png','30 residents    /    Day two',0,3),
]
parts=[]
for i,(file,caption,start,duration) in enumerate(shots):
    out=cut/f'{i:02}.mp4'
    src=root/file
    if not src.is_file(): raise FileNotFoundError(src)
    if not out.exists() or out.stat().st_mtime<max(src.stat().st_mtime,Path(__file__).stat().st_mtime):
        args=['-loop','1','-framerate','30'] if file.endswith('.png') else ['-ss',str(start)]
        label="drawtext=fontfile='C\\:/Windows/Fonts/segoeui.ttf':text='"+caption+"':fontsize=21:fontcolor=white:x=28:y=h-47:box=1:boxborderw=12:boxcolor=0x10201e@0.91"
        subprocess.run(['ffmpeg','-loglevel','error','-y',*args,'-i',str(src),'-t',str(duration),'-an',
                        '-vf','scale=1280:720:flags=lanczos,setsar=1,'+label,'-r','30','-c:v','libx264','-threads','5',
                        '-crf','18','-preset','veryfast','-pix_fmt','yuv420p',str(out)],check=True)
    parts.append("file '"+out.name+"'")
(cut/'list.txt').write_text('\n'.join(parts))
movie=root/'Genisis-M2.mp4'
subprocess.run(['ffmpeg','-loglevel','error','-y','-f','concat','-safe','0','-i',str(cut/'list.txt'),
                '-c','copy','-movflags','+faststart',str(movie)],check=True)
subprocess.run(['ffprobe','-v','error','-show_entries','stream=duration,width,height,nb_frames',str(movie)],check=True)
