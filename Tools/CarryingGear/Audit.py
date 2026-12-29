"""Compare the saved scene to clean Blender imports without loading the generator."""
import bmesh
import bpy
import numpy as np


def inspect_mesh(name):
    obj = bpy.data.objects[name]
    assert obj.type == 'MESH' and not obj.parent and not obj.modifiers
    assert np.allclose(obj.matrix_world, np.eye(4), atol=1e-5), obj.matrix_world
    data = obj.data
    assert len(data.materials) == 1 and data.materials[0].name == 'Paint'
    assert all(f.material_index == 0 and f.area > 0 for f in data.polygons)
    bm = bmesh.new()
    bm.from_mesh(data)
    assert all(e.is_manifold and e.is_contiguous for e in bm.edges)
    assert bm.calc_volume(signed=True) > 0
    bm.free()
    colors = data.color_attributes['Paint']
    assert colors.domain == 'CORNER' and colors.data_type == 'BYTE_COLOR'
    fields = dict(points=np.array([v.co[:] for v in data.vertices]),
                  topology=np.array([loop.vertex_index for loop in data.loops]),
                  sizes=np.array([p.loop_total for p in data.polygons]),
                  normals=np.array([n.vector[:] for n in data.corner_normals]),
                  uv=np.array([v.uv[:] for v in data.uv_layers['Surface'].data]),
                  paint=np.array([c.color_srgb[:] for c in colors.data]))
    for field in fields.values():
        assert field.size and np.isfinite(field).all()
    assert len(fields['paint']) == len(fields['uv']) == len(fields['normals']) == len(data.loops)
    assert np.min(np.linalg.norm(fields['normals'], axis=1)) > .99
    assert np.ptp(fields['paint'][:, :3], axis=0).max() > .25
    return fields


def audit(out, parts):
    scene = bpy.context.scene
    assert abs(scene.unit_settings.scale_length - .01) < 1e-7
    assert {obj.name for obj in scene.objects} == set(parts)
    assert not bpy.data.actions and not bpy.data.libraries
    original = {name: inspect_mesh(name) for name in parts}
    shell = original['Basket']['points']
    assert np.allclose(shell.min(axis=0), [-11.8, -19.2, -24], atol=.01)
    assert 20 < shell[:, 0].max() < 25 and abs(shell[:, 1].max() - 19.2) < .01
    bundle = original['Load']['points']
    assert bundle[:, 2].min() == -9 and bundle[:, 2].max() == 10
    results = {}
    for name in parts:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene = bpy.context.scene
        scene.unit_settings.system = 'METRIC'
        scene.unit_settings.scale_length = .01
        bpy.ops.import_scene.fbx(filepath=str(out / (name + '.fbx')),
                                 use_anim=False, use_image_search=False, colors_type='SRGB')
        assert [o.name for o in scene.objects] == [name] and not bpy.data.actions
        imported = inspect_mesh(name)
        errors = {}
        for key, before in original[name].items():
            after = imported[key]
            assert before.shape == after.shape, (name, key)
            errors[key] = float(np.max(np.abs(after - before)))
            tolerance = {'points': .001, 'paint': 1 / 255 + 1e-6,
                         'normals': .002, 'uv': .00001}.get(key, 0)
            assert errors[key] <= tolerance, (name, key, errors[key])
        results[name] = dict(vertices=len(imported['points']),
                             triangles=int(sum(imported['sizes'] - 2)),
                             maximum_errors=errors)
    return results
