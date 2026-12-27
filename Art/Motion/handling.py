"""Hand-built poses in rest axes. No root motion or changes to the accepted bind."""
from gestures import idle, pulse, ease
from hands import arm
from strides import legs


def lift(t):
    p = idle(t)
    bend = pulse(t, 0, .43, .52, .97)
    take = ease(.51, .95, t)
    p['Hips'] = (0, 0, 0, -6*bend, 0, -32*bend)
    p['Chest'] = (0, 58*bend-2*take, 0)
    p['Head'] = (0, -19*bend, 0)
    for side, k in [(-1, 'R'), (1, 'L')]:
        legs(p, k, 6*bend, 61-32*bend)
        arm(p, side, 63*bend+23*take, 10+4*bend+53*take,
            4-2*take, 15*bend+22*take, 55*take)
    return p


def drive(t):
    p = idle(t)
    ready = pulse(t, .02, .26, .3, .48)
    hit = pulse(t, .31, .49, .55, .81)
    p['Chest'] = (0, 4-5*ready+9*hit, 4*ready-3*hit)
    p['Head'] = (0, 8-7*hit, 0)
    arm(p, -1, 32+13*ready+26*hit, 49+34*ready-21*hit, 5, 6)
    arm(p, 1, 19+6*hit, 32+4*ready, 6, 18)
    return p


def swing(t, low):
    p = idle(t)
    wind = pulse(t, 0, .28, .32, .5)
    impact = pulse(t, .3, .49, .55, .91)
    settle = pulse(t, .5, .61, .65, .91)
    # Break stone in a lower plane. Keep the elbow soft at the trunk.
    p['Chest'] = (0, 7-6*wind+(36 if low else 12)*impact,
                  12*wind-5*impact)
    p['Head'] = (0, (14 if low else 8)-12*impact, -5*wind)
    arm(p, -1, 38+26*wind+(13 if low else 29)*impact-8*settle,
        49+18*wind-28*impact, 6, 9)
    arm(p, 1, 18+12*impact, 23+17*wind, 6+5*impact, 9)
    return p


library = [('LiftStock', 42, lift), ('Drive', 36, drive),
           ('Fell', 42, lambda t: swing(t, False)), ('Quarry', 42, lambda t: swing(t, True))]
