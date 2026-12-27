"""Build one species, or export the hand-edited scene without regenerating it."""
import bpy, sys, importlib, json
from pathlib import Path
from mathutils import Vector
from math import sin, cos, radians

root=Path(__file__).resolve().parents[2]
src=root/'Art'/'Wildlife'
out=root/'Saved'/'Wildlife'
out.mkdir(parents=True,exist_ok=True)
sys.path[:0]=[str(src),str(src.parent/'Lakeside')]
sys.dont_write_bytecode=True
from anatomy import skeleton, coat

args=sys.argv[sys.argv.index('--')+1:]
name=args[0]
spec=importlib.import_module(name.lower())
path=src/(name+'.blend')
if 'edit' not in args:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.render.fps=30
    rig=skeleton(spec)
    model=coat(spec).finish(name+'Coat',rig)
    rig.show_in_front=True
    rig.data.display_type='STICK'
    for title,prefix in [('Movement',('Foot','Shin','Thigh')),('Expression',('Head','Ear','Tail','Neck')),('Body',('Root','Spine','Pelvis','Chest'))]:
        group=rig.data.collections.new(title)
        for bone in rig.data.bones:
            if bone.name.startswith(prefix): group.assign(bone)
    if 'block' not in args:
        from movement import author
        author(spec,rig)
        bpy.context.preferences.filepaths.save_version=0
        bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)

def preview():
    scene=bpy.context.scene
    scene.render.engine='BLENDER_WORKBENCH'
    scene.render.resolution_x=560
    scene.render.resolution_y=480
    scene.render.resolution_percentage=100
    scene.render.film_transparent=True
    scene.view_settings.view_transform='Standard'
    shade=scene.display.shading
    shade.light='STUDIO'
    shade.color_type='VERTEX'
    shade.show_specular_highlight=False
    shade.show_cavity=True
    shade.cavity_type='WORLD'
    cam=bpy.data.cameras.new('Orthographic')
    cam.type='ORTHO'
    cam.ortho_scale={'Bear':232,'Boar':171,'Deer':211}[name]
    scene.camera=obj=bpy.data.objects.new('Review',cam)
    scene.collection.objects.link(obj)
    centre=Vector((12,0,{'Bear':61,'Boar':44,'Deer':78}[name]))
    for i,(angle,elevation) in enumerate([(0,.06),(90,.06),(180,.06),(47,.49)]):
        ray=Vector((cos(radians(angle)),sin(radians(angle)),elevation))
        obj.location=centre+ray*400
        obj.rotation_euler=(-ray).to_track_quat('-Z','Y').to_euler()
        scene.render.filepath=str(out/(name+str(i)+'.png'))
        bpy.ops.render.render(write_still=True)

if 'block' in args:
    preview()
else:
    bpy.ops.wm.open_mainfile(filepath=str(path))
    scene=bpy.context.scene
    rig=bpy.data.objects['Armature']
    model=bpy.data.objects[name+'Coat']
    def export(label,animated):
        bpy.ops.object.select_all(action='DESELECT')
        rig.select_set(True)
        model.select_set(not animated)
        bpy.context.view_layer.objects.active=rig
        bpy.ops.export_scene.fbx(filepath=str(out/(label+'.fbx')),use_selection=True,
            add_leaf_bones=False,use_armature_deform_only=True,apply_scale_options='FBX_SCALE_UNITS',
            axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',colors_type='SRGB',
            bake_anim=animated,bake_anim_simplify_factor=0,bake_anim_use_all_actions=False,
            bake_anim_use_nla_strips=False,path_mode='STRIP')
    rig.animation_data.action=None
    for b in rig.pose.bones: b.matrix_basis.identity()
    scene.frame_set(1)
    export(name,False)
    manifest={}
    for action in bpy.data.actions:
        rig.animation_data.action=action
        scene.frame_end=int(action.frame_range.y)
        scene.frame_set(1)
        export(name+action.name,True)
        manifest[name+action.name]=scene.frame_end-1
    (out/(name+'.json')).write_text(json.dumps(manifest))
    print('EXPORTED',name,len(model.data.vertices),len(manifest))
