"""Original soft pack. Same mouth, rig space and separate lining as the basket."""
from math import copysign, cos, sin
from mathutils import Vector
from forms import Mesh, linear


def section(row, angle):
    # Rounded rectangular cross-section leaves room for the shared oval load.
    z, centre, x, y, _ = row
    c, s = cos(angle), sin(angle)
    return Vector((centre + x * copysign(abs(c) ** .68, c),
                   y * copysign(abs(s) ** .68, s), z))


def shell():
    mesh = Mesh()
    # Indigo cloth, russet sole, rolled edge and dark lining. Ease the heel
    # away from the hips where a rigid chest attachment can't follow the belt.
    bag = [(-34, -3, 6, 12, '452D27'), (-33, -3, 8, 15, '79432C'),
           (-30, -2.5, 9.5, 17, 'A66941'), (-29, -2.5, 9.6, 17, '483732'),
           (-28, -2.5, 9.6, 17, '3F506E'), (-22, -2, 10.7, 18, '52698A'),
           (-12, -1.5, 11, 17.6, '667FA0'), (-6, -1, 11, 17.8, '566C8C'),
           (-3, -.7, 10.9, 17.5, '384760'), (-2, -.7, 11.2, 18, '9B5D37'),
           (0, -.7, 11, 17.9, 'CB8952'), (0, -.5, 9.8, 16.4, '75402E'),
           (-2, -.5, 9.6, 16.3, '343042'), (-18, -1, 9, 16, '252437'),
           (-30, -2, 7, 14, '1F1E2A')]
    mesh.loft(bag, 40, lambda p, a, i: linear(bag[i][4], 1 + .055 * cos(6 * a)), section)

    # Fold the flap out over the back panel so the mouth stays open at every fill.
    flap = [(-15, -12.5, .65, 8, '583228'), (-14, -12.5, 1.15, 13, 'D9A561'),
            (-13, -12.5, 1.25, 14, '855139'), (-11, -12.4, 1.5, 15, 'A8603D'),
            (-5, -12, 1.65, 15, 'BD7950'), (-2, -11.5, 1.8, 14, 'D99560'),
            (.7, -11, 1, 12, 'BA724B')]
    mesh.loft(flap, 32, lambda p, a, i: flap[i][4], section)
    for side in (-1, 1):
        y = side * 8
        mesh.tube([(-11, y, -4, 1.1), (-14, y, -6, 1.35),
                   (-14.2, y, -13, 1.35), (-13.6, y, -17, 1.2),
                   (-11.6, y, -19, 1.1)], '563128', n=10, flat=.6)

    start = len(mesh.pts)
    for side in (-1, 1):
        mesh.tube([(9, side * 8, -2, 1.6), (14, side * 9, 2, 1.9),
                   (20, side * 9, 4, 2.1), (20, side * 7, -18, 2),
                   (16, side * 6, -21, 1.8), (8, side * 6, -21, 1.6)],
                  '69412A', n=10, flat=.52)
    obj = mesh.finish('Pack')
    obj.vertex_groups.new(name='Bindings').add(list(range(start, len(mesh.pts))), 1, 'REPLACE')
    return obj
