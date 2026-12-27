"""Make a local, self-contained index to the three controlled Unreal captures."""
from pathlib import Path
import subprocess,html,re,zipfile,sys
from html.parser import HTMLParser
base=Path(__file__).resolve().parents[2]/'Saved'/'Lake'
versions=['One','Rejected','Candidate']
names=['Milestone 1','Rejected 1.5','Corrected candidate']
def camera(folder):
    log=(base/folder/'log.txt').read_text(encoding='utf-8-sig',errors='replace')
    preset=re.search(r'Lake seed=\d+ tier=\d+ effects=\d+ \d+x\d+',log)
    assert preset and 'tier=3' in preset[0],folder
    shots=re.findall(r'Lake \w+ t=\d+ focus=[^\r\n]+',log)
    assert not re.search(r'LogTemp: Error|Failed to compile Material|missing bUsedWithMorphTargets',log),folder
    return preset[0],shots

for mode,count in [('Proof',14),('Garden',11),('Field',6),('Atlas',4)]:
    controls=[camera(v+mode) for v in versions]
    assert len(controls[0][1])==count and all(x==controls[0] for x in controls),mode
    print('Matched',count,mode,'views across all 3 projects')

def make_strip(target,paths,crop,width,height,columns):
    tiles=[]
    args=['ffmpeg','-v','error','-y']
    for i,path in enumerate(paths):
        args+=['-i',str(base/(path+'.png'))]
        tiles.append(f'[{i}:v]crop={crop},scale={width}:{height}:flags=lanczos,setsar=1[v{i}]')
    grid='|'.join(f'{i%columns*width}_{i//columns*height}' for i in range(len(paths)))
    layout=''.join(f'[v{i}]' for i in range(len(paths)))+f'xstack=inputs={len(paths)}:layout={grid}[grid]'
    subprocess.run(args+['-filter_complex',';'.join(tiles+[layout]),'-map','[grid]','-frames:v','1',str(base/(target+'.png'))],check=True)
for path in base.glob('Land*.ppm'):
    subprocess.run(['ffmpeg','-v','error','-y','-i',str(path),str(path.with_suffix('.png'))],check=True)
make_strip('Shoulders',[v+'Proof/FinnQuarter' for v in versions],'628:632:646:6',510,514,3)
make_strip('Meeting',[v+'Garden/Faces' for v in versions],'1360:928:284:42',580,396,3)
make_strip('Individuality',['CorrectIdentity/'+s+str(i) for s in ['Mara','Finn'] for i in range(4)],'616:1060:652:0',310,534,4)
make_strip('Watershed',[v+'Atlas/World731' for v in ['Rejected','Candidate']],'1040:1040:440:20',700,700,2)
make_strip('FiveWorlds',[('Candidate' if k==731 else 'Final'+str(k))+'Atlas/World'+str(k) for k in (731,473,882,97,1907)],'1040:1040:440:20',360,360,5)

def pic(src,label='',css=''):
    return f'<figure class="{css}"><a href="{src}.png" target="_blank"><img loading="lazy" src="{src}.png" alt="{label}"></a><figcaption>{label}</figcaption></figure>'
def row(src,labels=names,css=''):
    return '<div class="row '+css+'">'+''.join(pic(p,n) for p,n in zip(src,labels))+'</div>'
def compare(suffix,css=''):
    return row([v+suffix for v in versions],css=css)
def film(src,label):
    return f'<figure><video controls playsinline preload="metadata" muted src="{src}.mp4"></video><figcaption><a href="{src}.mp4">{label} ↗</a></figcaption></figure>'

