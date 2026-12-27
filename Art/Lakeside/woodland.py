"""Fieldstone, adze-cut logs and marker posts. Each asset has a ground pivot."""
from forms import *
from leaves import distant,oak,spruce,herb,rand,radial

def rock(m,origin,size,angle,loose=False):
    profile=[(-.88,-.72),(-.58,-1),(.72,-.93),(1,-.53),(.91,.67),(.52,1),(-.61,.91),(-1,.38)]
    R=Euler((0,0,angle)).to_matrix()
    def section(row,a):
        z,r=row
        x,y=profile[round(a*len(profile)/tau)%len(profile)]
        return V(origin)+R@(V((x*r+.09*z,y*r,(z+.11*z*x-.07*z*y)))*V(size))
    def pigment(p,a,j):
        # The exposed cap accumulates moss except on the fresh chipped face.
        green=sin(p.x*.095+p.y*.08)+.6*cos(p.x*.21-p.y*.03)
        cap=j>=3 and green+.4*(j-3)>.15
        crevice=j<2 and green>.19 and cos(2*a)>.1
        moss=not loose and (cap or crevice)
        pigment=('879531' if j==4 else '566029') if moss else ('BCAB91' if loose else '807A79')
        return linear(pigment,.48+j*.17+.16*sin(a*3+angle))
    m.loft([(-.09,.75),(.12,1),(.69,.96),(.91,.82),(1,.59)],8,pigment,section)

def piece(name):
    m=Mesh()
    if name=='Scree': rock(m,(0,0,1.3),(14,10,12),.23,True)
    if name=='Ledge':
        rock(m,(-10,1,-29),(86,57,79),.1)
        rock(m,(8,-22,27),(57,26,70),.09)
        rock(m,(-24,27,25),(52,22,44),-.06)
        rock(m,(49,27,-20),(24,24,57),.22)
    if name=='Log':
        m.tube([(0,-96,13,12.6),(0,-40,13,13.2),(.5,96,13,12)],
               lambda p,a,j:linear('94512B',1+.23*sin(8*a)+.14*sin(15*a)),24,2)
        for side in (-1,1):
            for i,r in enumerate([10.8,8,7.2,4,3.3,1.3]):
                y=side*(96.2+i*.14)
                m.tube([(0,y,13,r),(0,y+side*.11,13,r)],'E4AB64' if i%2==0 else 'B67A46',16,1)
    if name=='Stake':
        m.body([(-28,0,0,5,5),(54,0,0,5,5),(57,0,0,4,4)],'C38847',4,1)
        for z in [38,41]: m.body([(z,0,0,5.1,5.1),(z+2,0,0,5.2,5.2)],'E6BA75',8,1)
    return m

def generate(export):
    for i,name in enumerate(['Oak','Spruce','Ledge','Scree','Stake','Log','Fern','Lupine','Daisy','Sedge','Tuft','Spray','Copse','Fir','Thicket']):
        mesh=distant(name=='Fir',name=='Thicket') if i>=12 else oak() if name=='Oak' else spruce() if name=='Spruce' else piece(name) if i<6 else herb(name)
        obj=mesh.finish(name,flat=name in ('Scree','Ledge','Stake'))
        export(name,obj)
        obj.location=(i*700,0,0)
