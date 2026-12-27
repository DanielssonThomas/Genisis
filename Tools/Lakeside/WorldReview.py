"""Build the offline M2 contact sheets, check camera parity and summarize measured samples."""
import csv, math, re
from pathlib import Path
from html import escape

lake=Path(__file__).resolve().parents[2]/'Saved'/'Lake'
def read(name):
    return (lake/name).read_text(encoding='utf-8-sig',errors='replace')
def log(scene):
    data=read('M2'+scene+'/log.txt')
    assert not re.search('LogTemp: Error|Failed to compile Material|Fatal error|Target FAIL|Lake selection FAIL',data),scene
    return data
def match(before,after,view):
    for pattern in [r'Lake seed=.*',r'Graphics invariant PASS frame 1 state .*','Lake '+view+' t=.*']:
        values=[re.search(pattern,log(s))[0] for s in [before,after]]
        assert values[0]==values[1],(view,values)
        evidence.add(values[0])

evidence=set()
for suffix in ['','0','1','2']:
    assert log('Final'+suffix+'Targets').count('Target PASS')==18
    assert log('Final'+suffix+'Stills').count('Lake selection PASS')==3
    assert 'Lake disk reload PASS' in log('Final'+suffix+'Stills')
    for pose in ['Close','Village','Valley','Night','NightVillage','NightValley']:
        match('Base'+suffix+'Stills','Final'+suffix+'Stills',pose)
for r in '012':
    match(f'BaseR{r}Atlas',f'FinalR{r}Atlas','World731')
    for stage in ['Base','Final']:
        assert 'Survey range='+['180','320','500'][int(r)] in log(f'{stage}R{r}Atlas')
match('BaseField','FinalField','Camp')
match('BaseStudy','FinalStudy','Lit')
for n in [731,473,882,97,1907]:
    assert f'Lake World{n} t=360' in log(f'Seed{n}Atlas')
for name in ['FinalTrack','FinalWalkTrack']:
    assert log(name).count('Target PASS')==6
assert log('CookTargets').count('Target PASS')==18
assert 'Aged camp t=1200 roofs=22' in log('FinalAgedFieldBench')
assert 'calls=0 lines=' in log('FinalFieldRun')
for name in ['BaseZoom','FinalZoom','BaseCampZoom','FinalCampZoom']:
    assert log(name).count('Tracing Screenshot "Frame')==361,name
assert 'Lake disk reload PASS' in log('CookStills')
assert '35 approved objects' in read('../M2Assets.log')
assert 'BUILD SUCCESSFUL' in read('../M2Package.log')
assert 'Result: Succeeded' in read('../M2Compile.txt')
assert 'Replay.cpp' in read('../M2Check.log')
gates=['SourceStorage','SourceInspection','SourceDesktop','SourceObserver','CookInspection','CookStorage']
for gate in gates:
    assert 'gate: PASS' in read('M2'+gate+'Check.log'),gate