page="""<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Genisis · Lakeside art review</title>
<style>
*{box-sizing:border-box}body{margin:0 auto;background:#101c1b;color:#f2ecdc;font:16px/1.53 system-ui;max-width:1840px;padding:3vw}
h1,h2,h3{font-family:Georgia,serif;font-weight:400;line-height:1.04;letter-spacing:-.025em}
h1{font-size:clamp(46px,6.6vw,104px);max-width:1050px;margin:.32em 0}
h2{font-size:clamp(31px,3.8vw,60px);margin:1.2em 0 .4em}
h3{font-size:28px;margin:1.4em 0 .5em}
p{color:#c3d2c8;max-width:880px}nav{display:flex;gap:1.6em;flex-wrap:wrap;padding:16px 0;border-top:1px solid #53675b;border-bottom:1px solid #53675b}
a{color:#efcc88;text-decoration:none}a:hover{text-decoration:underline}figure{margin:0;min-width:0}img,video{width:100%;display:block;border-radius:4px}figcaption,small{font-size:14px;color:#b5caba;margin:8px 0}
.row,.split,.four{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px;margin:16px 0 24px}.split{grid-template-columns:1fr 1fr}.four{grid-template-columns:repeat(4,minmax(0,1fr))}
.crop img{aspect-ratio:4/5;object-fit:cover}.upper img{aspect-ratio:1;object-fit:cover;object-position:50% 12%}
h4{letter-spacing:.18em;color:#e5bc77;font-size:12px;text-transform:uppercase}details{border-top:1px solid #476158;margin:18px 0}summary{cursor:pointer;padding:15px 0;font-weight:550;color:#f4d394}
button{background:#ffdf9c;color:#182a1f;padding:9px 18px;font:inherit;border:0;border-radius:22px;cursor:pointer}table{border-collapse:collapse;width:100%;margin:1em 0;max-width:950px}td,th{text-align:right;border-bottom:1px solid #49635c;padding:.5em}th{color:#efcc88}th:first-child,td:first-child{text-align:left}pre{overflow:auto;color:#bedfcb;background:#142522;padding:20px}
@media(max-width:740px){.row,.four,.split{grid-template-columns:1fr}.crop img,.upper img{aspect-ratio:auto}body{padding:5vw}}
</style></head><body>
<h4>Genisis &nbsp; / &nbsp; Milestone 1.5 &nbsp; / &nbsp; Artistic review pending</h4>
<h1>Back at the lake</h1>
<p>Choose any image to inspect its original frame. In controlled groups the order is Milestone 1, the rejected 1.5 and the corrected candidate. The original drawing sets the visual target.</p>
<nav><a href="#models">Silhouettes</a><a href="#motion">Motion</a><a href="#camp">Settlement</a><a href="#land">Worlds</a><a href="#cost">Performance</a><a href="../../Evidence/Lakeside-Correction.md">Method</a></nav>
"""
page+='<div class="split">'+pic('Art15Concept','Original concept · supplied reference')+pic('CorrectStills/Exchange','Candidate · live game assets at the clearing')+'</div>'
page+='<h2 id="models">The same pose, three builds</h2><p>Seed 731, noon, Ultra, 1920 × 1080. The isolated subjects use one set of animation tracks, with the same materials, light rig, camera and environment. The tighter views are crops of those frames.</p>'
page+=pic('Meeting','Milestone 1                                      ·                                      Rejected 1.5                                      ·                                      Corrected')
page+=compare('Proof/FinnQuarter','upper')
for subject in ('Finn','Mara','Hare'):
    page+=f'<details><summary>{subject} · front, three-quarter, side and rear</summary>'
    for angle in ('Front','Quarter','Side','Rear'):
        page+='<h3>'+angle+'</h3>'+compare('Proof/'+subject+angle,'crop')
    page+='</details>'
page+='<h3>Hands and shoulders</h3>'+compare('Garden/Hands')
page+='<details><summary>Candidate in its revised pose and alternate outfits</summary>'
page+=row(['CorrectGarden/Faces','CorrectGarden/Hands'],['New pose · conversation','New pose · wrists and palms'],'split')
page+=row(['CorrectFit/Fit024','CorrectFit/Fit084','CorrectWinter/Fit024','CorrectWinter/Fit084'],['Bend','Reach','Winter bend','Winter reach'],'split')+'</details>'
page+='<h3>One wardrobe, four profiles</h3><p>For each character, the same mesh, hairstyle, dyes, camera and resting pose show changes in height, build, shoulder width, torso length, jaw, posture and hemline. Each column uses the same profile on both characters.</p>'
page+=pic('Individuality','Neutral · compact · tall · forward-leaning')
page+='<details><summary>Full frames and blink study</summary>'
for subject in ('Mara','Finn'):
    page+=row(['CorrectIdentity/'+subject+str(i) for i in [0,4]],['Open','Closed'],'split')
