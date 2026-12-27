"""Build editable action scenes and animation-only FBX. No skin or bind pose is exported."""
from pathlib import Path
import bpy,sys,json
root=Path(__file__).resolve().parents[2]
art=root/'Art'
sys.path[:0]=[str(art/'Motion'),str(art/'Lakeside'),str(root/'Tools'/'Lakeside')]
from forms import clip
import strides,hands,Inspect,Deformation,clearance
batch=sys.argv[-1] if '--' in sys.argv else 'Generated'
libraries=[('Mara',strides.people+hands.library),('Hare',strides.hares)]
if batch in ('Dialogue','Handling'):
    import dialogue,handling
    libraries=[('Mara',{'Dialogue':dialogue.library,'Handling':handling.library}[batch])]
else:
    assert batch=='Generated'
assert bpy.app.version[:3]==(5,3,1)
out=root/'Saved'/'Motion'
out.mkdir(parents=True,exist_ok=True)
generated=Deformation.art=art/'Motion'/batch
generated.mkdir(exist_ok=True)
bpy.context.preferences.filepaths.save_version=0
manifest={}
for name,library in libraries:
    original=art/'Lakeside'/(name+'.blend')
    overrides=art/'Motion'/'Overrides'
    edited=(overrides if batch=='Generated' else overrides/batch)/original.name
    dest=generated/original.name
    before=Inspect.scene(original,True)
    rig=bpy.data.objects['Armature']
    for label,count,pose in library:
        assert label not in manifest
        action=clip(rig,label,count,pose)
        if name=='Hare':
            # Long toes rotate below the plane well before peak extension.
            # Raise the spine, never stretch individual bones or move Root.
            from mathutils import Vector
            spine=rig.pose.bones['Spine']
            up=spine.bone.matrix_local.to_quaternion().inverted() @ Vector((0,0,1))
            for frame in range(1,count+2):
                bpy.context.scene.frame_set(frame)
                obj=bpy.data.objects[name].evaluated_get(bpy.context.evaluated_depsgraph_get())
                correction=max(0,-min(v.co.z for v in obj.data.vertices))
                spine.location+=up*correction
                spine.keyframe_insert('location',frame=frame)
        if edited.exists():
            with bpy.data.libraries.load(str(edited)) as (src,imports):
                imports.actions=[label] if label in src.actions else []
            if imports.actions:
                bpy.data.actions.remove(action)
                action=imports.actions[0]
                action.name=label
                rig.animation_data.action=action
                rig.animation_data.action_slot=action.slots[0]
        assert tuple(action.frame_range)==(1,count+1)
        bpy.context.scene.frame_set(1)
        bpy.ops.object.select_all(action='DESELECT')
        rig.select_set(True)
        bpy.context.view_layer.objects.active=rig
        bpy.ops.export_scene.fbx(filepath=str(out/(label+'.fbx')),use_selection=True,
            add_leaf_bones=False,use_armature_deform_only=True,apply_scale_options='FBX_SCALE_UNITS',
            axis_forward='-Y',axis_up='Z',bake_anim=True,bake_anim_simplify_factor=0,
            bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,path_mode='STRIP')
        manifest[label]=[name,count]
    bpy.ops.wm.save_as_mainfile(filepath=str(dest),compress=True)
    after=Inspect.scene(dest,True,extra={x[0] for x in library})
    assert all(after[k]==v for k,v in before.items()),[k for k in before if before[k]!=after[k]]
    Deformation.measure(name,{x[0] for x in library})
    if name=='Mara':
        assert all([clearance.test(name,key,loaded=True) for key,_,_ in library])
    print('IDENTICAL',name,'rest, weights, topology, paint, UV, rig, original actions')
(out/'manifest.json').write_text(json.dumps(dict(batch=batch,actions=manifest)))
