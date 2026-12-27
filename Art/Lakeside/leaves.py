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

def distant(pine=False,bush=False):
    m=Mesh()
    h=60 if bush else 535 if pine else 441
    m.tube([(0,0,-29,9 if bush else 27),(5,0,h*.57,6 if bush else 14),(1,3,h,1)],'644434',7,1)
    for i in range(6 if bush else 7):
        a=i*2.4
        z=h*(.34+.1*i)
        if pine:
            for j in range(7):
                angle=a+j*tau/7
                r=153-19*i
                blade(m,V((0,0,z+58)),angle,r,r*.49,-86,-8,'1C513F' if j%2 else '2F6546')
        else:
            c=radial(a,(29 if bush else 119)*(1-i*.08),z)
            m.tube([(0,0,z*.72,5 if bush else 14),(*c,1)],'68472C',5,1)
            for k in range(7):
                size=rand(.8,1.3)*(.32 if bush else 1)
                col=['385B33','537931','739432','8CA233'][min(3,i//2)]
                blade(m,c,a+k*2.4,116*size,54*size,64*size,78*size,col)
    return m

def oak():
    m=Mesh()
    bark=lambda p,a,j:linear('765139',.76+.18*cos(9*a+p.z*.016)+.12*sin(17*a-p.z*.021))
    m.tube([(0,0,-52,65),(0,0,9,57),(14,-8,64,43),(1,5,131,38),
            (-27,8,207,31),(-12,-25,285,22),(11,-45,357,13),(2,-28,441,4)],bark,36,6)
    for i in range(9):
        a=i*2.4
        m.tube([(9,-4,88,21),(*radial(a,40,28),22),(*radial(a+.12,78,10),14),(*radial(a,rand(115,151),-24),5)],bark,13)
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
    m.tube([(0,0,-32,23),(0,0,32,19),(5,-4,280,12),(0,2,583,2)],'624633',14)
    for i in range(10):
        for j in range(11-i//3):
            a=2.4*i+tau*j/(11-i//3)
            r=(159-13*i)*rand(.89,1.15)
            z=160+46*i+rand(-12,10)
            center=V((0,0,z))
            m.tube([(*center,6),(*radial(a,r*.6,z-46),4),(*radial(a,r*.92,z-72),1)],'573D31',6,1)
            for k in range(-2,3):
                shade=rng.choice(['184D40','285F45','326849','42744A','55864A'] if i<7 else ['528A44','669640','588348'])
                blade(m,center+radial(a,4,rand(-8,8)),a+k*.14,r*rand(.79,1.14),
                      r*.124+3,-76,rand(-16,26),shade)
    for j in range(11):
        blade(m,V((0,0,627)),j*2.4,24,11,-66,-2,'4E8145')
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
    elif name in ['Daisy','Lupine']:
        for j in range(4):
            p=radial(j*2.4,j*6)
            tip=p+radial(j,8,rand(19,31) if name=='Daisy' else rand(34,58))
            m.tube([(*(p-V((0,0,5))),.65),(*tip,.36)],'678B31',5,1)
            if name=='Daisy':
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
            p=radial(a,rand(0,24),-5)
            blade(m,p,a,rand(6,23),rand(1.3,3.8) if big else rand(1.2,2.2),rand(48,96) if big else rand(14,32),rand(4,12),
                rng.choice(['99AA37','7F9E3D','B4BE49','64903E','89A543']))
            if big and i%6==0:
                q=p+radial(a,12,rand(56,76))
                m.tube([(*p,1),(*q,.68)],'728542',6,1)
                m.tube([(*q,1.7),(*(q+V((0,0,13))),1.8)],'96502C',8,1)
    return m
