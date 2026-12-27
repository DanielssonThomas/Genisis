"""Run in Blender background with -- pilot, people, hare or woodland."""
from pathlib import Path
import sys
import bpy
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
sys.dont_write_bytecode=True
from forms import Mesh,clip
import settlers,gestures
from bind import skin_export
out=here.parents[1]/'Saved'/'Lake'/'FBX'
out.mkdir(parents=True,exist_ok=True)
bpy.context.preferences.filepaths.save_version=0

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    s=bpy.context.scene
    s.unit_settings.system='METRIC'; s.unit_settings.scale_length=.01
    s.render.fps=30

def save(name):
    # A background indexer can hold the destination briefly on Windows.
    import time,tempfile
    with tempfile.TemporaryDirectory(dir=out) as folder:
        source=Path(folder)/(name+'.blend')
        bpy.ops.wm.save_as_mainfile(filepath=str(source),compress=True,copy=True)
        for retry in range(10):
            try:
                source.replace(here/source.name)
                break
            except PermissionError:
                if retry==9: raise
                time.sleep(.25)

def export(name,*items,animated=False):
    bpy.ops.object.select_all(action='DESELECT')
    for obj in items: obj.select_set(True)
    bpy.context.view_layer.objects.active=items[0]
    with skin_export(not animated and items[0].type=='ARMATURE'):
        bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,
        use_mesh_modifiers=False,add_leaf_bones=False,use_armature_deform_only=True,apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',colors_type='SRGB',
        bake_anim=animated,bake_anim_simplify_factor=0,bake_anim_use_all_actions=False,
        bake_anim_use_nla_strips=False,path_mode='STRIP')
    for part in items:
        if part.type=='MESH' and part.data.shape_keys:
            for shape in part.data.shape_keys.key_blocks:
                if shape.name!='Basis': shape.value=0.
    print('FBX',name,[(o.name,len(o.data.vertices)) for o in items if o.type=='MESH'])

def human(name,f,build=0,winter=False):
    reset()
    rig=settlers.skeleton()
    model=settlers.settler(name,f,rig,build,winter)
    export(name,rig,model)
    if f:
        cord=settlers.necklace(name+'Cord',rig,build+int(winter))
        export(name+'Cord',rig,cord)
    for label,frames,fn in [('Walk',30,settlers.walk)]+(gestures.clips if mode=='people' else []):
        clip(rig,label,frames,fn)
        if name=='Mara': export(label,rig,animated=True)
    if name=='Mara':
        rig.animation_data.action=bpy.data.actions['Walk']
        for frame in range(31):
            bpy.context.scene.frame_set(frame+1)
            for k,offset in [('L',0),('R',15)]:
                step=(frame+offset)%30
                if step>15: continue
                foot=rig.pose.bones['Boot'+k].head
                assert abs(foot.z-12)<.02 and abs(foot.x-(25-step*100/30))<.02,(k,frame,foot)
        print('CONTACT PASS 100 cm / 30 frames')
        bpy.context.scene.frame_end=31
        bpy.context.scene.frame_set(1)
    save(name)

mode=sys.argv[-1]
if mode=='pilot':
    reset()
    gauge=Mesh()
    gauge.body([(0,0,0,5,3),(100,0,0,5,3)],'ECB554',8,1)
    gauge.tube([(0,0,95,2),(22,0,95,2)],'AD4530')
    gauge.tube([(0,0,80,2),(0,14,80,2)],'4BA074')
    export('Gauge',gauge.finish('Gauge',flat=True))
    save('Gauge')
    human('Mara',True)
elif mode=='people':
    human('Mara',True)
    human('Finn',False)
    human('Linn',True,2)
    human('Birch',False,-2)
    human('MaraWinter',True,winter=True)
    human('FinnWinter',False,winter=True)
elif mode=='hare':
    import hare
    reset()
    hare.generate(export)
    save('Hare')
elif mode=='woodland':
    import woodland
    reset()
    woodland.generate(export)
    save('Woodland')
else: raise ValueError(mode)