html=['''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Genisis · World and selection</title><style>
:root{color-scheme:dark;--leaf:#9ee3c3;--line:#36473f}
*{box-sizing:border-box}body{margin:0 auto;padding:0 4vw 10vh;max-width:1700px;background:#101917;color:#ebeee6;font:16px/1.6 "Segoe UI",sans-serif}
nav{display:flex;flex-wrap:wrap;gap:8px 26px;padding:20px 0;border-bottom:1px solid var(--line)}
a{color:var(--leaf);text-decoration:none}a:hover{text-decoration:underline}nav a{font-size:14px}
h1,h2{font:normal clamp(38px,5vw,76px)/1.08 Georgia,serif;margin:18px 0}h2{font-size:clamp(28px,3vw,42px)}
h3{margin:32px 0 8px}p,summary{max-width:84ch;color:#c5d2c9}small{color:#e2bb7e;letter-spacing:2px;text-transform:uppercase}
section,header{padding:42px 0;border-bottom:1px solid var(--line)}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(465px,100%),1fr));gap:22px}
.pair{display:grid;grid-template-columns:1fr 1fr;gap:14px}figure{margin:0;min-width:0}img,video{width:100%;display:block;border-radius:6px;aspect-ratio:16/9;background:#080e0c}
figcaption{font-size:14px;color:#cadad0;margin:6px 0 12px}.lead{max-width:1070px;margin:32px auto 0}
summary{cursor:pointer;color:var(--leaf);margin:18px 0}table{border-collapse:collapse;font-variant-numeric:tabular-nums;width:100%;font-size:14px;white-space:nowrap}th,td{text-align:right;border-bottom:1px solid var(--line);padding:11px 9px}td:first-child,th:first-child{text-align:left}th{color:var(--leaf)}
@media(max-width:820px){.pair{grid-template-columns:1fr}section{padding:28px 0}}
</style><nav><strong>GENISIS</strong><a href="#views">Before &amp; after</a><a href="#seeds">Worlds</a><a href="#motion">Motion</a><a href="#targets">Selection</a><a href="#quality">Presets</a><a href="#diagnosis">Diagnostics</a><a href="#speed">Performance</a><a href="#proof">Verification</a></nav>
<header><small>Graphics milestone 2 &nbsp; / &nbsp; UE 5.7 · Windows</small><h1>From the clearing to the valley</h1>
<p>Pull back from the campfire to see where the woods thin out along the river. Gold marks the object under the pointer. Mint follows a selection as it moves. Press Z to cycle overlapping subjects.</p>
<a href="Genisis-M2.mp4">Open the silent preview ↗</a> &nbsp; · &nbsp; <a href="M2Package/Windows/Genisis.exe">Windows Development build ↗</a>
<div class="lead"><video controls preload="metadata" poster="M2FinalStills/Village.png" src="Genisis-M2.mp4"></video></div></header>''']
def section(anchor,label,copy):
    html.append(f'<section id="{anchor}"><small>Genisis &nbsp; / &nbsp; {anchor}</small><h2>{label}</h2><p>{copy}</p>')
def image(scene,caption):
    path=f'M2{scene}.png'
    return f'<figure><a href="{path}" target="_blank"><img loading="lazy" src="{path}" alt="{escape(caption)}"></a><figcaption>{escape(caption)}</figcaption></figure>'
def grid(items,style='grid'):
    html.append(f'<div class="{style}">'+''.join(items)+'</div>')
def pair(name,a,b):
    html.append('<h3>'+name+'</h3>')
    grid([image(a,'Before · recovered M1'),image(b,'After · M2')],'pair')
def movie(name,title):
    return f'<figure><video controls preload="metadata" src="M2{name}.mp4"></video><figcaption>{title}</figcaption></figure>'
end='</section>'
section('views','Matched viewpoints','Click an image to open its full-resolution PNG. The world survey uses the ordinary generator with exploration revealed. The lakeside clearing holds two settlers at noon, clear weather, manual exposure −2.1, Ultra at 1920 × 1080. The camp holds eight settlers at tick 285.')
pair('World · seed 731 · 500 m range','BaseR2Atlas/World731','FinalR2Atlas/World731')
for pose,label in [('Close','Close · reference clearing'),('Village','Village · reference clearing'),('Valley','Maximum zoom out · unlimited range'),('Selection','Resident inspector')]:
    pair(label,'BaseStills/'+pose,'FinalStills/'+pose)
pair('Generated camp · seed 473','BaseField/Camp','FinalField/Camp')
html.append('<details><summary>Night and shorter draw ranges</summary>')
for view in ['Night','NightVillage','NightValley']: pair(view,'BaseStills/'+view,'FinalStills/'+view)
for r,name in enumerate(['180 m','320 m']): pair(name,f'BaseR{r}Atlas/World731',f'FinalR{r}Atlas/World731')
html.append('</details>'+end)
section('seeds','Five seeded valleys','Each row pairs the complete 1 km² world at 0.16 zoom with a closer overhead survey at 0.31. Look for changes in the bends of the river, upland spurs, marsh and canopy boundaries.')
for n in [731,473,882,97,1907]:
    grid([image(f'Seed{n}Atlas/{kind}{n}',f'Seed {n} · {kind}') for kind in ['World','Survey']],'pair')
