"""New-build kit, centimetres, entrance at -X. Run Tools/Construction/Rooms.ps1
-Generate in a clean worktree. Preserve hand edits separately before rebuilding.
"""
import math
import random
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector

art = Path(__file__).resolve().parent
exports = art.parents[1] / 'Saved/M4/FBX'
exports.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = .01
bpy.context.preferences.filepaths.save_version = 0

# Reuse the published Workshop.py cuts and end grain without executing the
# protected generator (which also writes its complete scene and legacy FBX).
with bpy.data.libraries.load(str(art / 'Workshop.blend')) as (_, parts):
    parts.objects = ['Plank', 'Stock', 'Rock', 'Brace']
plank, stock, rock, brace = (obj.data for obj in parts.objects)
bark, honey, rope = 0x875035, 0xd39351, 0xe6be76


def begin(suffix):
    global name, vertices, faces, colors, rng
    name = prefix+suffix
    vertices, faces, colors = [], [], []
    rng = random.Random(name+'473')


def copy_mesh(mesh, transform, limit=None, stain=None):
    base = len(vertices)
    vertices.extend(transform(v.co) for v in mesh.vertices[:limit])
    paint = mesh.color_attributes['Paint'].data
    for face in mesh.polygons:
        if limit and max(face.vertices) >= limit:
            break
        faces.append(tuple(base+i for i in face.vertices))
        if stain and len(face.vertices) == 4:
            colors.append(stain)
        else:
            colors.append(tuple(paint[face.loop_start].color_srgb))


def timber(start, finish, r, color=bark, depth=None):
    a, b = Vector(start), Vector(finish)
    axis = (b-a).normalized()
    u = axis.cross(Vector((1, 0, 0) if abs(axis.z) > .92 else (0, 0, 1))).normalized()
    v = axis.cross(u)
    tone = rng.uniform(.93, 1.04)
    stain = tuple(min(1, ((color >> c) & 255)*tone/255) for c in (16, 8, 0))+(1,)
    # Templates run along +Y. Take just the first log of Stock, omitting ties.
    if depth:
        copy_mesh(plank, lambda p: a.lerp(b, .5+p.y/156)+u*(p.x*r/11)-v*(p.z*depth/6),
                  stain=stain)
    else:
        copy_mesh(stock, lambda p: a.lerp(b, .5+p.y/190)+(u*p.x-v*p.z)*(r/12), 36, stain)


def save():
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    assert not mesh.validate(), name
    uv = mesh.uv_layers.new(name='Surface')
    paint = mesh.color_attributes.new(name='Paint', type='BYTE_COLOR', domain='CORNER')
    for f, color in zip(mesh.polygons, colors, strict=True):
        a, b = sorted(range(3), key=lambda k: abs(f.normal[k]))[:2]
        for j in f.loop_indices:
            p = mesh.vertices[mesh.loops[j].vertex_index].co
            uv.data[j].uv = p[a]*.01, p[b]*.01
            paint.data[j].color_srgb = color
    obj = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(filepath=str(exports / (name+'.fbx')), use_selection=True,
        apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Y', axis_up='Z',
        mesh_smooth_type='FACE', colors_type='SRGB', bake_anim=False, path_mode='STRIP')
    print(name, len(vertices), len(faces))


def floorboard(x, y, end, radius):
    # Square both cut ends of the deck boards. The workshop plank's taper
    # leaves a gap at the exposed end where the first step meets the landing.
    timber((x, y, 21), (end, y, 21), radius, 0xb67542, 5)
    assert len(plank.vertices) == 32
    for ring in range(4):
        for j in range(8):
            vertices[-32+8*ring+j].yz = vertices[-24+j].yz


