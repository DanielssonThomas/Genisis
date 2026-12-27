"""Curved, ridged blades. All leaf silhouettes are geometry."""
from forms import *
import random
rng=random.Random(731)
rand=rng.uniform
def radial(a,r,z=0): return V((cos(a)*r,sin(a)*r,z))

def blade(m,p,a,length,width,rise,fall,color,oak=False):
    axis=radial(a,1); side=radial(a+pi/2,width)
    rows=[(0,.01),(.17,.46),(.31,.77),(.4,.45),(.55,.93),(.65,.56),(.78,.87),(.89,.46),(.94,.5),(1,.05)] if oak else [(0,.18),(.37,.84),(.74,1),(.93,.65),(1,.04)]
    last=None
    for t,w in rows:
        center=p+axis*(length*t)+V((0,0,rise*t-fall*t*t))
        line=[]
        for s in (-1,0,1):
            v=center+side*(s*w)+V((0,0,w*width*(.23-.43*abs(s))))
            line.append(m.point(v,linear(color,.56+.52*t+.1*(1-abs(s))+.08*s),((1+s)*.5,t)))
        if last:
            for i in (0,1): m.faces.append((last[i],line[i],line[i+1],last[i+1]))
        last=line

def bough(m,p,a,length,width,drop,color,detail=False):
    # Closed, bowed spray following the wood, with a lowered fringe and curled tip.
    u,v=radial(a,1),radial(a+pi/2,1)
    def section(row,b):
        t,w=row
        fringe=abs(cos(b))
        d=w*width
        return p+u*(length*t)+v*(d*cos(b)+t*t*width*.17)+V((0,0,
            d*(.37*sin(b)-.42*fringe)-drop*(1.55*t-.55*t*t)+4*t**5))
    def pigment(q,b,j):
        return linear(color,.55+.13*j+.16*sin(b)+.05*cos(3*b))
    rows=[(0,.14),(.32,.83),(.62,1),(.89,.63),(.977,.27),(1,.05)] if detail else [(0,.26),(.55,1),(1,.09)]
    m.loft(rows,9 if detail else 5,pigment,section)

