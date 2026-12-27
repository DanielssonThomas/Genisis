"""Swept hairlines, soft facial planes and an integrated neck and jaw."""
from forms import *

def face(m,f,skin):
    clay=Mesh()
    clay.body([(116,0,0,12,16),(123,0,0,10.6,11.7),(130,0,0,9.3,9.6),
               (137,0,0,12,12),(145,-2,0,13,14)],skin)
    clay.body([(129,5,0,6,6),(132,4,0,12,13),(138,2,0,18,18),(146,0,0,22,22),
            (158,-1,0,23,23.5),(169,-2,0,20,20),(178,-3,0,10,12),(180,-3,0,2,3)],skin,48)
    for s in (-1,1):
        clay.oval((0,21*s,145.5),(4.5,4.7,5.6),skin,(12*s,0,0))
    clay.oval((21.65,0,145.6),(2.8 if f else 4.1,2.7 if f else 3.9,2.6 if f else 3.45),skin)
    def blush(p,n):
        cheek=exp(-((abs(p.y)-12)**2+(p.z-145)**2)/35)*max(0,n.x)
        c=linear(skin,.82+.18*min(1,max(0,(p.z-128)/14))+.07*n.z)
        return (c[0]*(1+.17*cheek),c[1]*(1-.2*cheek),c[2],1.)
    m.bone=lambda p:blend('Chest','Neck',(p.z-121)/8) if p.z<129 else blend('Neck','Head',(p.z-129)/10)
    m.zone=.5
    m.sculpt(clay,.77,blush,.19,5)
    m.zone=1.
    m.bone='Head'
    m.eyes=set()
    for s in (-1,1):
        m.oval((3.72,22.9*s,145.5),(1.2,1.9,2.8),'884632' if f else 'C17848')
        start=len(m.pts)
        m.oval((20.6,s*8.6,149.7),(1.38,1.97,2.5),'160F12',(0,-8,s*22))
        m.oval((21.86,s*8.6-.42,150.6),(.4,.51,.5),'FFE6C5',n=10)
        m.eyes.update(range(start,len(m.pts)))
        m.tube([(21.8,4*s,156.3 if f else 154.6,.47),(20.3,9*s,157.5 if f else 155.7,1 if f else 1.64),
                (17,14.2*s,156.2 if f else 157.7,.18)],'33201C',12)
    if f:
        m.tube([(20.52,-4,141.56,.086),(21.22,0,140.6,.36),(20.52,4,141.56,.086)],'5D3024')
    else:
        beard(m)
    m.zone=.75
    hair(m,f)
    m.zone=1.

def beard(m):
    # A jaw wrap with a rolled edge under the lip. Each cross-section travels
    # from the ear down to the chin and back up, with no hair across the nape.
    def jaw(t,a):
        q=t*1.63
        c=cos(q)
        side=abs(t)
        bottom=126.6+7.7*side**2+9*side**6
        top=138.4+2.3*side+5.4*side**3+7*side**9
        v=.5+.5*sin(a)
        z=bottom+(top-bottom)*v
        radius=17.6+4.62*v+(.19+2.68*cos(a))*(1-side**10)
        radius-=1.6*(1-v)*side+(1-v)**3*(5.2-3.1*side)+1.4*side**8
        return V((2.05+radius*c,-(radius+.65)*sin(q),z))
    m.loft([i/48 for i in range(-48,49)],32,
           lambda p,a,j:linear('503423',.8+.12*sin(a)+.045*cos(j*1.6+p.z*.42)),jaw)
    def lip(t,a):
        h=(1-t*t)**.72
        return V((22.52-6.84*t*t+(.28+3.41*h)*cos(a),-t*15.3,
                  142.05-6.82*t*t-1.05*exp(-49*t*t)+(.19+3.13*h)*sin(a)))
    m.loft([i/30 for i in range(-30,31)],28,
           lambda p,a,j:linear('64442C',.98+.06*cos(a*6+j*.11)),lip)
    m.tube([(22,-5,138,.12),(23.1,0,138.6,.41),(22,5,138,.12)],'291C19')

