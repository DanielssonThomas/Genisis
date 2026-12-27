"""Open the generated sources with Blender after a full rebuild."""
from pathlib import Path
import bpy

root=Path(__file__).resolve().parents[2]/'Art'/'Lakeside'
for path in sorted(root.glob('*.blend')):
    bpy.ops.wm.open_mainfile(filepath=str(path))
    name=path.stem
    version=bpy.data.version
    assert version[:2]==bpy.app.version[:2] and version[:2]>=(5,3),(name,version)
    meshes=[ob for ob in bpy.context.scene.objects if ob.type=='MESH']
    assert meshes and all(m.data.color_attributes.get('Paint') and m.data.uv_layers.get('Surface') for m in meshes)
    if name=='Woodland':
        assert len(meshes)==16
    elif name!='Gauge':
        rig=bpy.data.objects['Armature']
        assert len(rig.data.bones)==(12 if name=='Hare' else 17)
        expected={'Listen','Crouch','Bound'} if name=='Hare' else {'Walk','Reach','Answer','Hesitate','Indicate','Idle'}
        assert expected==set(bpy.data.actions.keys()),name
        for action in bpy.data.actions:
            rig.animation_data.action=action
            assert rig.animation_data.action_slot and action.frame_range[1]>1
            if action.name=='Hesitate':
                bpy.context.scene.frame_set(62)
                assert rig.pose.bones['HandR'].head.z>95
        for m in meshes:
            if name!='Hare':
                keys=m.data.shape_keys.key_blocks
                expected={'Basis','Build','Shoulders','Torso','Bearing'}
                if not m.name.endswith('Cord'):
                    expected.update({'Face','Cut','CurlL','CurlR','Blink','Glance'})
                assert set(keys.keys())==expected,(name,keys.keys())
                assert all(k.value==0 for k in keys if k.name!='Basis')
            assert m.parent==rig and len(m.modifiers)==1 and m.modifiers[0].object==rig
    print('REOPEN',name,version,len(meshes),'meshes',len(bpy.data.actions),'actions')

