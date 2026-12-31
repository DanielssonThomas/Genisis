"""An arcing ringed palm and a suckering banana with torn paddle leaves."""
from math import sin, cos, pi, tau
from random import Random

from forms import Mesh, linear
from leaves import blade, radial
from trees import UP, foot


def palm():
    body,crop,stump = Mesh(),Mesh(),Mesh()
    rng = Random(541)
    bark = '996d47'
    foot(body,21,bark)
    foot(stump,21,bark,True)

    def trunk(t):
        return radial(.4,85*t*t*(3-2*t),30+t*499)
    # Alternating growth scars wrap the leaning stem, below a cuff of old petioles.
    def scar(row,a):
        t,r = row
        return trunk(t)+radial(a,r*(1+.036*sin(5*a)),1.6*sin(3*a+6*t))
    def fiber(p,a,j):
        return linear(bark,[.83,.98,1.26,.68][j%4]+.08*cos(4*a))
    rows = []
    for i in range(24):
        r = 14+6*(1-i/24)**4+3*(i/24)**6
        rows.extend([((i+f)/24,r*s) for f,s in [(0,1.02),(.68,1),(.89,1.08),(.98,1.05)]])
    body.loft(rows,16,fiber,scar)
    heart = trunk(1)
    for i in range(16):
        a = i*2.4
        p = heart-UP*(i*1.94)
        body.tube([(*p,13),(*p+radial(a,22,10),11),(*p+radial(a,29,25),5)],
                  '876039' if i%2 else 'b4833f',7,2,.61)

    for i in range(18):
        t = i/17
        a = i*2.4+rng.uniform(-.13,.13)
        length = (315-186*t**3)*rng.uniform(.91,1.04)
        uplift = 196+160*t
        sag = 238-110*t*t
        def spine(u):
            return heart+radial(a+.12*u,length*u,16*t+uplift*u-sag*u*u)
        body.tube([(*spine(j/12),6.2-.46*j) for j in range(13)],
                  '859938' if i<9 else 'acb947',7,1,.75)
        # Compound leaves follow the rib down. Stagger each half and fan
        # forward near the tips to preserve a feathery edge in silhouette.
        for j in range(18):
            for side in (-1,1):
                u = .12+j*.047+.012*side
                size = (.3+.7*sin(u*pi)**.65)*rng.uniform(.86,1.14)*(1-.32*t)
                color = ['407436','558733','719936','8bae3a','acc349'][min(4,i//4+(j%4==0))]
                angle = a+side*(1.34-.82*u)
                slope = (uplift-2*u*sag)/length
                blade(body,spine(u),angle,69*size,12*size,19+28*slope*size,55*size,color)

    for i in range(3):
        a = i*tau/3+.36
        base = heart+radial(a,36,-35)
        crop.tube([(*heart,5),(*base,4)],'987127',6,2)
        for k in (-1,0,1):
            angle = a+k*.63
            p = heart+radial(angle,61,-71-(k==0)*27)
            crop.tube([(*base,3.8),(*p+UP*10,3)],'a97e28',6,2)
            def husk(row,b):
                z,w = row
                return p+radial(b,w*(1.16+.08*cos(3*b)),z)+radial(angle,-.23*z)
            body_color = 'f7b347' if k else 'd49336'
            crop.loft([(-19,4),(-15,10),(-5,15),(7,14),(15,8),(18,3)],12,
                      lambda q,b,j: linear(body_color,.61+.12*j+.11*cos(3*b)),husk)
    return body,crop,stump


def paddle(m,rng,p,a,span,rise,drop,width,color):
    def spine(t):
        return p+radial(a+.09*t,span*t,rise*t-drop*t*t)
    m.tube([(*spine(j/10),4.6-.41*j) for j in range(11)],'afbe4a',7,1,.83)
    for side in (-1,1):
        previous = None
        split = rng.sample(range(6,23),rng.randint(2,4))
        for j in range(26):
            t = j/25
            u = .215+.785*t
            breadth = (.04+.96*sin(t*pi)**.51)*width
            tear = rng.uniform(.31,.65) if j in split else 1
            row = []
            for v in (0,.42,1):
                k = v*tear
                q = spine(u)+radial(a+pi/2,side*k*breadth)
                q += radial(a,k*breadth*.47,k*(7+5*cos(24*t+side))-k*k*breadth*.52)
                gain = .69+.26*t+.075*(j%2)+.18*(v==0)+.07*side
                row.append(m.point(q,linear(color,gain),(.4*v,t)))
            if previous:
                for k in range(2):
                    quad = (previous[k],row[k],row[k+1],previous[k+1])
                    m.faces.append(quad if side>0 else quad[::-1])
            previous = row


def banana():
    m,crop = Mesh(),Mesh()
    rng = Random(173)
    # Overlapping sheaths make a soft pseudostem. No wood or stump.
    def stem(t):
        return radial(2,15*t*t,t*248)
    def strips(p,a,j):
        c = 'b18a49' if j<3 else '859338' if sin(a*5)<0 else 'acc34b'
        return linear(c,.83+.17*cos(a*7+j*.16))
    m.tube([(*stem(i/12),21-i*.78) for i in range(-4,13)],strips,24,1)
    for i in range(10):
        a = i*2.4
        t = rng.uniform(.21,.76)
        p = stem(t)+radial(a,20-t*10)
        m.tube([(*stem(-.18)+radial(a-.23,18),8),(*p,6),
                (*p+radial(a,5,14),4),(*p+radial(a,14,-10),.3)],
               '9d783d' if i%2 else 'bbc353',8,2,.36)
    for i in range(13):
        t = i/12
        a = i*2.4
        paddle(m,rng,stem(.81+.19*t),a,rng.uniform(186,221)-139*t**4,
               207+121*t,254-145*t*t,38+rng.uniform(-3,4),
               ['437f38','5b9731','74ad35','92bb34'][i//4])
    # Tender unfurling centre and a smaller offset shoot at the root.
    blade(m,stem(.97),1.2,21,17,181,9,'b6cf48')
    for j in range(6):
        base = radial(.32,33,-7)
        blade(m,base,j*2.4,87-j*10,12+j,155,124-j*17,'88b636' if j%2 else '65a139')

    # A bent rachis carries four hands. Fingers curve skyward from the
    # centre, with a dark blossom scar and a pendulous heart at the end.
    p = stem(.91)
    top = p+radial(.95,77,-25)
    m.tube([(*p,6),(*p+radial(.95,54,21),5),(*top,4)],'839d2f',9,4)
    crop.tube([(*top,4),(*top-UP*78,2)],'98aa37',8,1)
    for k in range(4):
        for j in range(9):
            a = tau*j/9+.31*k
            base = top-UP*(k*14+6)
            span = 1-k*.058
            def finger(d,z,r):
                return (*base+radial(a,d*span,z+rng.uniform(-.6,.6)),r)
            crop.tube([finger(1,-2,1.5),finger(10,-6,3),finger(21,-2,4.7),
                       finger(28,6,4.1),finger(31,13,2.4),finger(31,15,1.8)],
                      lambda q,b,i: '674121' if i>=9 else linear('ffd52a',.91+.1*sin(b)),7,2)
    crop.tube([(*top-UP*71,4),(*top-UP*79,8),(*top-UP*96,.6)],'a63347',10,3)
    return m,crop
