"""Fitted leather loops for both carrier shells. All stations in chest rest cm."""
from math import copysign, cos, sin
from forms import Mesh, V, smooth


def loop(mesh, d, side, pack):
    # Centreline and outward face normal. The strap rolls from shoulder to
    # breast, narrowing into a flat return above the belt, below the sleeve.
    back = -30-d
    stations = [
        ((back+9, 8, 114), (-.6, .2, .8), 1.65),
        ((-16-d, 10+d*.4, 119.55), (-.6, .2, .8), 1.9),
        ((-10.65-d*.45, 13+d*.55, 124.62), (-.45, .22, .9), 2.2),
        ((-5, 15+d*.6, 126.26), (-.15, .16, 1), 2.3),
        ((0, 15.7+d*.65, 126.6), (0, .13, 1), 2.3),
        ((5, 15+d*.6, 126.26), (.23, .25, 1), 2.3),
        ((10.1+d*.5, 14+d*.45, 125.02), (.7, .45, .7), 2.3),
        ((14.55+d*.94, 13+d*.3, 119.2), (.82, .49, .4), 2.2),
        ((16.8+d, 12.5+d*.28, 112), (.85, .52, .1), 2.15),
        ((15.7+d, 12.6+d*.32, 107), (.85, .53, 0), 2),
        ((12.5+d*.94, 13.8+d*.5, 102), (.77, .59, 0), 1.9),
        ((9+d*.63, 16.4+d*.8, 99), (.5, .82, 0), 1.6),
        ((5+d*.35, 18.16+d*.89, 97.4), (.33, 1, 0), 1.25),
        ((0, 19.12+d*.944, 96.85), (0, 1, 0), .88),
        ((-6-d*.43, 18.2+d*.88, 97), (-.3, 1, 0), 1.25),
        ((-13-d, 15+d*.71, 96.5), (-.45, 1, 0), 1.5),
        ((back+11, 10, 95.6), (-.55, .8, 0), 1.7),
        ((back+(8 if pack else 6.6), 6, 95), (-.55, .8, 0), 1.7)]
    route = list(smooth([(*p, width) for p, _, width in stations]))
    normals = list(smooth([n for _, n, _ in stations]))
    mirror = V((1, side, 1))
    rings = []
    for i, (row, outward) in enumerate(zip(route, normals)):
        tangent = (route[min(i+1, len(route)-1)].xyz - route[max(0, i-1)].xyz)*mirror
        across = (outward*mirror).cross(tangent).normalized()
        normal = tangent.cross(across).normalized()
        thickness = min(.55, .13 + .045*abs(row.z-97))
        rings.append((row.xyz*mirror - V((back, 0, 116)), row.w*across, thickness*normal))

    def section(ring, angle):
        centre, width, height = ring
        def rounded(v):
            return copysign(abs(v)**.53, v)
        return centre + width*rounded(cos(angle)) + height*rounded(sin(angle))

    def leather(p, angle, i):
        return 'BF8150' if abs(cos(angle)) > .95 else '81472C' if sin(angle) > 0 else '553026'

    mesh.loft(rings, 12, leather, section)
