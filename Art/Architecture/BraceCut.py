"""Build only the revealed-room support from the editable exterior kit, in cm."""
from pathlib import Path

import bmesh
import bpy
from mathutils import Matrix

root = Path(__file__).resolve().parents[2]
scene_file = root / 'Art/Architecture/BraceCut.blend'
exports = root / 'Saved/M4/FBX'
# Room.h deck height plus the short post in Interiors/Floor.inl.
plane = 33 + 97
grain = (239/255, 188/255, 115/255, 1)

if bpy.app.version != (5, 3, 1) or bpy.data.filepath:
    raise RuntimeError('Use Blender 5.3.1 with --factory-startup and no open file')
if scene_file.exists() or any(exports.iterdir()):
    raise RuntimeError('Use a clean staging tree and an empty Saved/M4/FBX directory')

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = .01
with bpy.data.libraries.load(str(scene_file.with_name('Workshop.blend'))) as (_, loaded):
    loaded.objects = ['Brace']
obj, = loaded.objects
scene.collection.objects.link(obj)
bpy.context.view_layer.update()
if obj.matrix_world != Matrix.Identity(4):
    raise RuntimeError('Exterior support no longer uses the assembly pivot')
obj.name = obj.data.name = 'BraceCut'

# Keep the original taper, softened edges and all six lower cord turns.
# Cut in the assembly plane, leaving two horizontal octagonal end faces.
mesh = obj.data
bm = bmesh.new()
bm.from_mesh(mesh)
bmesh.ops.bisect_plane(bm, geom=[*bm.verts, *bm.edges, *bm.faces],
                       plane_co=(0, 0, plane), plane_no=(0, 0, 1), clear_outer=True)
rim = [e for e in bm.edges if e.is_boundary]
if len(rim) != 16 or any(abs(v.co.z-plane) > .001 for e in rim for v in e.verts):
    raise RuntimeError('Expected exactly two board sections')
for edge in rim:
    for vertex in edge.verts:
        vertex.co.z = plane
caps = bmesh.ops.holes_fill(bm, edges=rim, sides=8)['faces']
if len(caps) != 2 or any(len(f.verts) != 8 for f in caps):
    raise RuntimeError('Incomplete end grain')
for face in caps:
    face.normal_update()
    if face.normal.z < 0:
        face.normal_flip()
    face.smooth = False
bm.to_mesh(mesh)
bm.free()
mesh.update()
uv = mesh.uv_layers['Surface']
paint = mesh.color_attributes['Paint']
for face in mesh.polygons:
    if all(mesh.vertices[i].co.z == plane for i in face.vertices):
        for j in face.loop_indices:
            p = mesh.vertices[mesh.loops[j].vertex_index].co
            uv.data[j].uv = (p.x*.01, p.y*.01)
            paint.data[j].color_srgb = grain

obj.select_set(True)
bpy.context.view_layer.objects.active = obj
bpy.ops.export_scene.fbx(filepath=str(exports / 'BraceCut.fbx'), use_selection=True,
    apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z',
    mesh_smooth_type='FACE', colors_type='SRGB', bake_anim=False, path_mode='STRIP')
bpy.ops.wm.save_as_mainfile(filepath=str(scene_file), compress=True)
print('BraceCut authored', len(mesh.vertices), 'vertices', len(mesh.polygons), 'faces')
