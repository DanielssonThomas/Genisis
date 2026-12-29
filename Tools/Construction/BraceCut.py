"""Inspect a reopened BraceCut scene and its actual FBX. No writes."""
from collections import Counter
from pathlib import Path
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.kdtree import KDTree

root = Path(__file__).resolve().parents[2]
art = root / 'Art/Architecture'
fbx = root / 'Saved/M4/FBX/BraceCut.fbx'
scene = bpy.context.scene
assert bpy.app.version == (5, 3, 1)
assert Path(bpy.data.filepath).resolve() == art / 'BraceCut.blend'
assert abs(scene.unit_settings.scale_length-.01) < 1e-6
source, = scene.objects
assert source.name == 'BraceCut' and source.matrix_world == Matrix.Identity(4)
with bpy.data.libraries.load(str(art / 'Workshop.blend')) as (_, loaded):
    loaded.objects = ['Brace', 'Boards']
full, boards = loaded.objects
deck = max(v.co.z for v in boards.data.vertices)
assert abs(deck-26) < .001


def placement(points, pivot):
    if pivot.length > .001:
        raise ValueError('pivot')
    # Preserve the measured inner Croft jambs. Require both sides.
    for side, jamb in ((1, 46.482459), (-1, 46)):
        if min(side*p.y for p in points if side*p.y >= 0) < jamb:
            raise ValueError('door')
    if min(p.z for p in points) < deck:
        raise ValueError('floor')
    # Architecture.inl lifts both main and bay by 46 cm on Piles. Compare
    # to the deck and low posts defined by Room.h and Interiors/Floor.inl.
    for lift, room_deck in ((0, 33), (46, 79)):
        if abs(max(p.z for p in points)+lift-(room_deck+97)) > .001:
            raise ValueError('height')


def points(obj):
    return [obj.matrix_world @ v.co for v in obj.data.vertices]


if '--controls' in sys.argv:
    base = points(source)
    origin = Vector((0, 0, 0))
    placement(base, origin)
    for reason, sample, pivot in (
            ('height', [v.co for v in full.data.vertices], origin),
            ('height', [p-Vector((0, 0, 1)) for p in base], origin),
            ('door', base+[Vector((-112, 0, 90))], origin),
            ('floor', base+[Vector((-112, 120, deck-1))], origin),
            ('pivot', base, Vector((0, 0, 46)))):
        try:
            placement(sample, pivot)
        except ValueError as exc:
            assert str(exc) == reason, exc
        else:
            raise RuntimeError('Accepted adverse input: '+reason)
    print('BraceCut controls PASS full kit, short cut, door, floor and raised pivot')
else:
    # Derive the exact retained vertices and section from original shaft edges.
    original = [v.co.copy() for v in full.data.vertices]
    retained = [p for p in original if p.z < 130]
    for edge in full.data.edges:
        a, b = (original[i] for i in edge.vertices)
        if min(a.z, b.z) < 130 < max(a.z, b.z):
            retained.append(a.lerp(b, (130-a.z)/(b.z-a.z)))
    expected = KDTree(len(retained))
    for i, p in enumerate(retained):
        expected.insert(p, i)
    expected.balance()

    def lower_corners(mesh):
        # Both foot rings and every cord turn lie wholly below the section.
        paint = mesh.color_attributes['Paint'].data
        uv = mesh.uv_layers['Surface'].data
        return Counter((tuple(mesh.vertices[loop.vertex_index].co),
                        tuple(uv[loop.index].uv), tuple(paint[loop.index].color_srgb))
                       for loop in mesh.loops if mesh.vertices[loop.vertex_index].co.z < 130)

    assert lower_corners(source.data) == lower_corners(full.data)
    before = set(scene.objects)
    bpy.ops.import_scene.fbx(filepath=str(fbx), colors_type='SRGB')
    bpy.context.view_layer.update()
    imported, = set(scene.objects)-before
    for obj in (source, imported):
        mesh = obj.data
        coords = points(obj)
        placement(coords, obj.matrix_world.translation)
        assert not mesh.materials and len(coords) == len(retained)
        matches = [expected.find(p) for p in coords]
        assert len({i for _, i, _ in matches}) == len(retained)
        assert max(d for _, _, d in matches) < .001
        bm = bmesh.new()
        bm.from_mesh(mesh)
        assert all(e.is_contiguous for e in bm.edges)
        bm.free()
        paint = mesh.color_attributes.active_color.data
        uv = mesh.uv_layers.active.data
        assert len(mesh.loops) == len(uv) == len(paint)
        caps = []
        for face in mesh.polygons:
            polygon = [coords[i] for i in face.vertices]
            assert min(p.y for p in polygon)*max(p.y for p in polygon) > 0
            assert face.area > 0
            if all(abs(p.z-130) < .001 for p in polygon):
                assert len(polygon) == 8 and face.normal.z > .999
                caps.append(face.center.y)
                for j in face.loop_indices:
                    p = coords[mesh.loops[j].vertex_index]
                    assert (uv[j].uv-Vector((p.x*.01, p.y*.01))).length < .00001
                    assert max(abs(c*255-byte) for c, byte in
                               zip(paint[j].color_srgb, (239, 188, 115, 255))) < 1.01
        assert len(caps) == 2 and min(caps) < 0 < max(caps)
        mesh.calc_loop_triangles()
        print(obj.name, 'cm', tuple(obj.dimensions), 'pivot', tuple(obj.matrix_world.translation),
              'vertices', len(coords), 'triangles', len(mesh.loop_triangles),
              'min abs Y', min(abs(p.y) for p in coords), 'min Z', min(p.z for p in coords),
              'post tops main/bay', [max(p.z for p in coords)+lift for lift in (0, 46)])

    a, b = source.data, imported.data
    assert [tuple(f.vertices) for f in a.polygons] == [tuple(f.vertices) for f in b.polygons]
    assert max((p-q).length for p, q in zip(points(source), points(imported))) < .001
    for name, layer, tolerance in (
            ('uv', lambda m: m.uv_layers.active.data, 1e-5),
            ('color_srgb', lambda m: m.color_attributes.active_color.data, 1/255+1e-6)):
        error = max(abs(x-y) for v, w in zip(layer(a), layer(b))
                    for x, y in zip(getattr(v, name), getattr(w, name)))
        print(name, 'maximum corner error', error)
        assert error <= tolerance
    print('BraceCut reopen PASS', fbx.stat().st_size, 'FBX bytes')
