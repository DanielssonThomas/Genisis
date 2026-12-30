"""Create, export and reimport fitted variants in a new private trial."""
from hashlib import sha256
import json
from pathlib import Path
import sys
import bmesh
import bpy
import numpy as np

sys.dont_write_bytecode = True
HERE = Path(__file__).absolute().parent
ART = HERE.parents[1] / 'Art'
sys.path[:0] = [str(HERE), str(ART / 'CarryingGear'), str(ART / 'Lakeside')]
from Audit import inspect_mesh, inspect_pack
from Fit import FITS
from forms import Mesh
from straps import loop
import basket
import pack


def fitted(name, depth):
    # Keep both audited pilots unchanged. Replace the tagged leather islands
    # only, retaining the original shell courses, ties, rolled rim and paint.
    shell = (basket if name == 'Basket' else pack).shell()
    group = shell.vertex_groups['Bindings']
    ids = {v.index for v in shell.data.vertices if any(g.group == group.index for g in v.groups)}
    bm = bmesh.new()
    bm.from_mesh(shell.data)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.index in ids], context='VERTS')
    bm.to_mesh(shell.data)
    bm.free()
    straps = Mesh()
    for side in (-1, 1):
        loop(straps, depth, side, name == 'Pack')
    bands = straps.finish('Leather')
    bands.vertex_groups.new(name=group.name).add(list(range(len(straps.pts))), 1, 'REPLACE')
    bpy.context.view_layer.objects.active = shell
    bands.select_set(True)
    shell.select_set(True)
    bpy.ops.object.join()
    return shell


def build(out, name, depth):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = .01
    shell = fitted(name, depth)
    if name == 'Pack':
        inspect_pack(shell)
    source = inspect_mesh(name)
    bpy.ops.wm.save_as_mainfile(filepath=str(out / (name + '.blend')), compress=True)
    fbx = out / (name + '.fbx')
    bpy.ops.export_scene.fbx(filepath=str(fbx), use_selection=True, object_types={'MESH'},
                             axis_forward='-Y', axis_up='Z', apply_scale_options='FBX_SCALE_UNITS',
                             mesh_smooth_type='FACE', colors_type='SRGB', bake_anim=False,
                             path_mode='STRIP')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = 'METRIC'
    bpy.context.scene.unit_settings.scale_length = .01
    bpy.ops.import_scene.fbx(filepath=str(fbx), use_anim=False, use_image_search=False, colors_type='SRGB')
    imported = inspect_mesh(name)
    for key, before in source.items():
        tolerance = {'points': .001, 'paint': 1 / 255 + 1e-6,
                     'normals': .002, 'uv': .00001}.get(key, 0)
        assert before.shape == imported[key].shape and np.max(np.abs(imported[key]-before)) <= tolerance, key
    return dict(sha256=sha256(fbx.read_bytes()).hexdigest(), triangles=int(sum(source['sizes']-2)))


if __name__ == '__main__':
    assert bpy.app.background and bpy.app.version == (5, 3, 1) and __debug__
    trial = Path(sys.argv[-1]).resolve(strict=True)
    assert trial.parent == HERE.parents[1] / 'Saved/CarryingGear'
    for profile, depth in FITS.items():
        folder = trial / profile
        folder.mkdir()
        result = {name: build(folder, name, depth) for name in ('Basket', 'Pack')}
        (folder / 'export.json').write_text(json.dumps(result, indent=2))
