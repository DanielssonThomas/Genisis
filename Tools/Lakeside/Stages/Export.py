"""Only the four new skins use the Lakeside FBX preset. Retain the shared clips."""
from pathlib import Path
import bpy
import sys

cast = Path(__file__).resolve().parents[3] / 'Art/Lakeside/Stages'
dest = Path(sys.argv[sys.argv.index('--') + 1])
assert bpy.app.version == (5, 3, 1)
for name in ('MaraLate', 'MaraWinterLate'):
    bpy.ops.wm.open_mainfile(filepath=str(cast / (name + '.blend')), load_ui=False)
    rig = bpy.data.objects['Armature']
    rig.animation_data.action = None
    for bone in rig.pose.bones:
        bone.matrix_basis.identity()
    bpy.context.view_layer.update()
    for item in (name, name + 'Cord'):
        bpy.ops.object.select_all(action='DESELECT')
        rig.select_set(True)
        bpy.data.objects[item].select_set(True)
        bpy.context.view_layer.objects.active = rig
        bpy.ops.export_scene.fbx(filepath=str(dest / (item + '.fbx')), use_selection=True,
            add_leaf_bones=False, use_armature_deform_only=True, apply_scale_options='FBX_SCALE_UNITS',
            axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', colors_type='SRGB',
            bake_anim=False, path_mode='STRIP')
