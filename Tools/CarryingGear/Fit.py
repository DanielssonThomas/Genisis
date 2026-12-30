"""Run in Blender against saved shells in a pilot or fitted trial."""
from pathlib import Path
import sys
import bpy
from mathutils import Matrix, Vector

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).absolute().parent))
CAST = Path(__file__).absolute().parents[2] / 'Art/Lakeside'
FITS = {'Mara': 0, 'MaraWinter': 1, 'Medium': 2, 'Finn': 4, 'FinnWinter': 5}
from Preview import POSES, surface


def check(path, name, depth):
    bpy.ops.wm.open_mainfile(filepath=str(CAST / (name + '.blend')), load_ui=False, use_scripts=False)
    with bpy.data.libraries.load(str(path)) as (_, dst):
        dst.objects = [path.stem]
    gear, = dst.objects
    group = gear.vertex_groups['Bindings'].index
    mesh = gear.data
    band = {v.index for v in mesh.vertices if any(g.group == group for g in v.groups)}
    mount = Matrix.Translation((-30-depth, 0, 116))
    wall = surface(mesh, mount, [p.vertices[:] for p in mesh.polygons if p.vertices[0] not in band])
    rig = bpy.data.objects['Armature']
    body = bpy.data.objects[name]
    chest = rig.pose.bones['Chest']
    failures = []
    for sign in (-1, 1):
        ids = {i for i in band if sign * mesh.vertices[i].co.y > 0}
        faces = [p.vertices[:] for p in mesh.polygons if p.vertices[0] in ids]
        strap = surface(mesh, mount, faces)
        points = [mount @ mesh.vertices[i].co for i in sorted(ids)]
        if not (max(p.z for p in points) > 125 and max(p.x for p in points) > 12+depth
                and any(abs(p.x) < 3 and abs(p.y) > 17+depth and p.z < 101 for p in points)):
            failures.append(('missing shoulder, front or underarm', sign))
        seams = [faces[i] for i, _ in strap.overlap(wall)]
        heights = [mesh.vertices[i].co.z for face in seams for i in face]
        if not heights or min(heights) > -15 or max(heights) < -5:
            failures.append(('missing upper or lower seam', sign))
        for action, frame in POSES + [('Walk', k) for k in (4, 7, 9, 12, 19, 22, 23, 24, 27)]:
            clip = bpy.data.actions[action]
            rig.animation_data.action = clip
            rig.animation_data.action_slot = clip.slots[0]
            bpy.context.scene.frame_set(frame)
            model = body.evaluated_get(bpy.context.evaluated_depsgraph_get())
            pose = rig.matrix_world @ chest.matrix @ chest.bone.matrix_local.inverted()
            cast = surface(model.data, pose.inverted() @ model.matrix_world)
            if frame == 8 and path.stem == 'Basket' and sign == 1 and len(points) % 12 == 0:
                for j in range(0, len(points), 12):
                    row = points[j:j+12]
                    center = sum(row, Vector()) / 12
                    def distance(v):
                        near, n, _, dist = cast.find_nearest(v)
                        return dist if (v-near).dot(n) > 0 else -dist
                    print('row', name, j//12, *(round(c, 2) for c in center), round(min(map(distance, row)), 2), round(distance(center), 2))
            hits = strap.overlap(cast)
            if hits:
                sample = [mount @ mesh.vertices[faces[i][0]].co for i, _ in hits]
                failures.append((sign, action, frame, len(hits),
                                 sorted({round(p.z) for p in sample})))
    print('Fit', path.stem, name, failures or 'PASS', flush=True)
    return not failures


if __name__ == '__main__':
    source = Path(sys.argv[-1]).resolve(strict=True)
    if source.is_file():
        assert check(source, 'Finn', FITS['Finn']), 'Invalid pilot strap'
    else:
        results = [check(source / profile / (gear + '.blend'), name, depth)
                   for profile, depth in FITS.items()
                   for name in (('Linn', 'Birch') if profile == 'Medium' else (profile,))
                   for gear in ('Basket', 'Pack')]
        assert all(results), 'Invalid fitted straps'
