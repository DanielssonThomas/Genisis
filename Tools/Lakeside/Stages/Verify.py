"""Reopen the fitted scenes and compare them with the protected Mara sources."""
from pathlib import Path
import sys
import bpy
import numpy as np
from mathutils.bvhtree import BVHTree

root = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import Deformation
import Inspect

cast = root / 'Art/Lakeside'
assert bpy.app.version == (5, 3, 1)


def inspect(path):
    record = Inspect.scene(path, True)
    # Inspect also fingerprints keys, sampled matrices, colour and UV layers.
    for key in list(record):
        if key.endswith('/geometry'):
            del record[key]
        elif key.startswith(path.stem + '/') or key.startswith(path.stem + 'Cord/'):
            record[key.replace('Late', '')] = record.pop(key)
    rig = bpy.data.objects['Armature']
    assert len(rig.data.bones) == 17
    bones = [(b.name, b.parent and b.parent.name, tuple(map(tuple, b.matrix_local))) for b in rig.data.bones]
    clips = {a.name: tuple(a.frame_range) for a in bpy.data.actions}
    meshes = {}
    for obj in bpy.context.scene.objects:
        if obj.type != 'MESH':
            continue
        assert obj.find_armature() == rig
        weights = []
        for v in obj.data.vertices:
            assert abs(sum(g.weight for g in v.groups) - 1) < .0001
            weights.append(tuple((obj.vertex_groups[g.group].name, g.weight) for g in v.groups))
        meshes[obj.name] = (weights, [tuple(v.co) for v in obj.data.vertices])
    return (bones, record), clips, meshes


def motion(name):
    """Check all authored frames of these shared clips against Mara's fitted front."""
    mesh = bpy.data.objects[name]
    cord = bpy.data.objects[name + 'Cord']
    rig = mesh.parent
    rest = Deformation.xyz(mesh.data)
    edges = np.empty(len(mesh.data.edges) * 2, np.int32)
    mesh.data.edges.foreach_get('vertices', edges)
    shells = Deformation.components(mesh.data, edges.reshape(-1, 2), rest)
    coat, = [(ids, faces) for ids, faces, points in shells
             if points[:, 2].min() < 70 and points[:, 2].max() > 126]
    arms = [(ids, faces) for ids, faces, points in shells
            if points[:, 2].min() < 55 and points[:, 2].max() > 110]
    assert len(arms) == 2
    # Exclude original shoulder/sleeve joins. Limit to the altered front garment.
    ids, faces = coat
    panel = [face for face in faces if any(rest[ids[j], 0] > 0 and
             55 < rest[ids[j], 2] < 99 for j in face)]
    assert panel
    with bpy.data.libraries.load(str(root / 'Art/Motion/Generated/Mara.blend')) as (_, dst):
        dst.actions = ['Pace', 'Burden']
    frames = 0
    for clip in ('Idle', 'Walk', 'Pace', 'Burden', 'Reach'):
        action = bpy.data.actions[clip]
        rig.animation_data.action = action
        rig.animation_data.action_slot = action.slots[0]
        for frame in range(1, int(action.frame_range[1]) + 1):
            bpy.context.scene.frame_set(frame)
            graph = bpy.context.evaluated_depsgraph_get()
            points = Deformation.xyz(mesh.evaluated_get(graph).data)
            pendant = Deformation.xyz(cord.evaluated_get(graph).data)
            assert np.isfinite(points).all() and np.isfinite(pendant).all()
            assert all(abs(b.matrix.determinant()-1) < .001 for b in rig.pose.bones)
            fabric = BVHTree.FromPolygons(points[ids].tolist(), panel)
            for vertices, polygons in arms:
                arm = BVHTree.FromPolygons(points[vertices].tolist(), polygons)
                assert not fabric.overlap(arm), (name, clip, frame)
            frames += 1
    print('Stage sampled', name, frames, 'frames')


for name in ('Mara', 'MaraWinter'):
    bones, clips, original = inspect(cast / (name + '.blend'))
    fitted = name + 'Late'
    path = cast / 'Stages' / (fitted + '.blend')
    assert path.is_file(), f'Missing clothed pilot {path}'
    rig, actions, variant = inspect(path)
    assert (bones, clips) == (rig, actions)
    assert set(variant) == {fitted, fitted + 'Cord'}
    for suffix in ('', 'Cord'):
        before, points = original[name + suffix]
        after, changed = variant[fitted + suffix]
        assert before == after
        if suffix:
            assert min(x for x, y, z in changed if z < 108 and abs(y) < 3) > 25
        else:
            assert max(x for x, y, z in changed if 75 < z < 92 and abs(y) < 4) > 30
            for old, new in zip(points, changed):
                if old[2] > 125 or old[2] < 55:
                    assert old == new
    print('Stage fit verified', fitted)
    motion(fitted)
