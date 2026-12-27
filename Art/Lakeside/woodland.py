"""Fieldstone, adze-cut logs and marker posts. Each asset has a ground pivot."""
from forms import *
from leaves import distant,oak,spruce,herb,rand,radial

def rock(m,origin,size,angle,loose=False):
    # Bedding planes tilt together. Leave a sharp scar on the exposed side.
    n=8 if loose else 13
    R=Euler((0,0,angle)).to_matrix()
    tilt=rand(-.23,.23)
    profile=[]
    for i in range(n):
        a=tau*(i+rand(-.22,.22))/n
        scale=rand(.82,1.18)/max(abs(cos(a)),abs(sin(a)))**.58
        profile.append((cos(a)*scale,sin(a)*scale,rand(-.15,.12),rand(.68,1.03)))
    def world(x,y,z):
        return V(origin)+R@(V((x,y,z+.21*x+tilt*y))*V(size))
    def section(row,a):
        z,r=row
        x,y,h,t=profile[round(a*n/tau)%n]
        return world(x*r*(1+(t-1)*z)-.18*z,y*r+.04*z,z+h*(.25+sin(pi*z)))
    def pigment(p,a,j):
        face=sin(3*a+angle)+.53*cos(7*a+j*.9)
        c='C4B097' if loose else '827B75' if face>0 else '777379'
        return linear(c,.52+j*.136+.11*face)
    m.loft([(-.32,.81),(.18,1),(.64,.99),(.91,.83),(1,.57)],n,pigment,section)
    if loose:return
    # Small mineral seams and a broken moss mat on the rainward lip.
    for i in range(13):
        a=i*2.4
        reach=rand(.14,.66)
        x,y=-.18+.79*reach*cos(a),.77*reach*sin(a)
        if x>.04 and y<.3: continue
        r=rand(.09,.237)
        def patch(row,b):
            z,w=row
            scale=r*w*(1+.17*sin(3*b+i)+.1*cos(5*b))
            return world(x+scale*cos(b),y+scale*1.35*sin(b),z)
        m.loft([(.866,.74),(.982,1),(1.016,.71),(1.038,.36)],9,
               lambda p,b,j:linear('7C8D22' if i%2 else '626F21',.31+.3*j+.11*sin(b*3)),patch)
    for i in range(2):
        a=tau*(3+4*i)/n
        line=[(*section(row,a),width) for row,width in [((.18,1),.8),((.64,.99),.53),((.91,.83),.2)]]
        m.tube(line,'544C48' if i else 'BAAF98',5,1)

def timber(m):
    # Lay the irregular bark and the end grain around the same eccentric centre.
    def ring(row,a):
        y,r=row
        k=y/96
        swell=r*(1+.031*sin(3*a+.26*k)+.023*cos(9*a)+.026*sin(17*a+.78*k))
        return V((.65*k+swell*cos(a),y,13+.44*k*k-swell*sin(a)))
    def bark(p,a,j):
        return linear('874924',.91+.2*cos(9*a)+.19*sin(17*a+.78*p.y/96)+.08*cos(4*a+j*.8))
    m.loft([(-96,12.4),(-92,12.7),(-53,12.9),(-21,13.3),(14,12.7),(61,12.4),(94,12.25),(96,12)],56,bark,ring)
    for s in (-1,1):
        for i,r in enumerate([11.27,9.76,9.3,7.36,6.99,5.6,5.14,3.64,3.26,1.17]):
            y=s*(96.04+i*.038)
            m.loft([(y,r),(y+s*.031,r)],32,'E3AC68' if i%2==0 else 'AC6235',
                   lambda row,a:ring(row,a)+V((.092*i,0,-.045*i)))
        m.tube([(*ring((s*96.39,4),2),.08),(*ring((s*96.39,8),2.1),.21),
                (*ring((s*96.39,11.3),2.06),.4)],'744127',6,1)
    for i in range(22):
        a=i*2.4
        y=rand(-89,44)
        r=rand(.31,.74)
        m.tube([(*ring((y,12.1),a),.08),(*ring((y+16,12.89),a+.047),r),
                (*ring((y+39,12.67),a-.06),r*.86),(*ring((y+50,12.09),a-.08),.06)],
                'AA6030' if i%3 else '5D341E',5,2)
    m.tube([(8,31,16,5),(12,32,19,3.4),(14,32,21,3)],'774024',10)
    m.tube([(14,32,21,2.58),(14.2,32,21.2,2.56)],'D79457',12)

def piece(name):
    m=Mesh()
    if name=='Scree': rock(m,(0,0,1.3),(14,10,12),.23,True)
    if name=='Ledge':
        rock(m,(-10,1,-29),(86,57,79),-.17)
        rock(m,(8,-22,19),(49,31,61),.38)
        rock(m,(-29,27,20),(46,30,51),-.42)
        rock(m,(49,27,-20),(24,24,57),.22)
    if name=='Log': timber(m)
    if name=='Stake':
        m.body([(-28,0,0,5,5),(54,0,0,5,5),(57,0,0,4,4)],'C38847',4,1)
        for z in [38,41]: m.body([(z,0,0,5.1,5.1),(z+2,0,0,5.2,5.2)],'E6BA75',8,1)
    return m

def generate(export):
    for i,name in enumerate(['Oak','Spruce','Ledge','Scree','Stake','Log','Fern','Lupine','Daisy','Sedge','Tuft','Spray','Copse','Fir','Thicket','Buttercup']):
        mesh=distant(name=='Fir',name=='Thicket') if name in ('Copse','Fir','Thicket') else oak() if name=='Oak' else spruce() if name=='Spruce' else piece(name) if i<6 else herb(name)
        obj=mesh.finish(name,flat=name in ('Scree','Ledge','Stake'))
        export(name,obj)
        obj.location=(i*700,0,0)