def platform(d, w):
    begin('Survey')
    for x in (-d-18, d+18):
        for y in (-w-18, w+18):
            timber((x, y, -16), (x, y, 46), 5, honey)
            timber((x, y, 31), (x, y, 39), 6.6, rope)
            if x < 0:
                timber((x, y, 34), (-x, y, 34), 1.6, rope)
            if y < 0:
                timber((x, y, 34), (x, -y, 34), 1.6, rope)
    save()
    begin('Bed')
    for y in range(-w, w+1, 20):
        timber((-d-21, y, -4), (d+21, y, -4), 13, 0x956338, 7)
    save()
    begin('Boards')
    # The centre boards run continuously across the threshold and landing.
    for side in (-1, 1):
        for j in range(3):
            y = side*(j+.5)*21
            floorboard(-d-145, y, d+24, 11)
        for j in range(w//20-2):
            y = side*(73+20*j)
            floorboard(-d-24, y, d+24, 10.5)
    save()
    for part, steps, height in [('Sill', 1, 26), ('Piles', 4, 72)]:
        begin(part)
        for x in (-d-12, 0, d+12):
            timber((x, -w-24, height-18), (x, w+24, height-18), 10, bark)
            for y in (-w-12, 0, w+12):
                if steps > 1:
                    copy_mesh(rock, lambda p: Vector((x+p.x, y+p.y, 3+p.z*2)))
                    timber((x, y, 14), (x, y*.7, height-18), 8, honey)
                timber((x, y, -35), (x, y, height-16), 13)
        for y in (-49, 49):
            timber((-d-144, y, height-18), (-d-10, y, height-18), 10)
            timber((-d-133, y, -30), (-d-133, y, height-14), 11)
        for j in range(steps):
            z = height*(steps-j)/(steps+1)
            x = -d-158-26*j
            timber((x, -64, z-6), (x, 64, z-6), 13, honey, 6)
            for y in (-50, 50):
                timber((x, y, -16), (x, y, z-9), 10)
        save()



def ties(x, y, z):
    for j in range(3):
        at = z+4*j
        timber((x, y, at), (x, y, at+4), 12, rope)


def gable(d, w, family, rise, tiles, trim, enclosed):
    a, b = d+12, w+12
    pitch = rise/b
    begin(family+'Frame')
    for x in (-a, a):
        for side in (-1, 1):
            y = side*b
            timber((x, y, 18), (x, y, 266), 11)
            ties(x, y, 216)
            timber((x, y, 175), (x, side*86, 250), 8, honey)
            timber((x, side*(b+27), 266-pitch*27), (x, 0, 262+rise), 10)
            if x < 0:
                timber((x, side*72, 22), (x, side*72, 250), 10, honey)
        timber((x, -b-20, 250), (x, b+20, 250), 10, honey)
        timber((x, 0, 250), (x, 0, 263+rise), 8, honey)
    for y in (-b, b):
        timber((-a-22, y, 248), (a+22, y, 248), 10)
    timber((-a-33, 0, 262+rise), (a+33, 0, 262+rise), 11)
    save()

    begin(family+'Wall')
    for j in range(14):
        z = 34+16*j
        for sign in (-1, 1):
            y = sign*b
            if enclosed and 5 <= j <= 9:
                for side in (-1, 1):
                    timber((side*50, y, z), (side*(a+8), y, z), 9, honey, 8.6)
            elif enclosed or j < 8:
                timber((-a-11, y, z), (a+11, y, z), 9, 0xc28347, 8.6)
            if enclosed or j < 5:
                timber((-a, y, z), (-a, sign*72, z), 9, 0xb9713c, 8.6)
        timber((a, -b, z), (a, b, z), 9, 0xae6a39, 8.6)
    for side in (-1, 1):
        if enclosed:
            timber((-56, side*(b+8), 104), (56, side*(b+8), 104), 7, trim, 6)
            for x in (-36, 0, 36):
                timber((x, side*b, 103), (x, side*b, 195), 4)
        # Tie the two shoulders together over the lintel.
        timber((side*(a+8), 0, 259), (side*(a+8), 0, 250+rise), 6, honey, 5)
        for j in range(1, int(rise/14)+1):
            span = max(8, b-(14*j-7)/pitch)
            timber((side*a, -span, 250+j*14), (side*a, span, 250+j*14), 8, trim, 8)
        timber((-a-9, side*72, 157), (-a-9, side*72, 248), 8, trim, 8)
        ties(-a-8, side*72, 152)
    timber((-a-10, -85, 248), (-a-10, 85, 248), 8, trim, 9)
    save()

    begin(family+'Roof')
    count = round((d+35)/12)
    stride = (b+30)/5
    for side in (-1, 1):
        for row in range(5):
            for i in range(count):
                x = (i-(count-1)/2)*24
                y = b+30-stride*row+rng.uniform(-2, 2)
                z = 279+rise-y*pitch+row*2
                length = stride+9
                timber((x, side*y, z), (x, side*(y-length), z+length*pitch),
                       12.8, tiles[row], 8)
        for x in (-a-26, a+26):
            timber((x, side*(b+31), 282-31*pitch), (x, 0, 292+rise), 9, honey, 10)
        timber((-a-32, side*(b+25), 270-25*pitch), (a+32, side*(b+25), 270-25*pitch), 7)
    timber((-a-37, 0, 292+rise), (a+37, 0, 292+rise), 13)
    for x in (-a-25, a+25):
        timber((x-6, 0, 292+rise), (x+6, 0, 292+rise), 15, rope)
    save()


def repairs(d, w):
    begin('Damage')
    for side in (-1, 1):
        for x in (-d-23, d+23):
            points = [(x, side*(w+12+dy), z) for dy, z in
                      [(3, 104), (-5, 75), (4, 66), (-3, 49), (6, 30)]]
            for a, b in zip(points, points[1:]):
                timber(a, b, 2.4, 0x39211c)
        for j in range(3):
            timber((-d+28*j, side*(w+25), 6), (-d+85+29*j, side*(w+39), 11), 7, bark, 5)
    save()

    # Retain the three turns around each socket from the approved Brace.
    # Shift its foot and head onto the new corner and continuous front rail.
    def shift(p):
        t = min(1., max(0., (p.z-58)/126))
        offset = (w+12-126)*(1-t)+15*t
        return Vector((p.x+98-d-12, p.y+math.copysign(offset, p.y), p.z+47*t))

    begin('Brace')
    copy_mesh(brace, shift)
    save()
    # Bisect the same mesh at the new cutaway post top. Seal both sawn ends.
    mesh = scene.objects[name].data.copy()
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.bisect_plane(bm, geom=[*bm.verts, *bm.edges, *bm.faces],
                          plane_co=(0, 0, 123), plane_no=(0, 0, 1), clear_outer=True)
    caps = bmesh.ops.holes_fill(bm, edges=[e for e in bm.edges if e.is_boundary], sides=8)['faces']
    assert len(caps) == 2
    for face in caps:
        face.normal_update()
        if face.normal.z < 0:
            face.normal_flip()
    bm.to_mesh(mesh)
    bm.free()
    begin('BraceCut')
    copy_mesh(mesh, lambda p: p.copy())
    for i, face in enumerate(mesh.polygons):
        if all(abs(mesh.vertices[k].co.z-123) < .001 for k in face.vertices):
            colors[i] = (239/255, 188/255, 115/255, 1)
    save()
    bpy.data.meshes.remove(mesh)


def bough(d, w):
    # A single reed pitch. Keep the low rear edge above standing height.
    a, b = d+12, w+12

    def eave(x):
        return 306-.32*x

    begin('BoughFrame')
    for y in (-b, b):
        for x in (-a, a):
            timber((x, y, 18), (x, y, eave(x)), 11)
            ties(x, y, eave(x)-29)
        timber((-a-28, y, eave(-a-28)), (a+28, y, eave(a+28)), 10, honey)
        timber((-a, y, 234), (-a+87, y, eave(-a+87)), 8)
    for x in (-a, 0, a):
        timber((x, -b-20, eave(x)), (x, b+20, eave(x)), 10)
    timber((-a, -b-18, 250), (-a, b+18, 250), 10, honey)
    for y in (-b, b):
        timber((-a, y, 169), (-a, y*.59, 250), 8)
        jamb = 72 if y > 0 else -72
        timber((-a, jamb, 22), (-a, jamb, 250), 10, honey)
        ties(-a, jamb, 205)
    save()

    begin('BoughWall')
    for j in range(7):
        timber((a, -b, 34+16*j), (a, b, 34+16*j), 9, 0xad6a38)
    for y in (-b, b):
        for j in range(14):
            x = a-17-21*j
            timber((x, y, 25), (x+2, y, 86+j*7), 11, honey, 8)
    save()

    begin('BoughRoof')
    for row, tint in enumerate([0xad7935, 0xc98d36, 0xdda13c, 0xe9b84f, 0xf2c75e]):
        for j in range(20):
            y = (j-9.5)*24
            x = a+30-75*row+rng.uniform(-3, 3)
            z = eave(x)+15+row*2
            timber((x, y, z), (x-84, y, z+84*.32), 12.8, tint, 9)
    for y in (-b-27, b+27):
        timber((-a-27, y, eave(-a-27)+22), (a+30, y, eave(a+30)+15), 7)
    for x in (-a-20, a+20):
        timber((x, -b-36, eave(x)+21), (x, b+36, eave(x)+21), 9)
    save()


for prefix, d, w in [('Room', 150, 200), ('RoomBay', 120, 120)]:
    platform(d, w)
    repairs(d, w)
    if prefix == 'Room':
        bough(d, w)
        gable(d, w, 'Croft', 87, [0xa65d32, 0xc17135, 0xd58442, 0xe89e52, 0xe9a456], 0x347771, False)
    gable(d, w, 'Lodge', .56*(w+12), [0x744132, 0x964334, 0xa84b33, 0xb35336, 0xc85f3e], 0x367871, True)
    gable(d, w, 'Stilt', .67*(w+12), [0x385651, 0x3b675f, 0x478478, 0x538f80, 0x649888], 0xa04836, True)

# Default to the occupied Lodge combination in the source viewport.
for obj in scene.objects:
    obj.hide_set(not (obj.name.startswith('RoomLodge') or obj.name in {'RoomBoards', 'RoomSill'}))
bpy.ops.object.select_all(action='DESELECT')
bpy.ops.wm.save_as_mainfile(filepath=str(art / 'Rooms.blend'), compress=True)
