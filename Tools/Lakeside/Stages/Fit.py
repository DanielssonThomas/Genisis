"""Fit only the approved tunic, belt, clasp and cord. Never save a baseline scene."""
from pathlib import Path
import math
import bpy

cast = Path(__file__).resolve().parents[3] / 'Art/Lakeside'
dest = cast / 'Stages'
dest.mkdir(exist_ok=True)
assert bpy.app.version == (5, 3, 1)
bpy.context.preferences.filepaths.save_version = 0


def fit(mesh, cord):
    # The cast's original centimetre frames face +X. Keep the legs under the
    # hem and the arms outside the tunic, even where layers overlap in space.
    for vertex in mesh.data.vertices:
        x, y, z = vertex.co
        if not cord and not any(mesh.vertex_groups[g.group].name in ('Hips', 'Chest')
                                and g.weight > 0 for g in vertex.groups):
            continue
        if x <= 0 or z > 123 or z < 55:
            continue
        # A dropped front hem, rounded woven panel and a short return at
        # the waist. Spread the belt and buckle with the same cross section.
        front = min(1., x / 14.)
        profile = math.exp(-((z - 85) / 22) ** 2)
        taper = max(0., 1 - (y / 24) ** 2)
        if cord:
            # Lay the pendant against the slope between the two upper rings.
            vertex.co.x += max(0., 6.85 - .42 * (z - 105)) * front * taper
        else:
            vertex.co.x += 18 * profile * front * taper
            vertex.co.z -= 3 * front * taper * max(0, min(1, (77-z)/10))
    mesh.data.update()


if __name__ == "__main__":
    for name in ('Mara', 'MaraWinter'):
        bpy.ops.wm.open_mainfile(filepath=str(cast / (name + '.blend')), load_ui=False)
        for suffix in ('', 'Cord'):
            obj = bpy.data.objects[name + suffix]
            obj.name = name + 'Late' + suffix
            obj.data.name = obj.name
            fit(obj, bool(suffix))
        bpy.ops.wm.save_as_mainfile(filepath=str(dest / (name + 'Late.blend')), copy=True, compress=True)
