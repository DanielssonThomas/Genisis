"""Blender 5.3.1 acceptance for the new, independently editable room kit."""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Matrix
from mathutils.bvhtree import BVHTree


root = Path(__file__).resolve().parents[2]
source = root / 'Art/Architecture/Rooms.blend'
assert source.is_file(), 'Missing spacious room kit'
bpy.ops.wm.open_mainfile(filepath=str(source))
scene = bpy.context.scene
assert abs(scene.unit_settings.scale_length-.01) < .000001


def floor_at(tree, x, y, expected):
    point = tree.ray_cast((x, y, 100), (0, 0, -1))[0]
    assert point and expected-2 <= point.z <= expected+.001, (x, y, expected, point)


def check(name, d, w):
    obj = scene.objects[name]
    assert obj.matrix_world == Matrix.Identity(4)
    mesh = obj.data
    assert mesh.uv_layers['Surface'] and mesh.color_attributes['Paint']
    points = [v.co for v in mesh.vertices]
    assert points and all(math.isfinite(x) for p in points for x in p)
    assert max(abs(p.y) for p in points) <= w+50, name
    assert max(p.x for p in points) <= d+50, name
    if name.endswith(('Boards', 'Sill', 'Piles')):
        tree = BVHTree.FromPolygons(points, [f.vertices[:] for f in mesh.polygons])
        if name.endswith('Boards'):
            assert abs(max(p.z for p in points)-26) < .001
            for x in range(-d+1, d, 4):
                for y in range(-w+1, w, 4):
                    floor_at(tree, x, y, 26)
            for x in range(-d-144, -d, 2):
                for y in range(-59, 60, 2):
                    floor_at(tree, x, y, 26)
        else:
            count, height = (4, 72) if name.endswith('Piles') else (1, 26)
            for j in range(count):
                for y in (-59, 0, 59):
                    floor_at(tree, -d-158-26*j, y, height*(count-j)/(count+1))
            assert max(p.z for p in points) <= height
        assert min(p.x for p in points) >= -d-249
        assert all(abs(p.y) <= 64 for p in points if p.x < -d-50)
    else:
        assert min(p.x for p in points) >= -d-50
    if name.endswith(('Survey', 'Bed')):
        return
    if name.endswith('BraceCut'):
        assert abs(max(p.z for p in points)-123) < .001
    # Conservative per-polygon bounds catch even a rail crossing the opening
    # with both its ends outside. Check full-height closed and revealed kits.
    deck = 72 if name.endswith('Piles') else 26
    for face in mesh.polygons:
        x, y, z = zip(*(points[i] for i in face.vertices))
        if max(z) <= deck+.001 or min(z) >= deck+210 or min(x) >= d:
            continue
        assert max(x) <= -d or min(y) >= w or max(y) <= -w, (name, face.index, 'room')
        assert min(x) >= -d or min(y) >= 60 or max(y) <= -60, (name, face.index, 'door')


for prefix, depth, width in [('Room', 150, 200), ('RoomBay', 120, 120)]:
    for part in ('Survey', 'Bed', 'Boards', 'Sill', 'Piles', 'Damage', 'Brace', 'BraceCut'):
        check(prefix+part, depth, width)
    families = ['Lodge', 'Stilt']
    if prefix == 'Room':
        families += ['Croft', 'Bough']
    for family in families:
        for part in ('Frame', 'Wall', 'Roof'):
            check(prefix+family+part, depth, width)
        print(prefix+family, 'clear cm', 2*width, 2*depth, 'door 120x210')
if '--fbx' in sys.argv:
    exports = root / 'Saved/M4/FBX'
    assert {p.stem for p in exports.glob('*.fbx')} == set(scene.objects.keys())
    for original in list(scene.objects):
        before = set(scene.objects)
        bpy.ops.import_scene.fbx(filepath=str(exports / (original.name+'.fbx')), colors_type='SRGB')
        bpy.context.view_layer.update()
        copy, = set(scene.objects)-before
        a, b = original.data, copy.data
        assert copy.matrix_world.translation.length < .001
        assert [p.vertices[:] for p in a.polygons] == [p.vertices[:] for p in b.polygons]
        assert max((v.co-copy.matrix_world @ w.co).length
                   for v, w in zip(a.vertices, b.vertices, strict=True)) < .001
        assert b.uv_layers.active and b.color_attributes.active_color
        bpy.data.objects.remove(copy, do_unlink=True)
    print('Room FBX topology, pivot and vertex positions verified')
print('Room kit verified', len(scene.objects))
