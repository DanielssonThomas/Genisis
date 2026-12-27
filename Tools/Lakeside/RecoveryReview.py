"""Check M1 camera and event records and pair the actual game frames, historical on the left."""
from pathlib import Path
import subprocess as sp
import re, json

base=Path(__file__).resolve().parents[2]/'Saved'/'Lake'
out=base/'Recovery'
out.mkdir(exist_ok=True)
def camera(label):
    log=(base/label/'log.txt').read_text(encoding='utf-8-sig',errors='replace')
    preset=re.search(r'Lake seed=\d+(?: clear)? tier=\d+ effects=\d+ \d+x\d+ cap=[\d.]+',log)
    assert preset and 'tier=3' in preset[0]
    return preset[0].replace(' clear',''),re.findall(r'(?:Lake \w+ t=\d+ focus=|Film \d+ t=)[^\r\n]+',log)
records=[]
for mode,count in [('Stills',15),('Fit',15),('Winter',15),('Pilot',8),('Swap',15),('Film',11),('Hare',0)]:
    first=camera('Final'+mode)
    last=camera('Recovered'+mode)
    assert first==last and len(first[1])==count,mode
    records.append([mode,*last])
    print('MATCH',mode,last[0],count)
(out/'Camera.json').write_text(json.dumps(records,indent=2))

def run(*args):
    sp.run(['ffmpeg','-loglevel','error','-y',*map(str,args)],check=True)

def movie(mode,frames):
    sources=[base/(prefix+mode+'.mp4') for prefix in ['Final','Recovered']]
    dst=out/(mode+'.mp4')
    run('-i',sources[0],'-i',sources[1],'-filter_complex','[0:v][1:v]hstack=inputs=2:shortest=1','-an',
        '-c:v','libx264','-preset','veryfast','-crf','15','-pix_fmt','yuv420p','-movflags','+faststart',dst)
    for path in [*sources,dst]:
        info=json.loads(sp.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries',
                       'stream=nb_frames,avg_frame_rate','-of','json',str(path)]))['streams'][0]
        assert int(info['nb_frames'])==frames and info['avg_frame_rate']=='30/1'
movie('Film',322)
movie('Hare',139)
page="""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Genisis · Milestone 1 recovery</title>
<style>
body{background:#17211e;color:#f5efdc;max-width:1510px;margin:auto;padding:3vw;font:17px/1.5 system-ui}h1,h2{font:normal 2.2em Georgia,serif}h1{font-size:3.2em;margin:.4em 0}a,summary{color:#ebc484}summary{cursor:pointer;padding:1em 0}p{max-width:85ch}img,video{display:block;width:100%}section{display:grid;grid-template-columns:1fr 1fr;gap:12px}figure{margin:0}figcaption{color:#b4ccc1;padding:.6em 0}details{margin-top:1em;border-top:1px solid #618272}
</style><body><small>GENISIS &nbsp; / &nbsp; MILestone 1 &nbsp; / &nbsp; RECOVERY</small><h1>The recovered cast</h1>
<p>On the left is original Milestone 1 evidence. On the right is a new Unreal run with the published cast, original playback timing, camera, light and post settings. The surrounding woodland, terrain and water are the newer versions, so foliage, shadows and background pixels differ. Select a still for its full frame.</p>""".replace('MILestone','MILESTONE')
def pic(key,label):
    path=base/(key+'.png')
    assert path.is_file(),path
    return f'<figure><a href="../{key}.png"><img loading="lazy" src="../{key}.png" alt="{label}"></a><figcaption>{label}</figcaption></figure>'
def pair(key):
    return '<section>'+pic('Final'+key,'Historical · '+key.split('/')[-1])+pic('Recovered'+key,'Recovered · '+key.split('/')[-1])+'</section>'
page+=pair('Stills/Exchange')
run('-i',base/'FinalStills/Exchange.png','-i',base/'RecoveredStills/Exchange.png','-filter_complex',
    '[0:v]crop=1240:1010:340:35[a];[1:v]crop=1240:1010:340:35[b];[a][b]hstack,scale=1600:-2','-frames:v','1',out/'Matched.png')
for mode,title in [('Film','Conversation'),('Hare','Hare movement')]:
    page+=f'<h2>{title}</h2><video controls muted preload="metadata" src="{mode}.mp4"></video>'
page+='<h2>Deformation findings</h2><p>Crossed arms penetrate the tunic on all three male builds. The winter forearms also intersect. The raised-arm reach stretches shoulder edges. The hare has pronounced torso stretch during Bound. No animation, mesh or weight has been corrected.</p>'
page+=pair('Fit/Fit084')+pair('Winter/Fit084')
for title,items in [('Other angles',['Stills/'+n for n in ('Close','Side','Rear','Above','Night','Village')]),
    ('Alternate cast and gait',['Swap/Exchange','Pilot/Pilot08','Pilot/Pilot24','Pilot/Pilot40','Pilot/Pilot56'])]:
    page+=f'<details><summary>{title}</summary>'+''.join(pair(k) for k in items)+'</details>'
page+='<h2>Current game lighting</h2><section>'+pic('RestoredStills/Exchange','Clearing')+pic('RestoredField/Circle','Generated camp · seed 473')+'</section>'
for name,label in [('RecoveredOrbit','Turnarounds · M1 lighting'),('RestoredLive','Conversation · real time'),('RestoredFieldRun','Generated settlement')]:
    assert (base/(name+'.mp4')).is_file()
    page+=f'<details><summary>{label}</summary><video controls muted preload="metadata" src="../{name}.mp4"></video></details>'
for item in ['Camera.json','Conversion.txt','Deformation.txt','Contacts53.txt','Pair.txt','Bind.log','Storage.log']:
    assert (out/item).is_file()
    page+=f'<a href="{item}">{item}</a> &nbsp; '
(out/'Review.html').write_text(page+'</body></html>',encoding='utf-8')