page+='</details><h2 id="motion">In motion</h2><p>These are 30 fps viewport recordings. The motion comparisons use the authored clips from each asset set on the same playback clock. Look for when the listener unfolds his arms, where the wrists land and how the hare pushes off.</p>'
for mode,title in [('Film','Conversation'),('Hare','Hare movement')]:
    page+=f'<section><h3>{title}</h3><button onclick="together(this)">Play together from start</button> <button onclick="pauseAll()">Pause</button>'
    page+='<div class="row">'+''.join(film(v+mode,n) for v,n in zip(versions,names))+'</div></section>'
page+='<div class="split">'+film('CorrectOrbit','Candidate · three turnarounds')+film('CorrectZoom','Candidate · clearing to maximum overview')+'</div>'
page+='<h2 id="camp">Away from the clearing</h2><p>Eight settlers on seed 473. The opening camera looks into a procedurally generated camp with the normal exploration limits. The same generated ground and lighting are used for all three models.</p>'
page+=compare('Field/Circle')+compare('Field/Path')+'<div class="split">'+pic('CorrectField/Observer','Ordinary observer interface')+film('CorrectFieldRun','Ordinary settlement in play')+'</div>'
page+='<details><summary>Other viewpoints and all quality settings</summary>'+compare('Field/Bank')+compare('Field/Woods')
page+=row(['Correct'+t+'Field/Camp' for t in ('0','1','2','')],['Tier 0','Tier 1','Tier 2','Tier 3'],'split')+'</details>'
page+='<h3>Woodland and shallows</h3><div class="row">'
for n in ('Spruce','Lagoon','Timber','Bark','Reeds','Stone','Daisies','Brook','Bough'):
    page+=pic('CorrectGarden/'+n,n)
page+='</div><details><summary>Archived lighting and ground comparison</summary><p>These older frames retain the settings from their respective reviews. Use the controls above for a fixed-light assessment.</p>'
for suffix in ['Stills/Village','Garden/Faces','Field/Camp','Stills/Valley']:
    page+=row([p+suffix for p in ['Start15','Review15','Correct']])
page+='</details>'
page+='<h2 id="land">The whole valley</h2><p>The old biome signal repeated every 349 metres east and 273 metres south. On seed 731 the same region recurred at those distances in 95.9% of comparisons. The revised result is 43.4%. The score detects that particular pattern. It is not a general measure of naturalness.</p>'
page+=pic('Watershed','Seed 731 · old geography on the left, corrected on the right')
page+='<details><summary>Isolate the layers · seed 731</summary>'
for layer,caption in [('World731','Maximum zoom out'),('Bare','With instance batches hidden'),('Pigment','Unlit ground and water'),('Survey731','Closer overhead view')]:
    page+='<h3>'+caption+'</h3>'+compare('Atlas/'+layer)
page+=pic('Land731old','Legacy simulation · relief, biome and collidable woodland')+'</details>'
page+='<p>Full-map survey at zoom 0.16 and pitch 81°. Each diagnostic reads from left to right as elevation, biome and generated collision trees. Green marks forest, clay marks rocky high ground and blue-green marks wetland. The blue line follows the channel. The overhead inset uses zoom 0.31.</p>'
page+=pic('FiveWorlds','Seeds 731 · 473 · 882 · 97 · 1907')
for key in [731,473,882,97,1907]:
    folder='CandidateAtlas' if key==731 else f'Final{key}Atlas'
    page+=f'<details><summary>World {key} · full frames and simulation maps</summary>'
    page+=row([f'{folder}/World{key}',f'{folder}/Survey{key}'],['Full world','Survey'],'split')+pic('Land'+str(key),'Portable terrain data')+'</details>'
