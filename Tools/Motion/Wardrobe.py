"""Exercise the same actions on alternate M1 skins without saving them."""
import bpy,sys
from pathlib import Path
root=Path(__file__).resolve().parents[2]
art=root/'Art'
sys.path[:0]=[str(art/'Lakeside'),str(art/'Motion')]
import hands,strides,clearance
keys=[k for k,_,_ in hands.library+strides.people]
batch='Generated'
if '--batch' in sys.argv:
    import dialogue,handling
    batch=sys.argv[-1]
    keys=[key for key,_,_ in {'Dialogue':dialogue.library,'Handling':handling.library}[batch]]
failed=[]
for name in ['Finn','Birch','Linn','MaraWinter','FinnWinter']:
    bpy.ops.wm.open_mainfile(filepath=str(art/'Lakeside'/(name+'.blend')))
    with bpy.data.libraries.load(str(art/'Motion'/batch/'Mara.blend')) as (_,dst):
        dst.actions=keys.copy()
    for key in keys:
        if not clearance.test(name,key,loaded=True):failed.append((name,key))
assert not failed,failed
print('WARDROBE PASS')
