"""Turn the review camera's actual gameplay frames into one silent reel."""
from pathlib import Path
import subprocess as sp
root=Path(__file__).resolve().parents[2]/'Saved/M4'
natural=[
    (0,'Campfire decisions','Eight settlers in the woods  /  seed 473'),
    (54,'Oscar marks a croft','Firm ground and a clear approach'),
    (96,'The first timber run','The pile sits beside the entrance'),
    (183,'Footings','A single delivery is enough to start'),
    (306,'Floorboards','The second load goes into the floor'),
    (370,'The neighbourhood','Different lots for different needs'),
    (510,'Raising the frame','Joint fitting rewards dexterity and experience'),
    (680,'Returning with timber','The roof can wait while other needs take priority'),
    (790,'Enclosure','The frame now carries timber walls'),
    (824,'Dina’s bough shelter','A lighter design near Ian'),
    (1040,'Binding the roof','The fifth timber unit supports the covering'),
    (1140,'Check the joints','One last delivery before occupation'),
    (1256,'Oscar’s first home','A timber croft with two places under cover')]
study=[
    (0,'Site reservation','Cord, clear access and room to stack timber'),
    (100,'The delivery ledger','Timber stays visible until a phase uses it'),
    (200,'Floor and supports','Each visible layer depends on earlier work'),
    (300,'Enclosure to inspection','Wall boards support the final silhouette'),
    (400,'Bough shelter','A quick cover with an open front'),
    (450,'Timber croft','A deeper frame and two roof slopes'),
    (500,'Gabled lodge','Joinery and cordage close the walls'),
    (550,'Raised lodge','Stone and piles lift the timber floor'),
    (600,'Untreated wet ground','Settlement and cracks reduce protection'),
    (650,'Successful repair','The owner reinforces the footing and patches the wall'),
    (700,'Unresolved settlement','A second stress case without repair'),
    (750,'Collapse and salvage','The claim is released and recoverable stock remains')]
def encode(folder,total,fps,captions,tag):
    for i in range(total):
        assert (root/folder/f'Frame{i:04}.png').stat().st_size>10000,i
    filters=['pad=1280:832:0:0:color=0x142824',
             'drawbox=x=28:y=741:w=4:h=67:color=0xefbc73:t=fill']
    if folder=='tour':
        filters.insert(0,'eq=gamma=1.38:gamma_weight=0.85')
    def caption(text,x,y,size,color,enable):
        filters.append(f"drawtext=fontfile='C\\:/Windows/Fonts/segoeui.ttf':text='{text}':x={x}:y={y}:fontsize={size}:fontcolor={color}:enable='{enable}'")
    caption(tag,1004,762,18,'0xade1cd','1')
    for j,(start,title,line) in enumerate(captions):
        stop=captions[j+1][0] if j+1<len(captions) else total
        test=f'between(n,{start},{stop-1})'
        caption(title,52,735,31,'0xfff0cf',test)
        caption(line,53,781,21,'white',test)
    sp.run(['ffmpeg','-loglevel','error','-y','-framerate',str(fps),'-i',folder+'/Frame%04d.png',
            '-frames:v',str(total*24//fps),'-vf',','.join(filters)+',fps=24',
            '-c:v','libx264','-preset','veryfast','-crf','17','-pix_fmt','yuv420p',folder+'.mp4'],check=True,cwd=root)
encode('tour',1440,12,natural,'OFFLINE   /   GAMEPLAY')
encode('gallery',800,16,study,'CONTROLLED   /   STUDY')
(root/'cuts.txt').write_text("file 'tour.mp4'\nfile 'gallery.mp4'\n")
sp.run(['ffmpeg','-v','error','-y','-f','concat','-safe','0','-i','cuts.txt','-c','copy',
        '-movflags','+faststart','UnderCover.mp4'],cwd=root,check=True)
