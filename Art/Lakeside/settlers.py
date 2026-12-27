"""Mara and Finn share a rest skeleton. Each build owns the garment profile and silhouette."""
from forms import *

def skeleton():
    bones=[('Root',None,(0,0,0),(0,0,15)),('Hips','Root',(0,0,73),(0,0,92)),
           ('Chest','Hips',(0,0,92),(0,0,127)),('Neck','Chest',(0,0,127),(0,0,138)),
           ('Head','Neck',(0,0,138),(0,0,169))]
    for s,k in [(-1,'R'),(1,'L')]:
        for n,parent,a,b in [
            ('Thigh','Hips',(0,10*s,73),(2,11*s,43)),('Shin','Thigh'+k,(2,11*s,43),(0,12*s,12)),
            ('Boot','Shin'+k,(0,12*s,12),(15,12*s,5)),('Arm','Chest',(0,23*s,119),(0,29*s,92)),
            ('Elbow','Arm'+k,(0,29*s,92),(4,30*s,69)),('Hand','Elbow'+k,(4,30*s,69),(5,30*s,56))]:
            bones.append((n+k,parent,a,b))
    return rigging(bones)

from identity import shapes
from portrait import face
from tailor import hand,boots,tunic,arm_skin

def settler(name,f,rig,build=0,winter=False):
    m=Mesh()
    skin='985431' if f else 'DA8E51'
    cloth='125F61' if f else 'D68A20'
    edge='173D40' if f else '35404A'
    leather='573223'
    d=(0 if f else 4)+build+int(winter)
    if winter:
        cloth='24616A' if f else 'B26428'
        edge='E0BF82'
    face(m,f,skin)
    def garment(p):
        if p.z>82: return blend('Hips','Chest',(p.z-83)/23)
        # Distribute the skirt between both moving thighs around the centre pleat.
        w=min(.72,max(0,(82-p.z)/22))
        side=min(1,max(0,(p.y+6)/12))
        return {'Hips':1-w,'ThighL':w*side,'ThighR':w*(1-side)}
    m.bone=garment
    # Flared skirt and rolled seams over the fitted waist.
    hem=(63 if f else 67)-int(winter)*4
    def folds(p,a,j):
        return linear(cloth,1+.054*sin(11*a+p.z*.1)+.027*cos(17*a-p.z*.17))
    tunic(m,d,hem,cloth,edge,garment)
    m.body([(125.6,0,0,12+d*.45,14+d),(127,0,0,11,12),(127.5,0,0,9.3,10)],edge)
    if not f:
        # Folded split collar follows the convex front of the tunic.
        for side in (-1,1):
            m.tube([(10.6,side*7,126,2.6),(16.8,side*3.6,122,2.3),
                    (20.8,side*.6,117,1.5),(22.7,0,112,1.25)],edge,12)
        m.oval((23,0,113),(1.2,1.6,1.6),'BB823E')
    m.body([(87,0,0,15.2+d,19.5+d),(88,0,0,16+d,20+d),(94,0,0,15.8+d,19.8+d),(95,0,0,15+d,19+d)],leather)
    m.oval((16+d,0,91),(1.6,6,4.7),'E7B257')
    m.oval((17+d,0,91),(1,4,2.8),leather)
    for s,k in [(-1,'R'),(1,'L')]:
        hand(m,skin,d,s,k)
        if winter:
            m.zone=.25
            m.body([(69,4,s*(30+d),6,6),(78,3,s*(30+d),7.8+d*.2,7.8+d*.2),
                (92,0,s*(29+d),8.6+d*.4,8.4+d*.4),(102,0,s*(27+d),8+d*.4,8+d*.4)],folds,24)
            m.zone=1.
            m.body([(68,4,s*(30+d),6.6,6.6),(72,4,s*(30+d),7.4,7.4),(74,4,s*(30+d),7.6,7.6)],edge,24)
        m.body([(98.7,0,s*(28+d),8+d*.5,8+d*.5),(100,0,s*(28+d),8.6+d*.5,8.5+d*.5),
                (102,0,s*(27.5+d),9+d*.5,8.9+d*.5)],edge)
        m.bone=lambda p:blend('Shin'+k,'Thigh'+k,(p.z-36)/14)
        m.body([(25,0,12*s,7.6,7.3),(38,1,11*s,8.4+d*.32,8.5+d*.3),(44,2,11*s,8.8+d*.31,8.9+d*.29),
            (59,1,10*s,10+d*.37,9.7+d*.4),(72,0,10*s,11,10),(80,0,9*s,9,8)],'403436',24)
        boots(m,s,k,leather)
    return shapes(m.finish(name,rig),m)

def necklace(name,rig,d=0):
    m=Mesh()
    m.bone=lambda p:blend('Chest','Neck',(p.z-124)/9)
    path=[(20.25+d,0,107,.57),(19.75+d,5,109,.56),(18.25+d,10,114,.57),
          (14.45+d*.81,13.85+d*.56,120,.57),(8+d*.6,14+d*.6,125,.57),
          (1,12.4,127.6,.57),(-7,10,128.2,.57),(-11.1,5,128.7,.57),(-11.9,0,128.9,.57)]
    path+=[(x,-y,z,w) for x,y,z,w in reversed(path[1:-1])]
    m.tube(path+path[:1],'462823',10,5)
    m.body([(105,20.2+d,0,.8,.82),(107,20.2+d,0,1.05,1.12),(108,20.2+d,0,.95,.89)],'DAA342',14)
    m.oval((19.97+d,0,102.7),(1.23,3.13,3.96),'DFA139',(0,9,0))
    m.oval((21.1+d,0,102.7),(.74,2.13,2.98),'297778',(0,9,0))
    m.oval((21.84+d,-.43,103.57),(.14,.41,.53),'C9DDAB',n=10)
    return shapes(m.finish(name,rig),m)

def walk(t):
    a=tau*t
    drop=2+5*cos(a)**2
    pose={'Hips':(0,0,0,0,0,-drop),'Chest':(0,3,-6*cos(a))}
    for s,k in [(-1,'R'),(1,'L')]:
        u=(t+(.5 if s<0 else 0))%1
        # Exactly 50 cm of planted travel. The return arc recovers clear of the dirt.
        x=25-100*u if u<=.5 else 25*cos(tau*u)
        z=61-drop-10*max(0,-sin(tau*u))**2
        length=hypot(x,z)
        top,low=hypot(2,30),hypot(2,31)
        assert length<=top+low
        angle=atan2(x,z)
        upper=angle+acos((length**2+top**2-low**2)/(2*length*top))
        lower=angle-acos((length**2+low**2-top**2)/(2*length*low))
        hip=degrees(atan2(2,30)-upper)
        total=degrees(atan2(-2,31)-lower)
        pose.update({'Thigh'+k:(0,hip,0),'Shin'+k:(0,total-hip,0),
                     'Boot'+k:(0,-total,0),'Arm'+k:(s*3,19*s*cos(a),0),'Elbow'+k:(0,-10,0)})
    return pose
