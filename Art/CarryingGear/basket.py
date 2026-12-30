"""Original static back basket and opaque load. Centimetres, origin at mouth."""
from math import cos, sin
from mathutils import Vector
from forms import Mesh, linear


def shell():
    mesh = Mesh()
    # Traverse the exterior, roll over the bound lip, descend the hollow interior.
    rings = [(-24, 7, 12, '583624'), (-23, 8, 13, '8D5130'),
             (-21, 8.3, 13.4, '996235')]
    for course in range(6):
        z = -21 + course * 3
        x, y = 8.3 + .4 * course, 13.4 + .8 * course
        rings.extend([(z + .6, x + .24, y + .34, 'D79C54'),
                      (z + 2.4, x + .46, y + .86, 'EDBE72'),
                      (z + 3, x + .4, y + .8, 'A96839')])
    rings.extend([(-2.8, 11.6, 18.9, '613927'), (-1, 11.8, 19.2, '79452B'),
                  (0, 11.1, 18.6, 'DA9D58'), (0, 9.7, 17.1, 'AB703D'),
                  (-1, 9.2, 16.7, '5A3527'), (-4, 9.1, 16.6, '67412C'),
                  (-21, 6.7, 11.6, '432820'), (-22, 6, 11, '37211A')])

    def weave(point, angle, row):
        # Stagger the light across broad courses without individual strand meshes.
        gain = 1
        if 3 <= row < 21:
            gain += .12 * cos(12 * angle) * (-1) ** ((row - 3) // 3)
        return linear(rings[row][3], gain)

    mesh.loft(rings, 48, weave,
              lambda r, a: Vector((r[1] * cos(a), r[2] * sin(a), r[0])))
    # Leave the face and shoulders clear. Two leather loops return to the belt.
    start = len(mesh.pts)
    for side in (-1, 1):
        mesh.tube([(8.9, side * 8, -2, 1.6), (14, side * 9, 2, 1.9),
                   (20, side * 9, 4, 2.1), (20, side * 7, -18, 2),
                   (16, side * 6, -21, 1.8), (6.6, side * 6, -21, 1.6)],
                  '69412A', n=10, flat=.52)
    obj = mesh.finish('Basket')
    # Mark deliberate anchor contact separately for the fit inspection.
    obj.vertex_groups.new(name='Bindings').add(list(range(start, len(mesh.pts))), 1, 'REPLACE')
    return obj


def load():
    mesh = Mesh()
    # A gathered, faded blue lining. The russet cinch clears the lip only in excess.
    rings = [(-9, 4.5, 9, '243F47'), (-6, 6, 12, '345F68'),
             (-2, 7.25, 13.5, '60999D'), (0, 7.4, 13.8, '80B6AF'),
             (.6, 7, 13.9, '763624'), (2, 6.8, 13.7, 'BA5734'),
             (2.4, 6.9, 13.9, 'D48649'), (3, 7.3, 14, '79B0AC'),
             (6, 6.6, 12.2, '93C8BB'), (8, 5, 8.8, 'A7D3BF'),
             (9, 2.4, 4.7, '7AB4AD'), (10, 1.5, 2.6, '66948F')]

    def fold(row, angle):
        z, x, y, _ = row
        gather = 1 + .045 * sin(7 * angle + z * .07)
        return Vector((x * cos(angle) * gather - .07 * max(z, 0),
                       y * sin(angle) * gather, z))

    mesh.loft(rings, 32, lambda p, a, j: rings[j][3], fold)
    return mesh.finish('Load')