page+='<details><summary>Fresh Win64 package and real-time recording</summary><div class="split">'+pic('CookedCorrectionStills/Exchange','Packaged clearing')+pic('CookedCorrectionField/Circle','Packaged settlement')+pic('CookedCorrectionIdentity/Mara3','Packaged profile study')+film('CorrectLive','Real-time conversation')+'</div></details>'
page+='<h2 id="cost">Performance and limits</h2>'
page+='<p>RTX 4070 SUPER, 1920 × 1080. The clearing benchmarks use tier 3. The earlier settlement benchmark uses tier 2. Compare it with Correct2FieldBench. Correct0 and Correct1 are the lower tiers and CorrectFieldBench uses tier 3. Each offline run uses a ten-second warmup followed by twenty seconds of frame intervals. Times are milliseconds in median, p95, p99 and maximum order. VRAM is the total adapter reading. The previous runs are historical measurements.</p>'
raw=(base/'Performance.txt').read_text(encoding='utf-8-sig')
page+='<table><thead><tr><th>Scene</th><th>Tier</th><th>Median</th><th>p95</th><th>Peak</th></tr></thead><tbody>'
for key,scene,tier in [('Review15Bench','Prior clearing',3),('CorrectBench','Clearing',3),('Review15FieldBench','Prior camp',2),('Correct2FieldBench','Camp',2),('Correct0FieldBench','Camp',0),('Correct1FieldBench','Camp',1),('CorrectFieldBench','Camp',3)]:
    frame=raw.split(key+' ',1)[1].splitlines()[1].split()
    assert frame[0]=='frame'
    page+=f'<tr><td>{scene}</td><td>{tier}</td><td>{frame[1]}</td><td>{frame[2]}</td><td>{frame[4]}</td></tr>'
page+='</tbody></table><details><summary>Thread, GPU and frame measurements</summary><pre>'+html.escape(raw)+'</pre></details>'
page+='<p>The candidate costs 0.50 ms more at p95 in the clearing and 0.37 ms more in the tier 2 settlement. The largest single settlement frame was 33.30 ms. The real-time recording used all 322 samples.</p>'
page+='<p>The candidate has a lower shoulder cap and a more continuous sweep. The folded arms still read more loosely than the drawing. Direct sun makes a noticeable stripe under the fringe. The outskirts of the settlement still show the faceted exploration boundary. These are points for artistic review.</p>'
page+='<nav><a href="Performance.txt">Timing</a><a href="Recordings.txt">Clip metadata</a><a href="Correct.txt">Blender and contact checks</a><a href="Correct-import.log">Unreal import</a><a href="ExchangeTest.txt">Two-person clearance</a><a href="checkFinal.txt">Portable checks</a><a href="geography.txt">Map samples</a><a href="CorrectLive/cadence.txt">Real-time sampling</a><a href="Genisis-Art15.mp4#t=41,47">Original overview at 00:41</a></nav>'
page+="""
<script>
const all=[...document.querySelectorAll('video')];
function pauseAll(){all.forEach(v=>v.pause())}
function together(button){
 pauseAll(); const group=[...button.closest('section').querySelectorAll('video')];
 group.forEach(v=>{v.currentTime=0;v.muted=true;v.playbackRate=1});
 Promise.all(group.map(v=>v.readyState>=3?Promise.resolve():new Promise(ok=>v.addEventListener('canplay',ok,{once:true})))).then(()=>group.forEach(v=>v.play()));
 group.forEach(v=>{if(v.readyState<3){v.preload='auto';v.load()}});
}
</script></body></html>"""
class Validate(HTMLParser):
    files=set()
    def handle_starttag(self,tag,attrs):
        for k,v in attrs:
            if k in ('href','src') and not v.startswith('#'):
                target=base/v.split('#')[0]
                assert target.is_file() and target.stat().st_size>0,target
                self.files.add(target.resolve())
Validate().feed(page)
(base/'Correction.html').write_text(page,encoding='utf-8')
print('Validated',len(Validate.files),'linked files in',base/'Correction.html')
if '--zip' in sys.argv:
    with zipfile.ZipFile(base/'Genisis-art-review.zip','w',compression=zipfile.ZIP_DEFLATED,compresslevel=1) as archive:
        for path in sorted(Validate.files | {base/'Correction.html'}):
            archive.write(path,path.relative_to(base.parents[1]))
    print('Open Saved/Lake/Correction.html after extraction')
