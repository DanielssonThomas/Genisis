"""Read-only Brace fit check in the reopened Workshop.blend (Blender 5.3.1).

Use -- --controls for known adverse inputs. No scene edits or regeneration.
Coordinates are assembly cm. Both Brace and Frame receive the same floor
transform, including the 46 cm lift on Piles. Test before that rigid transform.
"""
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree


def members(name):
    """Workshop.beam writes one disconnected closed loft per timber or tie."""
    obj = bpy.context.scene.objects[name]
    mesh = obj.data
    points = [obj.matrix_world @ v.co for v in mesh.vertices]
    adjacent = [[] for _ in points]
    for edge in mesh.edges:
        a, b = edge.vertices
        adjacent[a].append(b)
        adjacent[b].append(a)
    faces = [[] for _ in points]
    for face in mesh.polygons:
        faces[face.vertices[0]].append(tuple(face.vertices))
    seen = set()
    for start in range(len(points)):
        if start in seen:
            continue
        pending = [start]
        indices, polygons = [], []
        while pending:
            i = pending.pop()
            if i in seen:
                continue
            seen.add(i)
            indices.append(i)
            polygons.extend(faces[i])
            pending.extend(adjacent[i])
        yield points, indices, polygons


def caps(member):
    points, _, polygons = member
    ends = [[points[i] for i in face] for face in polygons if len(face) > 4]
    if len(ends) != 2:
        raise ValueError('Expected two Workshop beam caps')
    return sorted(ends, key=lambda end: center(end).z)


def center(points):
    return sum(points, Vector((0, 0, 0))) / len(points)


def timber(frame, anchor):
    # Identify the intended structural member by an interior point on its axis.
    # Do not let wall cladding, a trim band or an adjacent peg mask a gap.
    matches = []
    for part in frame:
        a, b = map(center, caps(part))
        axis = b - a
        t = (Vector(anchor) - a).dot(axis) / axis.length_squared
        if 0 < t < 1 and (a + t * axis - Vector(anchor)).length < 1:
            matches.append(part)
    if len(matches) != 1:
        raise ValueError(f'Ambiguous frame member at {anchor}: {len(matches)}')
    return matches[0]


def surface(member):
    points, _, polygons = member
    return BVHTree.FromPolygons(points, polygons)


def separation(end, target):
    # Outward-facing closed loft. Negative samples are inside the timber.
    # Sample the cap center and perimeter, not the whole member's bounding box.
    def signed(p):
        near, normal, _, distance = target.find_nearest(p)
        return distance if (p - near).dot(normal) >= 0 else -distance
    return min(map(signed, [center(end), *end]))


def margins(points, side, jamb, deck):
    return min(side * p.y for p in points) - jamb, min(p.z for p in points) - deck


def controls(post, jamb, deck):
    # Use the actual post surface and shift a small contact patch outside it.
    patch = [Vector((-99, 126 + y, 65 + z)) for y in (-1, 1) for z in (-1, 1)]
    detached = [p + Vector((-40, 0, 0)) for p in patch]
    if not separation(patch, post) < 0 < separation(detached, post):
        raise RuntimeError('Post contact control failed')
    for side in (-1, 1):
        for dy, dz in ((1, 1), (-1, 1), (1, -1)):
            point = Vector((-99, side * (jamb + dy), deck + dz))
            door, floor = margins([point], side, jamb, deck)
            if (door < 0, floor < 0) != (dy < 0, dz < 0):
                raise RuntimeError('Clearance control failed')
    print('Brace controls passed: seated, detached, clear, doorway and floor')


def measure():
    if bpy.app.version != (5, 3, 1) or abs(bpy.context.scene.unit_settings.scale_length - .01) > 1e-6:
        raise RuntimeError('Expected Blender 5.3.1 and centimetres')
    frames = {name: list(members(name + 'Frame')) for name in ('Croft', 'Lodge', 'Stilt', 'Bough')}
    boards = bpy.context.scene.objects['Boards']
    deck = max((boards.matrix_world @ v.co).z for v in boards.data.vertices)
    brace = list(members('Brace'))
    errors = []
    for side in (1, -1):
        # Preserve the gabled kit's clear opening even on the open-front Bough.
        points, indices, _ = timber(frames['Croft'], (-99, side * 54, 80))
        jamb = min(side * points[i].y for i in indices)
        if '--controls' in sys.argv:
            controls(surface(timber(frames['Croft'], (-99, 126, 65))), jamb, deck)
            return
        parts = [part for part in brace if side * center([part[0][i] for i in part[1]]).y >= 0]
        points = [verts[i] for verts, indices, _ in parts for i in indices]
        door, floor = margins(points, side, jamb, deck)
        if door < 0 or floor < 0:
            errors.append(f'{side:+} clearance')
        # The diagonal is the tall member, independent of peg or wrap count.
        lower, upper = caps(max(parts, key=lambda part: max(part[0][i].z for i in part[1])
                               - min(part[0][i].z for i in part[1])))
        print(f'side={side:+} cm door margin={door:.3f} floor margin={floor:.3f}',
              'caps', center(lower), center(upper))
        for name, frame in frames.items():
            bough = name == 'Bough'
            x = -98 if bough else -99
            post = surface(timber(frame, (x, side * 126, 65)))
            header = surface(timber(frame, (x, 30, 207 if bough else 199)))
            targets = [header]
            if not bough:
                targets.append(surface(timber(frame, (x, side * 54, 80))))
            low = separation(lower, post)
            high = min(separation(upper, target) for target in targets)
            print(f'{name} side={side:+} cm signed cap samples bottom={low:.3f} top={high:.3f}')
            if low > 0 or high > 0:
                errors.append(f'{name} {side:+} detached cap')
    if errors:
        raise RuntimeError('Brace fit: ' + ', '.join(errors))


measure()