def sweep(m):
    # Rebuild the first design's swept planes as a single sculpt. The buried
    # lower ring returns inside the skull to round the exposed hairline.
    clay=Mesh()
    def cap(t,a):
        b=(.27-.88*(1-cos(a))+.07*sin(3*a))*(1-t)+1.568*t
        r=(1+.018*sin(11*a+2*b))*cos(b)*(1-.18*exp(-52*t))
        return V((-2+26.5*r*cos(a),27*r*sin(a),155+28*sin(b)))
    clay.loft([0,.012]+[i/36 for i in range(1,37)],88,'AE672B',cap)
    for s in (-1,1):
        for j in range(3):
            clay.tube([(13-j*4,6,166+j*4,4.35),(19.48-j*4,11*s,165+j*4,5.27),
                    (11-j*4,(21-.32*j)*s,158+j*5,6.5),(-5,(22-.29*j)*s,153+j*5,6.08),
                    (-19,14*s,151+j*4,5),(-24,0,152+j*4,2)],'AE672B',24,6)
    # Turn the part into the crown where the two sweeps meet.
    clay.tube([(9,7,175,3.8),(15,6,171,5.9),(19,3,167.3,5.88),
               (20.2,-2.8,165.1,5.03),(17,-9,162.6,4.27)],'AE672B',24,6)
    def paint(p,n):
        flow=.93*(p.z-.42*p.x)+.54*p.y/10
        return linear('C88032',.88+.187*n.z+.074*cos(flow)+.042*sin(flow*2.7))
    m.sculpt(clay,.59,paint,.23,10)

def hair(m,f):
    if not f: return sweep(m)
    # A continuous swept scalp. The part skews into the crown as the locks turn.
    def cap(t,a):
        part=.39 if f else -.4
        front=max(cos(a),0)
        edge=.22-(1-cos(a))*.63+.16*front**3-.056*exp(-42*(1-cos(a-part)))
        edge-=.14*sin(a)*front**2
        b=edge+(1.568-edge)*t
        flow=a-part+.45*t-.18*t*t
        crest=cos(9*flow+3.7*b)
        furrow=exp(-36*(1-cos(flow)))
        depth=(1-t*t)*(.79*crest-.13*cos(18*flow+7.4*b)-.97*furrow)
        scale=1-.16*exp(-60*t)
        r=(26.1+depth)*cos(b)*scale
        return V((-2+r*cos(a),1.04*r*sin(a),154.4+(29.6+depth)*sin(b)+2.4*t))
    col='3F292B' if f else 'AE672B'
    def pigment(p,a,j):
        return linear(col,.66+.37*sin(min(j,18)*.087)+.09*cos(9*a+j*.24)+.036*sin(a*35+j*.59))
    m.loft([0,.009,.023]+[i/39 for i in range(2,40)],112,pigment,cap)
    # Broad swept masses, shaped from the side part toward each ear.
    for side in (-1,1):
        def lock(t,a):
            q=(.32 if f else -.40)*(1-t)+side*2.35*t
            swell=sin(pi*t)**.52
            h=166.5+5.6*sin(pi*t)-17.1*t+side*.58*sin(pi*t)
            w=(1.68+5.52*swell)*(1+.053*cos(a*5+4*t))
            r=20.18+1.54*t+w*cos(a)-1.3*t*t
            return V((-1+r*cos(q),r*sin(q),h-side*w*1.35*sin(a)))
        m.loft([i/38 for i in range(39)],40,
            lambda p,a,j:linear('472D2C' if f else 'C47B32',.91+.12*cos(5*a+j*.105)+.08*sin(a)+.06*cos(11*a-j*.1)),lock)
    if f:
        m.oval((-17,0,177),(11,12.4,8),'935329')
        def bun(b,a):
            d=(1+.044*cos(a*7+3.8*b))*cos(b)
            return V((-20+13.5*d*cos(a),14*d*sin(a),184+12*sin(b)-2*d*sin(a)))
        m.loft([i*1.569/15 for i in range(-15,16)],56,
               lambda p,a,j:linear('40292A',.95+.13*cos(a*7+j*.39)),bun)
