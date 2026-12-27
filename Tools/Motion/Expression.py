"""Assemble the M3.1 offline review after recording the paired studies."""
from pathlib import Path
import os, shutil, subprocess as sp
from Preview import encode, info, lake

# Keep complete takes. A comparison uses matching frames with no interpolation.
chapters=[
    ('17','Two offers   /   agreement   /   refusal   /   disbelief   /   concern', True),
    ('2','Feeling and emphasis',False),
    ('11','Listening and taking turns',True),
    ('FieldRun','The opening meeting',False),
    ('6','Gathering and carrying',True),
    ('18','Pickup   /   construction   /   interruption',True),
    ('7','Tool contact and release',False),
    ('8','Changing tasks',False),
    ('Camp','A builder leaves the post for water',True),
    ('10','An encounter interrupts the day',False),
    ('9','Pause   /   step   /   speed   /   overview',False)]
out=Path(__file__).with_suffix('.html')
os.chdir(lake)
total=0
files=[]
cue=[]
for i,(key,title,pair) in enumerate(chapters):
    name=f'Expression-{i:02}'
    before,after='Before'+key,'After'+key
    frames=info(before)
    assert info(after)==frames
    for source in (before,after):
        sp.run(['ffmpeg','-v','error','-xerror','-i',source+'.mp4','-f','null','-'],check=True)
    label='Generated camp' if key in ['FieldRun','Camp','10','9'] else 'Controlled study'
    cue.append(f'{total//1800:02}:{total//30%60:02}  {label}   {title}')
    def text(line,y,x='42',size=28):
        return f"drawtext=fontfile='C\\:/Windows/Fonts/segoeui.ttf':fontcolor=0xffe6bc:fontsize={size}:text='{line}':x={x}:y={y}"
    inputs=['-i',after+'.mp4']
    if pair:
        inputs=['-i',before+'.mp4']+inputs
        view='[0:v][1:v]hstack,scale=1920:540,pad=1920:1080:0:270:0x101d1b,'
        view+=text('BEFORE    /    M3.2',202)+','+text('AFTER    /    M3.1',202,'1002')+','
        view+=text(label+'     /     '+title,860,'42',36)
    else:
        view='scale=1920:1080,drawbox=x=0:y=1000:w=iw:h=80:color=0x101d1b@0.9:t=fill,'
        view+=text('M3.1     /     '+label+'     /     '+title,1020)
    encode(name,inputs+['-filter_complex',view])
    assert info(name)==frames
    total+=frames
    files.append("file '"+name+".mp4'")
Path('Expression-list.txt').write_text('\n'.join(files))
Path('Expression-chapters.txt').write_text('\n'.join(cue))
sp.run(['ffmpeg','-loglevel','error','-y','-f','concat','-safe','0','-i','Expression-list.txt',
        '-c','copy','-movflags','+faststart','Genisis-M31.mp4'],check=True)
assert info('Genisis-M31')==total and 120*30<=total<=180*30
shutil.copyfile(out,'Expression.html')
print(total,'frames',total/30,'seconds')
