"""Use the Lakeside FBX preset for the pilot or growth variants. Retain the shared clips."""
from pathlib import Path
import bpy
import sys

cast = Path(__file__).resolve().parents[3] / 'Art/Lakeside/Stages'
dest = Path(sys.argv[sys.argv.index('--') + 1])
assert bpy.app.version == (5, 3, 1)
growth = 'growth' in sys.argv
names = ('MaraLate', 'MaraWinterLate')
if growth:
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from Grow import sources
    names = [name + 'Growth' for name in sources]
for name in names:
    bpy.ops.wm.open_mainfile(filepath=str(cast / (name + '.blend')), load_ui=False)
    rig = bpy.data.objects['Armature']
    if name == 'MaraGrowth':
        from Performance import clips
        import json
        (dest / 'actions.json').write_text(json.dumps({label: count for label, count, _ in clips}))
        bpy.ops.object.select_all(action='DESELECT')
        rig.select_set(True)
        bpy.context.view_layer.objects.active = rig
        for label, count, _ in clips:
            action = bpy.data.actions[label]
            rig.animation_data.action = action
            rig.animation_data.action_slot = action.slots[0]
            bpy.context.scene.frame_start = 1
            bpy.context.scene.frame_end = count + 1
            bpy.context.scene.frame_set(1)
            bpy.ops.export_scene.fbx(filepath=str(dest / (label + '.fbx')), use_selection=True,
                add_leaf_bones=False, use_armature_deform_only=True, apply_scale_options='FBX_SCALE_UNITS',
                axis_forward='-Y', axis_up='Z', bake_anim=True, bake_anim_simplify_factor=0,
                bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False, path_mode='STRIP')
    rig.animation_data.action = None
    for bone in rig.pose.bones:
        bone.matrix_basis.identity()
    bpy.context.view_layer.update()
    for item in (name, name + 'Cord') if name + 'Cord' in bpy.data.objects else (name,):
        bpy.ops.object.select_all(action='DESELECT')
        rig.select_set(True)
        bpy.data.objects[item].select_set(True)
        bpy.context.view_layer.objects.active = rig
        bpy.ops.export_scene.fbx(filepath=str(dest / (item + '.fbx')), use_selection=True,
            add_leaf_bones=False, use_armature_deform_only=True, apply_scale_options='FBX_SCALE_UNITS',
            axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', colors_type='SRGB',
            use_mesh_modifiers=not growth, bake_anim=False, path_mode='STRIP')
