"""Editable age and garment keys on copies of the six approved bodies."""
from pathlib import Path
import sys
import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from Fit import cast, dest, fit

sources = ('Mara', 'MaraWinter', 'Linn', 'Finn', 'FinnWinter', 'Birch')


def child(obj, male):
    # Use rigid head islands. Keep the neck seam under the chin. Reduce the
    # beard and moustache into the face before the head reaches child size.
    key = obj.shape_key_add(name='Youth', from_mix=False)
    hair = set()
    if male:
        paint = obj.data.color_attributes['Paint'].data
        for loop in obj.data.loops:
            rgb = bytes(round(c * 255) for c in paint[loop.index].color_srgb[:3]).hex()
            if rgb in ('563825', '63422d'):
                hair.add(loop.vertex_index)
        assert len(hair) == 528 + 2 * 160, (obj.name, len(hair))
    for v in obj.data.vertices:
        if not any(obj.vertex_groups[g.group].name == 'Head' and g.weight > .99 for g in v.groups):
            continue
        p = v.co.copy()
        if v.index in hair:
            p = Vector((0, 0, 144)) + (p - Vector((0, 0, 144))) * .24
        pivot = Vector((0, 0, 134))
        key.data[v.index].co = pivot + (p - pivot) * 1.23


def garment(obj, cord):
    # Reuse the pilot's exact displacement. The base geometry remains neutral.
    points = np.empty(len(obj.data.vertices) * 3, np.float32)
    obj.data.vertices.foreach_get('co', points)
    fit(obj, cord)
    fitted = np.empty_like(points)
    obj.data.vertices.foreach_get('co', fitted)
    obj.data.vertices.foreach_set('co', points)
    key = obj.shape_key_add(name='Panel', from_mix=False)
    key.data.foreach_set('co', fitted)
    obj.data.update()


def variant(name):
    bpy.ops.wm.open_mainfile(filepath=str(cast / (name + '.blend')), load_ui=False)
    female = name in ('Mara', 'MaraWinter', 'Linn')
    for suffix in ('', 'Cord') if female else ('',):
        obj = bpy.data.objects[name + suffix]
        assert not obj.data.shape_keys
        obj.name = name + 'Growth' + suffix
        obj.data.name = obj.name
        obj.shape_key_add(name='Basis')
        if not suffix:
            child(obj, not female)
        if female:
            garment(obj, bool(suffix))
        # Blender 5.3 initializes newly added relative keys at full strength.
        for key in obj.data.shape_keys.key_blocks:
            key.value = 0
    if name == 'Mara':
        from Performance import clips
        from forms import clip
        for action, frames, pose in clips:
            clip(bpy.data.objects['Armature'], action, frames, pose)
    bpy.ops.wm.save_as_mainfile(filepath=str(dest / (name + 'Growth.blend')), copy=True, compress=True)


if __name__ == '__main__':
    for source in sources:
        variant(source)
