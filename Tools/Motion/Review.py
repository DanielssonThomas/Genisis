"""Build the offline review. Verify all linked files and the decoded video streams."""
import csv,os,re,sys
from html import escape
from pathlib import Path
import subprocess as sp
from Preview import lake,feelings,info

root=lake.parents[1]
here=Path(__file__).resolve().parent
os.chdir(lake)
Path('Posters').mkdir(exist_ok=True)
clips=[]
def player(key,title,description='',at=1.2,full=False,loop=False):
    fps=15 if key.startswith('Rig') or key in ('Feet','Arms','Belly') else 30
    frames=info(key,fps)
    poster='Posters/'+key+'.jpg'
    if not Path(poster).exists() or Path(poster).stat().st_mtime<Path(key+'.mp4').stat().st_mtime:
        sp.run(['ffmpeg','-v','error','-y','-ss',str(at),'-i',key+'.mp4','-frames:v','1',
                '-q:v','3',poster],check=True)
    tag=escape(title)
    clips.append(key)
    buttons=''.join(f'<button data-rate="{r}" aria-pressed="{str(r==1).lower()}">{r}×</button>' for r in (.25,.5,1))
    return f"""<figure class="{'full' if full else ''}" id="{key}">
    <video data-fps="{fps}" aria-label="{tag}" controls muted playsinline preload="metadata" {'loop' if loop else ''} src="{key}.mp4" poster="{poster}"></video>
    <div class="row">{buttons}<button data-step="-1" aria-label="Previous frame">−1f</button><button data-step="1" aria-label="Next frame">+1f</button>
    <button data-loop aria-pressed="{str(loop).lower()}">Loop</button><output>0.00 s</output><a href="{key}.mp4">{key} · {frames/fps:.1f}s ↗</a></div>
    <h3>{tag}</h3><p>{description}</p></figure>"""

def section(anchor,heading,intro,*cards,mini=False):
    return f'<section id="{anchor}"><h2>{heading}</h2><p>{intro}</p><div class="grid {"mini" if mini else ""}">'+''.join(cards)+'</div></section>'

def table(rows):
    def row(data,cell):
        return '<tr>'+''.join(f'<{cell}>{escape(str(v))}</{cell}>' for v in data)+'</tr>'
    return '<table><thead>'+row(rows[0],'th')+'</thead><tbody>'+''.join(row(r,'td') for r in rows[1:])+'</tbody></table>'

def measurements():
    rows=[['Scene','Revision','Frames','p50','p95','p99','Game','Render','GPU','RAM','VRAM','Clock/s']]
    for name,title in [('8','8 · Ultra'),('30','30 · High'),('Aged','Developed · High')]:
        for label in ('Before','After'):
            directory=Path(label+name+'FieldBench')
            output=sp.check_output([sys.executable,str(here.parent/'Lakeside'/'Measure.py'),str(directory)],text=True)
            data=[r.split() for r in output.splitlines()]
            ram=max(map(int,(directory/'resident.txt').read_text(encoding='utf-8-sig').splitlines()))
            rows.append([title,label,data[0][1],*data[1][1:4],*[d[1] for d in data[2:5]],round(ram/1048576),data[0][4],data[0][-1]])
    with open('Measurements.csv','w',encoding='utf-8-sig',newline='') as f:csv.writer(f).writerows(rows)
    return table(rows)+'<a href="Measurements.csv">Download measurements</a>'

