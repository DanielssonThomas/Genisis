"""Blender 5.3.1. Generate, or export the editable sources with -- edit."""
from pathlib import Path
import math, json, sys, bpy
from mathutils import Vector
root=Path(__file__).resolve().parents[2]
src=root/'Art/Ecology'
out=root/'Saved/Ecology/FBX'
out.mkdir(parents=True,exist_ok=True)
sys.dont_write_bytecode=True
sys.path[:0]=[str(src),str(root/'Art/Wildlife'),str(root/'Art/Lakeside')]
from anatomy import skeleton,coat
import fox,riverbank


def scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.unit_settings.system='METRIC'
    s.unit_settings.scale_length=.01
    s.render.fps=30
    bpy.context.preferences.filepaths.save_version=0
    return s


def preview(name,centre,span):
    s=bpy.context.scene
    s.render.engine='BLENDER_WORKBENCH'
    s.render.resolution_x=720
    s.render.resolution_y=550
    s.render.resolution_percentage=100
    s.view_settings.view_transform='Standard'
    shade=s.display.shading
    shade.light='STUDIO'
    shade.color_type='VERTEX'
    shade.show_specular_highlight=False
    shade.show_cavity=True
    cam=bpy.data.cameras.new('Orthographic')
    cam.type='ORTHO'
    cam.ortho_scale=span
    cam.clip_end=5000
    s.camera=obj=bpy.data.objects.new('Review',cam)
    s.collection.objects.link(obj)
    for i,(angle,elevation) in enumerate([(0,.06),(90,.06),(180,.06),(47,.49)]):
        ray=Vector((math.cos(math.radians(angle)),math.sin(math.radians(angle)),elevation))
        obj.location=Vector(centre)+ray*span*1.5
        obj.rotation_euler=(-ray).to_track_quat('-Z','Y').to_euler()
        s.render.filepath=str(out/(name+str(i)+'.png'))
        bpy.ops.render.render(write_still=True)


def export(label,objects,animated=False):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objects: o.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]
    bpy.ops.export_scene.fbx(filepath=str(out/(label+'.fbx')),use_selection=True,
        add_leaf_bones=False,use_armature_deform_only=True,apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',colors_type='SRGB',
        bake_anim=animated,bake_anim_simplify_factor=0,bake_anim_use_all_actions=False,
        bake_anim_use_nla_strips=False,path_mode='STRIP')


def check_motion(model,rig,s):
    import numpy as np
    # Compare every skinned edge to its own rest length. Exclude sub-mm edges.
    edges=np.array([e.vertices[:] for e in model.data.edges])
    def sample(data):
        pts=np.empty(len(data.vertices)*3,dtype=np.float32)
        data.vertices.foreach_get('co',pts)
        pts=pts.reshape((-1,3))
        assert np.isfinite(pts).all()
        return np.linalg.norm(pts[edges[:,0]]-pts[edges[:,1]],axis=1),pts[:,2].min()
    rest,_=sample(model.data)
    keep=rest>.1
    for act in bpy.data.actions:
        rig.animation_data.action=act
        z=100
        ratio=0
        for frame in range(1,int(act.frame_range.y)+1):
            s.frame_set(frame)
            lengths,low=sample(model.evaluated_get(bpy.context.evaluated_depsgraph_get()).data)
            z=min(z,low)
            ratio=max(ratio,(lengths[keep]/rest[keep]).max())
        print('AUDIT',act.name,round(float(z),2),round(float(ratio),3))


def animal():
    path=src/'Fox.blend'
    if 'edit' not in sys.argv:
        s=scene()
        rig=skeleton(fox)
        coat(fox).finish('FoxCoat',rig)
        rig.show_in_front=True
        rig.data.display_type='STICK'
        fox.animate(rig)
        rig.animation_data.action=bpy.data.actions['Idle']
        s.frame_end=90
        s.frame_set(1)
        bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(path))
    s=bpy.context.scene
    rig=bpy.data.objects['Armature']
    model=bpy.data.objects['FoxCoat']
    preview('Fox',(-12,0,38),170)
    check_motion(model,rig,s)
    rig.animation_data.action=None
    for b in rig.pose.bones: b.matrix_basis.identity()
    s.frame_set(1)
    export('Fox',[rig,model])
    manifest={}
    for action in bpy.data.actions:
        rig.animation_data.action=action
        s.frame_end=int(action.frame_range.y)
        s.frame_set(1)
        export('Fox'+action.name,[rig],True)
        manifest['Fox'+action.name]=s.frame_end-1
    (out/'Fox.json').write_text(json.dumps(manifest))


def plants():
    path=src/'Riverbank.blend'
    names=['SilverBirch','RiverWillow','BirchGrove','WillowGrove','Herbs','Fungi']
    if 'edit' not in sys.argv:
        scene()
        for i,name in enumerate(names):
            m=riverbank.tree(i%2,731+i) if i<4 else riverbank.patch(i==5)
            o=m.finish(name)
            o.location=(i*480,0,0)
        bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(path))
    for name in names:
        o=bpy.data.objects[name]
        for other in bpy.data.objects: other.hide_render=other!=o
        origin=o.location.copy()
        o.location=(0,0,0)
        export(name,[o])
        if name in names[:2]: preview(name,(0,0,245),810)
        o.location=origin


if 'plants' not in sys.argv: animal()
if 'animal' not in sys.argv: plants()
