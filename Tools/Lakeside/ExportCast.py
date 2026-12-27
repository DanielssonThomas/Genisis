"""FBX diagnostic export from saved Blender scenes, with the original export settings.
Never save the open scene. Only a temporary Unreal project consumes these files.
"""
from pathlib import Path
import bpy,sys
family,dest=sys.argv[sys.argv.index('--')+1:]
root=Path(__file__).resolve().parents[2]/'Art'/'Lakeside'
assert bpy.app.version[:2]>=(5,3)

def export(name,*items,animated=False):
    bpy.ops.object.select_all(action='DESELECT')
    for obj in items: obj.select_set(True)
    bpy.context.view_layer.objects.active=items[0]
    bpy.ops.export_scene.fbx(filepath=str(Path(dest)/(name+'.fbx')),use_selection=True,
        add_leaf_bones=False,use_armature_deform_only=True,apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',colors_type='SRGB',
        bake_anim=animated,bake_anim_simplify_factor=0,bake_anim_use_all_actions=False,
        bake_anim_use_nla_strips=False,path_mode='STRIP')

for name in {'pilot':['Gauge','Mara'],'people':['Mara','Finn','Linn','Birch','MaraWinter','FinnWinter'],'hare':['Hare']}[family]:
    bpy.ops.wm.open_mainfile(filepath=str(root/(name+'.blend')),load_ui=False)
    assert bpy.data.version[:2]>=(5,3)
    if name=='Gauge':
        export(name,bpy.data.objects[name])
        continue
    rig=bpy.data.objects['Armature']
    rig.animation_data.action=None
    for bone in rig.pose.bones: bone.matrix_basis.identity()
    bpy.context.view_layer.update()
    for mesh in bpy.context.scene.objects:
        if mesh.type=='MESH': export(mesh.name,rig,mesh)
    if name in ('Mara','Hare'):
        for clip in bpy.data.actions:
            rig.animation_data.action=clip
            rig.animation_data.action_slot=clip.slots[0]
            bpy.context.scene.frame_end=int(clip.frame_range[1])
            bpy.context.scene.frame_set(1)
            export(clip.name,rig,animated=True)