html.append(end)
section('motion','Continuous zoom and movement','These 30 fps captures use fixed simulation steps. The first pair follows a regular camp through the full 110 to 0.16 round trip at 500 m. In the baseline, exploration clouds vanish in bands. Muted ground now identifies unknown territory. The second pair repeats the original 69 to 0.16 clearing path.')
grid([movie('BaseCampZoom','Before · regular camp'),movie('FinalCampZoom','After · regular camp'),
      movie('BaseZoom','Before · reference clearing'),movie('FinalZoom','After · reference clearing'),
      movie('FinalWalkTrack','Resident · hover, select and follow'),movie('FinalTrack','Hare · switch target and follow the bound'),
      movie('FinalFieldRun','Ordinary offline conversation · seed 473'),image('FinalAgedFieldBench/Settlement','Ordinary camp after 1,200 simulated seconds')],'pair')
html.append(end)
section('targets','What the pointer selects','Controller inputs drive the real inspector in a disposable scene. The tour adds animals, a built shelter, storage and dropped timber. The occluded portion of a selected subject stays hidden. The boar check removes an earlier instance and verifies the index after repacking.')
grid([image('FinalTargets/'+name,label) for name,label in [
    ('Overlap','Front resident'),('Cycle','Z · back resident'),('HoverTree','Hover · gold'),('Tree','Selection · mint'),
    ('Forest','Single woodland tree'),('Distant','Small target · 2.3 zoom'),('Loose','One loose stone'),('Depleted','Selection clears after gathering loose stock'),
    ('Logs','Dropped timber'),('Rack','Installed rack'),('House','Completed shelter'),('Fire','Campfire'),('Water','Water intake'),
    ('Reeds','Reed bed'),('Berries','Berry bushes'),('Boar','Boar'),('Bear','Bear')]]+
    [image('FinalStills/Site','Actual survey cord and delivered timber'),image('FinalStills/Quarry','One fractured shelf')])
html.append(end)
section('quality','Four presets, one world','Camera, time, seed and weather stay fixed. All four tiers ran the same controller assertions. Low also uses the enlarged interface during the target tour.')
for shot in ['Stills/Village','Stills/Valley','Targets/Tree']:
    grid([image('Final'+s+shot,label) for s,label in zip(['0','1','2',''],['Low','Medium','High','Ultra'])],'pair')
html.append(end)
section('diagnosis','Separating the causes','The old fine pigment sampled on coarse vertices reproduces stripes. The recovered generator already filters this signal. The repeating grid did not recur in the five current surveys. Isolating terrain removes the crowns and exposes the same river and slopes. The largest remaining loss of detail came from camera distance culling. Compare the finite and unlimited views above.')
grid([image('BaseSampling/Valley','Positive control · coarse pigment sampling'),image('BaseUniform/Valley','Uniform pigment'),image('Seed731Atlas/Bare','Terrain and water only'),image('Seed731Atlas/Pigment','Unlit terrain')],'pair')
html.append('<details><summary>Lighting, normals and camera controls</summary>')
for name in ['Lit','Unlit','Base','Normal','NoShadows','LongShadow','NoFog','NoPost','Mip','Uniform','Moved','Rotated']:
    pair(name,'BaseStudy/'+name,'FinalStudy/'+name)
html.append('</details>'+end)
section('speed','Time and memory','RTX 4070 SUPER · source editor game · 1920 × 1080 · uncapped · requested 1×. Each run excludes 10 s of warm-up and samples 20 s without recording video. Times are milliseconds. Game, render and GPU counters overlap. Click a case for the raw samples.')
html.append('<div style="overflow:auto"><table><tr><th>Scene</th><th>Frames</th><th>p50</th><th>p95</th><th>p99</th><th>Game p50</th><th>Render p50</th><th>GPU p50</th><th>GPU p95</th><th>RAM MiB</th><th>VRAM MiB</th><th>Clock</th></tr>')
def pct(seq,q=.5):
    return f'{sorted(seq)[math.ceil(len(seq)*q)-1]:.2f}'
