"""Run on the revised Workshop.blend. Pass the original scene after --."""
from pathlib import Path
import sys

import bpy
from mathutils import Matrix

root = Path(__file__).resolve().parents[2]
source = bpy.context.scene.objects['Brace']
fbx = root / 'Saved/M4/FBX/Brace.fbx'
original = Path(sys.argv[sys.argv.index('--') + 1]).resolve()
assert original != Path(bpy.data.filepath).resolve()
assert bpy.app.version == (5, 3, 1)


def snapshot(obj):
    mesh = obj.data
    return (obj.matrix_world.copy(), [tuple(v.co) for v in mesh.vertices],
            [tuple(f.vertices) for f in mesh.polygons],
            [tuple(c.color_srgb) for c in mesh.color_attributes['Paint'].data],
            [tuple(u.uv) for u in mesh.uv_layers['Surface'].data],
            [m.name for m in mesh.materials])


# Read the prior objects into memory only. Match by original name before Blender
# appends suffixes to avoid collisions with this scene.
with bpy.data.libraries.load(str(original)) as (prior, loaded):
    names = sorted(prior.objects)
    loaded.objects = list(names)
assert names == sorted(bpy.context.scene.objects.keys())
for name, old in zip(names, loaded.objects):
    if name != 'Brace':
        assert snapshot(old) == snapshot(bpy.context.scene.objects[name]), name
    else:
        assert old.matrix_world == source.matrix_world == Matrix.Identity(4)
print('Unchanged companion meshes:', len(names) - 1)

before = set(bpy.context.scene.objects)
bpy.ops.import_scene.fbx(filepath=str(fbx), colors_type='SRGB')
bpy.context.view_layer.update()
imported, = set(bpy.context.scene.objects) - before
for obj in (source, imported):
    mesh = obj.data
    print(obj.name, 'cm', tuple(obj.dimensions), 'pivot', tuple(obj.matrix_world.translation),
          'vertices', len(mesh.vertices), 'faces', len(mesh.polygons), 'slots', len(mesh.materials))
    assert not mesh.materials  # UE assigns M_WoodPaint in Import.py.
    assert obj.matrix_world.translation.length < .001
    assert mesh.uv_layers.active and mesh.color_attributes.active_color

a, b = source.data, imported.data
assert len(a.vertices) == len(b.vertices) and len(a.polygons) == len(b.polygons)
assert (source.dimensions - imported.dimensions).length < .001
# Compare assembled coordinates after the FBX axis and unit conversions.
error = max((source.matrix_world @ v.co - imported.matrix_world @ w.co).length
            for v, w in zip(a.vertices, b.vertices))
print('Maximum indexed vertex error (cm)', error)
assert error < .001
for f, g in zip(a.polygons, b.polygons):
    assert tuple(f.vertices) == tuple(g.vertices)
for attr in ('uv', 'color_srgb'):
    def layer(mesh):
        return (mesh.uv_layers.active if attr == 'uv' else mesh.color_attributes.active_color).data
    left, right = layer(a), layer(b)
    assert len(left) == len(right) == len(a.loops)
    delta = max(abs(x-y) for v, w in zip(left, right) for x, y in zip(getattr(v, attr), getattr(w, attr)))
    print(attr, 'maximum corner error', delta)
    assert delta <= (1e-5 if attr == 'uv' else 1/255 + 1e-6)
print('Brace round trip passed', fbx.stat().st_size, 'bytes')