def build():
    content=player('Genisis-M3','The full sequence','Full-speed viewport footage · 30 fps · <a href="chapters.txt">Chapter times</a>. The isolated studies deliberately force state changes. Generated camp scenes use simulation decisions.',29.2,True)
    content+=section('movement','01 &nbsp; Movement and weight','Compare the same follow path and camera at both revisions. The left panel is Milestone 2. The right panel uses the new action library.',
        player('WalkCompare','Follow the settler','<a href="BeforeTrack.mp4">Before</a> · <a href="WalkerTrack.mp4">After</a>. Watch the transition from dialogue into travel.',10.4,True),
        player('Game1','Walk, creep, run and vault','Forced displacement at different speeds, followed by a low jump and landing around 12 s. No jump command was added.',12.55),
        player('Turns','Decelerate and change heading','A shorter loop from the same study. Watch the planted foot during the pivot.',2.35,loop=True),
        player('Game3','Rested and tired','Two body types, separate idle phases. Fatigue swaps sides after six seconds.',7),
        player('WalkerTrack','Selection during travel','Controller input with live inspector, camera follow and outline. The camp decides when to move.',11))
    content+=section('voices','02 &nbsp; Speakers and listeners','The first two scenes use the offline dialogue flow. The comparison repeats the clearing. The last scene supplies lines and tone explicitly.',
        player('PairFilm','At the water’s edge','Two settlers exchange plans. The camera widens as the hare leaves.',3),
        player('GroupFieldRun','The opening meeting','Generated eight-person camp. Watch attention move between speakers while the village clock holds.',5),
        player('TalkCompare','Before and after','<a href="BeforeFilm.mp4">Original recording</a> · <a href="PairFilm.mp4">Current recording</a>',2,True),
        player('Game11','Agreement, doubt, anger and caution','Alternating speakers, relationship and tone changes. Four staged turns.',7.2),
        player('Game2','Twelve intentions','One uninterrupted 36-second take. The individual loops below each contain 90 frames.',16.3))
    content+=section('feelings','Gesture studies','Each line uses the runtime selector. These clips show one response per category. Variants can also use quieter head and shoulder cues.',
        *(player(key,key,loop=True) for key in feelings),mini=True)
    content+=section('wild','03 &nbsp; Wildlife','Hare motion uses the protected skeleton. Boars and bears articulate the existing rigid parts. Their feet and necks have a smaller range of motion.',
        player('Game4','Hare · four angles','Three seconds per view with a short hop, escape and feeding posture. Check the rear legs against the abdomen.',1.64),
        player('AnimalTrack','Follow a moving hare','Current outline and inspector. <a href="BeforeHare.mp4">Baseline hare study</a> · <a href="PackTrack.mp4">Packaged controller run</a>.',10.9),
        player('Boar','Boar · weight and rooting','Forage, flee, drink, graze, settle, rush. The last charge is a study input.',3.5),
        player('Bear','Bear · roll and reach','Longer stride with different forepaw timing. <a href="Game5.mp4">Both species together</a>.',2.2))
    content+=section('work','04 &nbsp; Work and interruption','These studies use disposable actor inputs. Locations change between workstations. Watch where the hands, props and target meet.',
        player('Game6','Lifting and carrying','Loose material, light and heavy timber, fibre, food, a drink and sleep.',4.6),
        player('Game7','Wood, quarry, post and craft','Three seconds per station. The tree is shaded. The post uses the existing tool silhouette.',4),
        player('Build','Shelter construction','Loop of the work cycle at a real post. Other fixtures reuse this motion.',1.75,loop=True),
        player('Game8','Interrupted assignments','Chopping gives way to making, delivery, injury, stone depletion and a drink. The focus is release and recovery, independent of worksite position.',4.8))
    content+=section('field','05 &nbsp; Beyond the clearing','Generated camps at tick 1200. Only camera and clock inputs are scripted. No actor, resource or outcome overrides.',
        player('Camp4-9','Pause, step, resume and accelerate','Paused → 1× at 1 s → pause at 3 s → one step at 3.43 s → 1× at 5 s → 5× at 6 s → 25× at 8 s → 1× at 10 s. Near, village and overview at 0, 5 and 9 s. <a href="Camp4-9/log.txt">Clock log</a>.',6.5),
        player('Camp4-10','A close encounter','Four settlers at 1×. Guard, collapse, recovery and another approach. <a href="Play4-10.mp4">Source build comparison</a>.',2.7),
        player('Camp14-10','By the shelter','A more crowded camp at 1×. The follow view can be partly obstructed by a post.',3.4),
        player('Camp6-10','A quieter interval','The camera stays on the resident while the simulation continues. A nearby building can obscure the feet.',5))
    content+=section('joints','06 &nbsp; Deformation under load','Crops from the original viewport frames, played at half speed with no generated in-between poses. The transport controls apply on top of that slowdown.',
        player('Arms','Shoulders, wrists and elbows','Fold, sharp emphasis and outward arc. Inspect the sleeve and pendant.',8),
        player('Feet','Knees, shins and boots','Walk into the stop, pivot and low gait. Observe ankle height and knee bend.',2),
        player('Belly','Hocks, paws and abdomen','Follow the underside through complete compression, flight, landing and recovery.',3.4))
    content+=section('rig','Inside the Blender rig','Half speed, one image per authored frame, no environment or UE correction. The first pair compares the earlier bend with the new deeper pickup. These are different actions on the same skin.',
        player('RigReach','Original reach','Milestone 1 action on the preserved rig. Watch the outline of the knee.',1.3,loop=True),
        player('RigScoop','Deep pickup','Milestone 3. Check the bend under the tunic at frame 19.',1.2,loop=True),
        player('RigBite','Hand to mouth','Clothing, wrist and elbow through flexion. The serving appears in the game only.',1.15,loop=True),
        player('RigSpring','Escape bound','Side view without vegetation. Check the flank above the hock and the extension of both paws.',.9,loop=True))
    with open(root/'Evidence'/'Motion-coverage.csv',encoding='utf-8-sig') as f:matrix=table(list(csv.reader(f)))
    page=(here/'Review.html').read_text(encoding='utf-8-sig').replace('@@clips@@',content).replace('@@perf@@',measurements()).replace('@@matrix@@',matrix)
    refs=set(re.findall(r'(?:href|src|poster)="([^"]+)"',page))
    for url in refs:
        if url.startswith('#'):assert f'id="{url[1:]}"' in page
        else:assert Path(url).is_file() and Path(url).stat().st_size,url
    assert len(clips)==len(set(clips))
    Path('Motion.html').write_text(page,encoding='utf-8')
    print(len(clips),'players',len(refs),'references',flush=True)
    if '--decode' in sys.argv:
        for path in sorted(refs):
            if path.endswith('.mp4'):
                sp.run(['ffmpeg','-v','error','-xerror','-i',path,'-f','null','-'],check=True)
                print('Decoded',path,flush=True)

if __name__=='__main__':build()