def distant(pine=False,bush=False):
    m=Mesh()
    h=78 if bush else 535 if pine else 441
    m.tube([(0,0,-29,6 if bush else 27),(5,0,h*.48,4 if bush else 14),(1,3,h,1)],'644434',7,1)
    if bush:
        for i in range(13):
            a=i*2.4
            z=rand(27,54)+i*2.9
            p=radial(a,(1-i*.054)*rand(39,68),z)
            elbow=p*.55-radial(a,6,9)
            m.tube([(0,0,-5,2.4),(*elbow,1.52),(*p,.6)],'765033',5,1)
            for k in range(9):
                tip=elbow.lerp(p,.36+.08*k)
                size=rand(.71,1.27)
                c=rng.choice(['345D38','4E783A','638832'] if i+k<12 else ['80A039','94AE35','758F35'])
                blade(m,tip,a+(-1 if k%2 else 1)*rand(.36,1.66),rand(16,26)*size,9*size,rand(14,32),rand(10,26),c)
        return m
    for i in range(7):
        a=i*2.4
        z=h*(.34+.1*i)
        if pine:
            for j in range(6):
                angle=a+j*tau/6
                r=(153-19*i)*rand(.85,1.1)
                bough(m,V((0,0,z+58)),angle,r,r*.49,rand(88,126),'25533F' if j%2 else '376F48')
        else:
            c=radial(a,119*(1-i*.08),z)
            m.tube([(0,0,z*.72,14),(*c,1)],'68472C',5,1)
            for k in range(6):
                size=rand(.77,1.25)
                col=['385B33','537931','739432','8CA233'][min(3,i//2)]
                # Read as irregular leaf clusters even when the background is in focus.
                axis=a+k*2.4
                base=c+radial(axis,rand(10,45),rand(-32,32))
                blade(m,base,axis,118*size,56*size,94*size,124*size,col)
                blade(m,base+radial(axis,20,7),axis+.64,93*size,38*size,58*size,95*size,col)
    return m

def oak():
    m=Mesh()
    bark=lambda p,a,j:linear('765139',.76+.18*cos(9*a+p.z*.016)+.12*sin(17*a-p.z*.021))
    m.tube([(0,0,-52,65),(0,0,9,57),(14,-8,64,43),(1,5,131,38),
            (-27,8,207,31),(-12,-25,285,22),(11,-45,357,13),(2,-28,441,4)],bark,36,6)
    for i in range(9):
        a=i*2.4
        m.tube([(9,-4,88,21),(*radial(a,40,28),22),(*radial(a+.12,78,10),14),(*radial(a,rand(115,151),-24),5)],bark,13)
        # Fluted roots rise up through the bole and curl out of the humus.
        m.tube([(*radial(a,37,42),11),(*radial(a-.26,59,14),10),(*radial(a-.43,97,5),4),(*radial(a-.31,125,-14),1)],bark,9)
    for i in range(11):
        a=i*2.4
        z=143+i*24
        r=rand(213,277)*(1-.045*i)
        start=V((-14,3, z)) if i<6 else V((0,-32,z))
        fork=radial(a+.17,r*.52,z+72)
        end=radial(a,r,z+116)
        m.tube([(*start,24-i),(*radial(a,r*.23,z+38),20-i),(*fork,14-i*.4),
                (*radial(a-.12,r*.8,z+74),8),(*end,3)],bark,16)
        for k in (-1,0,1):
            c=end+radial(a+pi/2,k*64,k*18+rand(-14,12))
            if k: m.tube([(*fork,10),(*(fork.lerp(c,.61)+V((0,0,3))),6),(*c,2)],bark,10)
            # Radiating tiers open into distinct scalloped sprays.
            for j in range(16):
                ang=a+j*2.4
                size=rand(.77,1.22)
                origin=c+radial(ang,rand(0,14),j*3.1)
                col=rng.choice(['416037','527236','72973F','6D8D37'] if j<9 else ['9DB53F','A9BA40','8EAE48','809C36'])
                blade(m,origin,ang,rand(67,109)*size,rand(23,39)*size,rand(27,72),rand(48,85),col,True)
                if j%3==0:
                    for side in (-1,1):
                        blade(m,origin+radial(ang,64,6),ang+side*.44,rand(32,55),rand(8,15),19,32,col,True)
                    blade(m,origin+radial(ang,44,5),ang+.48,71,16,24,52,col,True)
            m.tube([(*c,4),(*(c+V((0,0,48))),1)],bark,7,1)
    return m

def spruce():
    m=Mesh()
    def bark(p,a,j): return linear('634132',.8+.18*cos(a*8+p.z*.013)+.09*sin(13*a))
    m.tube([(0,0,-32,37),(0,0,14,24),(1,2,47,19),(5,-4,280,12),(0,2,595,2)],bark,24)
    for i in range(8):
        a=i*2.4
        m.tube([(1,2,52,10),(*radial(a,22,10),12),(*radial(a+.23,47,3),6),(*radial(a,rand(62,95),-14),2)],bark,9)
    for i in range(10):
        count=9-i//3
        for j in range(count):
            a=2.4*i+tau*j/count+rand(-.14,.14)
            r=(152-12*i)*rand(.85,1.12)
            z=171+46*i+rand(-11,11)
            drop=rand(80,115)-i*2
            center=V((0,0,z))
            m.tube([(*center,6),(*radial(a,r*.55,z-.7*drop),3.7),(*radial(a,r*.92,z-drop),1)],bark,6,2)
            shade=rng.choice(['153E33','1C4E3D','235E42','366E46','366447'] if i<7 else ['447C43','628D40','507948'])
            bough(m,center,a,r,r*.186+4,drop,shade,True)
            for n in range(3):
                t=.2+.2*n
                for sign in (-1,1):
                    p=center+radial(a,t*r,-drop*t*1.1)
                    hue=shade if n<2 or j%3 else '568348'
                    bough(m,p,a+sign*rand(.39,.89),r*(.68-.09*n),r*.09+3,
                          (1-t)*drop*rand(1.09,1.46),hue,True)
    for j in range(13):
        bough(m,V((0,0,629-j*2)),j*2.4,rand(13,37),12,rand(42,72),'598744',True)
    return m

def herb(name):
    m=Mesh()
    if name=='Fern':
        for i in range(12):
            a=i*2.4
            size=rand(.68,1.2)
            def point(t): return radial(a,54*t*size,(94*t-65*t*t)*size-4)
            m.tube([(*point(t),1-.76*t) for t in (0,.4,.7,1)],'87A537',4,2)
            for n in range(8):
                t=.23+.095*n
                for s in [-1,1]: blade(m,point(t),a+s*1.03,18*(1-t*.58)*size,4*(1-t*.41),6,4,'779F34' if i%2 else '4D8237')
    elif name in ['Daisy','Lupine','Buttercup']:
        for j in range(4):
            p=radial(j*2.4,j*6)
            tip=p+radial(j,8,rand(19,31) if name!='Lupine' else rand(34,58))
            m.tube([(*(p-V((0,0,5))),.65),(*tip,.36)],'678B31',5,1)
            if name=='Buttercup':
                for i in range(5):
                    a=tau*i/5
                    m.oval(tip+radial(a,2,1.2),(2.55,1.85,.64),'FFC12A',(0,-35,degrees(a)),8)
                m.oval(tip+V((0,0,1.4)),(1.8,1.8,1.4),'E08A1F',n=8)
            elif name=='Daisy':
                for i in range(7):
                    a=tau*i/7
                    m.oval(tip+radial(a,2.1),(2.3,1,.48),'FFF6DC' if j else 'FFBF27',(0,-12,degrees(a)),8)
                m.oval(tip+V((0,0,.7)),(1.7,1.7,1),'EE9821',n=10)
            else:
                for i in range(16):
                    m.oval(tip+radial(2.4*i,1.7-.077*i,-18+1.22*i),(2.4-i*.09,2.3-i*.08,2.4),
                        'D47895' if i<8 else 'F5A2AF',n=8)
    else:
        big=name=='Sedge'
        for i in range(24 if big else 14 if name=='Tuft' else 6):
            a=i*2.4
            p=radial(a,rand(0,20 if big else 12),-4)
            blade(m,p,a,rand(6,22) if big else rand(4,13),rand(1.8,3.8) if big else rand(.92,1.58),rand(48,96) if big else rand(16,31),rand(6,14),
                rng.choice(['859D3A','788F36','A5AB3C','627C35','83953D']))
            if big and i%6==0:
                q=p+radial(a,12,rand(56,76))
                m.tube([(*p,1),(*q,.68)],'728542',6,1)
                m.tube([(*q,1.7),(*(q+V((0,0,13))),1.8)],'96502C',8,1)
    return m
