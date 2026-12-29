"""Additional keys on the shared Lakeside rig, in centimetres and rest axes."""
from math import sin, cos, pi, tau
from pathlib import Path
import sys

art = Path(__file__).resolve().parents[3] / 'Art'
sys.path[:0] = [str(art / 'Motion'), str(art / 'Lakeside')]
from gestures import idle, pulse
from hands import arm
from strides import legs


def mourn(t):
    # The chin lowers first. Draw the right hand in and slowly let it fall.
    bow = pulse(t, .01, .28, .63, .99)
    hand = pulse(t, .11, .38, .57, .88)
    p = idle(t)
    p['Chest'] = (-3 * bow, 7 + 7 * bow, -4 * bow)
    p['Head'] = (-7 * hand, 12 + 13 * bow, 6 * hand)
    arm(p, -1, 4 + 39 * hand, 12 + 84 * hand, 6 + 4 * hand, 51 * hand, 20 * hand)
    arm(p, 1, 4 + 7 * bow, 10 + 12 * bow, 5)
    return p


def limp(t):
    # Short stance on the sore right side. Keep the planted ankle moving
    # backwards at 84 cm/cycle on either side despite the uneven timing.
    load = .5 - .5 * cos(tau * (t - .05))
    down = 6 + 3.8 * load
    pose = {'Hips': (0, 0, 0, 0, 1 + 2.4 * cos(tau * t), -down),
            'Chest': (3 + 7 * load, 7 + 5 * load, 4 * cos(tau * t)),
            'Head': (-4 * load, 4 - 3 * load, -2 * cos(tau * t))}
    for side, label, start, stance in ((1, 'L', 0., .58), (-1, 'R', .58, .42)):
        u = (t - start) % 1
        airborne = max(0, (u - stance) / (1 - stance))
        x = 84 * (stance * .5 - u if not airborne else -stance * .5 * cos(pi * airborne))
        legs(pose, label, x, 61 - down - (5 if side < 0 else 8) * sin(pi * airborne)**2)
        arm(pose, side, -side * 10 * cos(tau * t), 18 if side > 0 else 32, 7)
    return pose


clips = [('Mourn', 120, mourn), ('Limp', 42, limp)]