for key,title in [('Base','8 · Ultra · before'),('Final','8 · Ultra · after'),('Base30','30 · High · before'),('Final30','30 · High · after'),('FinalAged','30 · High · day two')]:
    folder=f'M2{key}FieldBench/'
    rows=[list(map(float,row)) for row in csv.reader(read(folder+'timing.csv').splitlines()) if row]
    wall,game,render,gpu,clock,calls=zip(*rows)
    elapsed=wall[-1]-wall[0]
    assert elapsed>19 and max(calls)==0 and min(gpu)>=0
    intervals=[(b-a)*1000 for a,b in zip(wall,wall[1:])]
    ram=round(max(map(int,read(folder+'resident.txt').split()))/1048576) if (lake/folder/'resident.txt').exists() else '—'
    vals=[len(rows),pct(intervals),pct(intervals,.95),pct(intervals,.99),pct(game),pct(render),pct(gpu),pct(gpu,.95),ram,
          max(map(int,read(folder+'vram.txt').split())),f'{(clock[-1]-clock[0])/elapsed:.2f}×']
    html.append(f'<tr><td><a href="{folder}timing.csv">{title}</a></td>'+''.join(f'<td>{x}</td>' for x in vals)+'</tr>')
    print(title,*vals)
html.append('</table></div><p>Clock measures village seconds per wall second. The 30-person opening meeting holds the clock for the entire sample. Day two uses a wider camera with the HUD and 22 roofs. RAM is the sampled process working set. VRAM is the sampled whole adapter including other processes. These are single runs with offline decisions.</p>'+end)
section('proof','Evidence and boundaries','All 35 protected files matched the approved Blender 5.3.1 recovery pin 8669a23. No character or animal generator ran. The known sleeve and bind-pose issues remain documented in the recovery handover. Tests cover this machine and scripted cases. No simultaneous inference workload, hardware DPI matrix or exhaustive terrain and animation combinations were tested.')
(lake/'M2Match.txt').write_text('\n'.join(sorted(evidence)),encoding='utf8')
links=[('../M2Assets.log','Protected assets'),('../M2Check.log','Portable suite'),('../M2Compile.txt','Editor build'),('../M2Package.log','Full cook'),
       ('M2Match.txt','Matched cameras'),('M2FinalTargets/log.txt','Target tour'),('M2CookTargets/log.txt','Cooked tour'),('M2CookStills/log.txt','Cooked reload'),
       ('M2FinalTrack/log.txt','Hare tracking'),('M2FinalWalkTrack/log.txt','Resident tracking'),('M2Zoom.txt','Zoom differences'),
       ('../../Evidence/Graphics-2.md','Reproduction notes'),('../../Evidence/M1-Recovery.md','Recovery handover')]
for test in ['Base','Final','Base30','Final30','FinalAged']:
    for stem in ['resident','vram']:
        links.append(('M2'+test+'FieldBench/'+stem+'.txt',test+' '+stem))
for suffix,label in [('0','Low'),('1','Medium'),('2','High')]:
    links.append(('M2Final'+suffix+'Targets/log.txt',label+' targets'))
links.extend(('M2'+g+'Check.log',g) for g in gates)
html.append(' · '.join(f'<a href="{path}">{label}</a>' for path,label in links)+end+'</html>')
page='\n'.join(html)
for link in re.findall(r'(?:src|href)="([^"#]+)"',page):
    assert (lake/link).is_file() and (lake/link).stat().st_size>0,link
(lake/'M2Review.html').write_text(page,encoding='utf8')
print('Validated',page.count('<img '),'images and',page.count('<video '),'videos')
