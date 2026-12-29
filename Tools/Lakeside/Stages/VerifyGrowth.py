"""Audit only the new editable growth copies. Leave the protected pilot checks intact."""
from pathlib import Path
import sys
import bpy
import numpy as np

here = Path(__file__).resolve().parent
sys.path[:0] = [str(here), str(here.parent)]
from Grow import cast, dest, sources
from Inspect import scene, array, digest, matrix
from Deformation import xyz
from Performance import clips
import clearance


def record(obj):
    m = obj.data
    return (matrix(obj.matrix_local), matrix(obj.matrix_parent_inverse),
            array(m.vertices, 'co', 3), array(m.edges, 'vertices', 2, np.int32),
            array(m.loops, 'vertex_index', 1, np.int32),
            array(m.color_attributes['Paint'].data, 'color', 4),
            array(m.uv_layers['Surface'].data, 'uv', 2),
            digest([[g.name for g in obj.vertex_groups],
                    [[(g.group, g.weight) for g in v.groups] for v in m.vertices]]))


def sample(body, rig):
    # The approved head contains disconnected details. Check the full rigid
    # patch against the animated bone, including the reduced facial hair.
    ids = [v.index for v in body.data.vertices if any(
        body.vertex_groups[g.group].name == 'Head' and g.weight > .999 for g in v.groups)]
    assert len(ids) > 1000
    shapes = body.data.shape_keys.key_blocks
    shapes['Youth'].value = 1
    rest = np.empty_like(xyz(body.data))
    shapes['Youth'].data.foreach_get('co', rest.ravel())
    rest = np.column_stack((rest[ids], np.ones(len(ids))))
    head = rig.pose.bones['Head']
    inverse = head.bone.matrix_local.inverted()
    with bpy.data.libraries.load(str(cast.parent / 'Motion/Generated/Mara.blend')) as (_, dst):
        dst.actions = ['Pace']
    count = 0
    for clip in ('Idle', 'Pace', 'Reach'):
        action = bpy.data.actions[clip]
        rig.animation_data.action = action
        rig.animation_data.action_slot = action.slots[0]
        for frame in range(1, int(action.frame_range[1]) + 1):
            bpy.context.scene.frame_set(frame)
            points = xyz(body.evaluated_get(bpy.context.evaluated_depsgraph_get()).data)
            assert np.isfinite(points).all()
            target = rest @ np.array(head.matrix @ inverse).T
            assert np.max(np.abs(points[ids] - target[:, :3])) < .001, (body.name, clip, frame)
            count += 1
    limp = bpy.data.actions['Limp']
    rig.animation_data.action = limp
    rig.animation_data.action_slot = limp.slots[0]
    end = int(limp.frame_range[1])
    for frame in range(1, end + 1):
        bpy.context.scene.frame_set(frame)
        t = (frame - 1) / (end - 1)
        for side, start, stance in (('L', 0., .58), ('R', .58, .42)):
            phase = (t - start) % 1
            if phase <= stance:
                ankle = rig.pose.bones['Boot' + side].matrix.translation
                assert abs(ankle.x - 84 * (stance * .5 - phase)) < .8 and abs(ankle.z - 12) < .02
    return count


for name in sources:
    native = scene(cast / (name + '.blend'), True)
    originals = {obj.name: record(obj) for obj in bpy.context.scene.objects if obj.type == 'MESH'}
    bpy.ops.wm.open_mainfile(filepath=str(dest / (name + 'Growth.blend')), load_ui=False)
    rig = bpy.data.objects['Armature']
    bones = rig.data.bones
    assert len(bones) == 17
    assert native['rest'] == digest([(b.name, b.parent.name if b.parent else '', b.use_deform, b.use_connect,
          tuple(b.head_local), tuple(b.tail_local), matrix(b.matrix_local)) for b in bones])
    for key, original in originals.items():
        obj = bpy.data.objects[key.replace(name, name + 'Growth')]
        assert obj.find_armature() == rig and record(obj) == original
        shapes = obj.data.shape_keys.key_blocks
        wanted = {'Basis'}
        if key == name:
            wanted.add('Youth')
        if len(originals) == 2:
            wanted.add('Panel')
        assert set(shapes.keys()) == wanted
        rest = xyz(obj.data)
        for block in shapes:
            assert block.value == 0
            points = np.empty_like(rest)
            block.data.foreach_get('co', points.ravel())
            assert np.isfinite(points).all()
            if block.name == 'Basis':
                assert np.array_equal(points, rest)
            if block.name == 'Panel':
                assert (points[:, 0] - rest[:, 0]).max() > (4 if key != name else 16)
                assert np.array_equal(points[rest[:, 2] > 123], rest[rest[:, 2] > 123])
            if block.name == 'Youth':
                assert points[:, 2].max() > rest[:, 2].max() + 8
                assert np.array_equal(points[rest[:, 2] < 125], rest[rest[:, 2] < 125])
    if name != 'Mara':
        with bpy.data.libraries.load(str(dest / 'MaraGrowth.blend')) as (_, dst):
            dst.actions = [label for label, _, _ in clips]
    body = bpy.data.objects[name + 'Growth']
    for label, frames, _ in clips:
        assert tuple(bpy.data.actions[label].frame_range) == (1, frames + 1)
        assert clearance.test(body.name, label, loaded=True)
        if 'Panel' in body.data.shape_keys.key_blocks:
            assert clearance.test(body.name, label, shape='Panel', loaded=True)
            body.data.shape_keys.key_blocks['Panel'].value = 0
    count = sample(body, rig)
    print('Growth verified', name, len(originals), 'skins', count, 'youth frames')
