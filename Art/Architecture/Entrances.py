"""Centimetres, *runtime* coordinates. FBX import mirrors Blender Y.
Run Tools/Construction/Entrances.ps1 under the construction lock.
"""
from pathlib import Path
from math import cos, sin, tau
import bpy
from mathutils import Vector

art = Path(__file__).resolve().parent
exports = art.parents[1] / 'Saved/M4/FBX'
exports.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version = 0
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = .01
honey, bark, cord, blue = 0xce8749, 0x79432b, 0xf2c67b, 0x398993
verts, faces, colors = [], [], []


def strand(a, b, r, color, width=None, taper=.96):
    # Lay cut faces on both ends. Retain the slight taper of split willow.
    a, b = Vector(a), Vector(b)
    axis = (b-a).normalized()
    u = axis.cross(Vector((1, 0, 0)) if abs(axis.z) > .9 else Vector((0, 0, 1))).normalized()
    v = axis.cross(u)
    rings = []
    for origin, scale in [(a, 1), (b, taper)]:
        ring = []
        for j in range(8):
            t = (j+.5)*tau/8
            offset = u*cos(t)*(width or r)+v*sin(t)*r
            x, y, z = origin+scale*offset
            ring.append(len(verts))
            verts.append((x, -y, z))
        rings.append(ring)
    left, right = rings
    faces.extend((left, right[::-1]))
    colors.extend([honey, honey])
    for j in range(8):
        faces.append((left[j-1], right[j-1], right[j], left[j]))
        colors.append(color)


def finish(name):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    assert not mesh.validate(), name
    uv = mesh.uv_layers.new(name='Surface')
    paint = mesh.color_attributes.new(name='Paint', type='BYTE_COLOR', domain='CORNER')
    for f, color in zip(mesh.polygons, colors, strict=True):
        a, b = sorted(range(3), key=lambda k: abs(f.normal[k]))[:2]
        for j in f.loop_indices:
            p = mesh.vertices[mesh.loops[j].vertex_index].co
            uv.data[j].uv = p[a]*.01, p[b]*.01
            paint.data[j].color_srgb = tuple(((color >> k) & 255)/255 for k in (16, 8, 0))+(1,)
    obj = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=str(exports / (name+'.fbx')), use_selection=True,
        apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z',
        mesh_smooth_type='FACE', colors_type='SRGB', bake_anim=False, path_mode='STRIP')
    verts.clear()
    faces.clear()
    colors.clear()


# Two forked bearings tied to the jamb and a receiving peg opposite.
for z in (14, 194):
    strand((0, 0, z), (24, 0, z), 6, bark)
    for dz in (-2, 1, 4):
        strand((0, 0, z+dz), (14, 0, z+dz), 1.15, cord, 7)
strand((-9, 144, 99), (24, 144, 99), 4, bark)
finish("EntryPivot")

# Split reed facing, two irregular saplings, cross rails and crossed ties.
strand((0, 0, 1), (0, 0, 209), 4.7, bark)
strand((0, 135, 2), (0, 135, 207), 3.4, honey)
for j in range(17):
    y = 6+7.6*j
    strand((0, y, 4+j%3), (0, y+.5, 207-j%4), 2.4,
           [0xc78143, 0xad5d33, 0xb87142, 0xc27d4a][j%4], 4.4, .99)
for z in (34, 160):
    strand((-5, 0, z), (-5, 136, z+3), 4.2, bark)
    for y in (6, 43, 85, 128):
        for side in (-1, 1):
            strand((-9, y-5, z+1-6*side), (-9, y+5, z+2+6*side), 1.1, cord)
strand((5, 3, 35), (5, 134, 162), 3.3, honey)
finish("EntryLeaf")

# A through spindle operates the wooden catch from either face.
strand((-11, 0, 0), (11, 0, 0), 3, bark)
for x in (-9, 9):
    strand((x, -5, 0), (x, 24 if x < 0 else 8, 0), 3, honey)
    for y in (-2, 1, 4):
        strand((x, y, 0), (x, y+1.6, 0), 3.6, cord)
finish("EntryLatch")

# Hanging mat has its origin at the header. Opposed staggered reed faces
# expose the ochre weft at the selvedges and the blue bands.
for j in range(31):
    y = -60+j*4
    strand((0, y, -206), (0, y, 0), 1.4, [0xb96834, honey, 0xd29052][j%3], 2.4)
for j in range(32):
    z = -4-j*6.4
    stripe = j in (2, 3, 24, 26, 29)
    for x in (-1.6, 1.6):
        strand((x, -62, z), (x, 62, z), 2.2, blue if stripe else cord, 1.4)
finish("EntryWeave")
strand((0, -65, 0), (0, 65, 0), 7, honey)
for y in (-56, -52, 52, 56):
    strand((0, y, 0), (0, y+2, 0), 7.8, blue)
finish("EntryRoll")
for x in (-7, 7):
    strand((0, 0, 106), (x, 0, 0), 1.4, cord)
    strand((x, 0, -6), (x, 0, 6), 3, blue)
finish("EntryPull")

# The deck datum runs across four squared stakes and two transverse rails.
# The footprint also covers the ends of the rails and each compact lashing.
for x in (-30, 30):
    for y in (-49, 49):
        strand((x, y, -114), (x, y, -11), 7, bark)
        for z in (-22, -19):
            strand((x, y, z), (x, y, z+2), 8, cord)
    strand((x, -57, -13), (x, 57, -13), 7, bark)
for j in range(6):
    y = -50+j*20
    strand((-40, y, -4), (40, y, -4), 4/cos(tau/16),
           (0xc07e42, 0xbc723c, 0xb67542)[j%3], 10/cos(tau/16), 1)
finish("EntryLanding")

# One-centimetre axial unit. The live span follows the operator's grip.
strand((0, 0, 0), (1, 0, 0), 1.15, cord, taper=1)
finish("EntryLine")

for obj in scene.objects:
    obj.hide_set(obj.name not in {'EntryPivot', 'EntryLeaf'})
bpy.ops.object.select_all(action='DESELECT')
bpy.ops.wm.save_as_mainfile(filepath=str(art / 'Entrances.blend'), compress=True)

