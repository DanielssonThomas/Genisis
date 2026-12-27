"""M3.1 one-shot arm masks. Local angles use the original rest axes in degrees."""
from gestures import idle, pulse
from hands import arm


def refuse(t):
    p = idle(t)
    gather = pulse(t, .02, .19, .23, .43)
    stop = pulse(t, .14, .34, .58, .92)
    turn = pulse(t, .22, .39, .56, .84)
    arm(p, 1, 13*gather + 48*stop, 9 + 38*gather + 46*stop,
        4 + 11*stop, 12*gather, -43*turn)
    return p


def question(t):
    p = idle(t)
    # The second palm arrives after the question and drops away first.
    for side, w in [(-1, pulse(t, .06, .33, .61, .97)),
                    (1, pulse(t, .22, .46, .56, .82))]:
        arm(p, side, (34-8*side)*w, 10+57*w, 4+(24+5*side)*w,
            7*w, 58*w)
    return p


def reassure(t):
    p = idle(t)
    near = pulse(t, .04, .29, .41, .83)
    reach = pulse(t, .27, .49, .62, .96)
    arm(p, -1, 21*near+23*reach, 11+54*near+8*reach, 4+7*near,
        29*near, 38*reach)
    return p


library = [('Refuse', 48, refuse), ('Question', 48, question), ('Reassure', 48, reassure)]
