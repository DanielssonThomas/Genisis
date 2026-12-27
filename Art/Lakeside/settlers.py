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

def face(m,f,skin):
    m.bone='Head'
    hair='352226' if f else 'B26D2C'
    light='543434' if f else 'D0903A'
    # Taper the jaw and build in cheek volume.
    m.body([(129,4,0,3,5),(132,4,0,11,12),(138,2,0,18,18),(146,0,0,22,22),
            (158,-1,0,23,23.5),(169,-2,0,20,20),(178,-3,0,10,12),(180,-3,0,2,3)],skin,48)
    for s in (-1,1):
        m.oval((0,21*s,145),(4.5,4,5.1),skin)
        m.oval((2.9,22*s,145),(1.6,2.1,2.8),'945237' if f else 'CE8152')
        m.oval((20.7,s*8.6,149.7),(1.45,2.05,2.54),'21191B',(0,-8,s*22))
        m.oval((22.05,s*8.6,150.6),(.48,.53,.52),'FFF5DA',n=10)
        m.tube([(21.8,4*s,156.8 if f else 154.4,.62),(20.3,9*s,157.8 if f else 155.7,1 if f else 1.65),
                (17,14.2*s,156.5 if f else 157.3,.28)],'38231F',12)
    m.oval((22,0,145.5),(2.6 if f else 3.8,2.45 if f else 3.8,2.1 if f else 3.1),skin)
    if f:
        m.tube([(21.1,-4,141.4,.16),(21.8,0,140.3,.44),(21.1,4,141.6,.15)],'5D3024')
    else:
        def beard(t,a):
            z=142-6*max(0,cos(a))**4+10*abs(sin(a))**5
            return V((3+cos(a)*(5+14*t),sin(a)*(9+13*t),128+(z-128)*t*t))
        m.loft([i/10 for i in range(11)],48,'563825',beard)
        for s in (-1,1):
            m.tube([(21,0,142,2),(22,4*s,141,3.8),(19,10*s,137,3.4),(16,14*s,134,.8)],'63422D',16)
    def cap(t,a):
        b=(.27-.88*(1-cos(a))+.07*sin(3*a))*(1-t)+1.568*t
        r=(1+.023*sin(11*a+2*b))*cos(b)
        return V((-2+26.5*r*cos(a),27*r*sin(a),155+28*sin(b)))
    m.loft([i/23 for i in range(24)],64,hair,cap)
    # Swept locks run from a side part, wrapping around both temples.
    for s in (-1,1):
        for j in range(3):
            start=6*s if s>0 else 6
            m.tube([(17-j*5,start,167+j*4,4),(20-j*4,12*s,165+j*4,5.2),
                    (11-j*4,21*s,158+j*5,6.1),(-5,22*s,153+j*5,5.6),
                    (-19,14*s,151+j*4,5),(-24,0,152+j*4,2)],hair if f or j==0 else light,18)
    if f:
        m.oval((-17,0,176),(10,12,8),'975326')
        m.oval((-20,0,182),(13,14,12),hair)
        for i in range(5):
            m.oval((-20,0,177+2.9*i),(13-abs(i-2),14-abs(i-2),5),hair,(17,-16,0),24)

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
    m.bone=lambda p:blend('Chest','Neck',(p.z-123)/9)
    m.body([(119,0,0,9,10),(126,0,0,9,9),(136,1,0,10,10),(141,1,0,10,10)],skin)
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
    m.body([(hem,0,0,20+d,25+d),(hem+2,0,0,20.4+d,25.3+d),(76,0,0,18+d,22+d),
            (91,0,0,14+d,18+d),(100,0,0,15+d,19+d),(111,1,0,18+d,22+d),
            (119,0,0,16+d,24+d),(124,0,0,13+d*.4,20+d),(127,0,0,9,10)],folds,48)
    m.body([(hem-.6,0,0,20.2+d,25.2+d),(hem+.3,0,0,20.8+d,25.8+d),(hem+1.6,0,0,20.8+d,25.8+d)],edge,48)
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
        def arm(p):
            if p.z>112: return blend('Chest','Arm'+k,(abs(p.y)-15-d*.5)/10)
            if p.z<75: return blend('Hand'+k,'Elbow'+k,(p.z-64)/11)
            return blend('Elbow'+k,'Arm'+k,(p.z-86)/13)
        m.bone=arm
        # A continuous forearm, narrow wrist and mitten palm, with inset thumb.
        m.body([(53,6,s*(30+d),.9,1),(55,6,s*(30+d),5,3.8),(61,5,s*(30+d),6.3,4.6),
            (70,4,s*(30+d),4.6,4.4),(83,2,s*(29+d),6.45+d*.48,6.35+d*.45),
            (92,0,s*(29+d),6.8+d*.49,6.7+d*.49),(103,0,s*(27+d),7.2+d*.35,7+d*.35),
            (113,0,s*(25+d),7.2,7)],skin,24)
        if winter:
            m.body([(69,4,s*(30+d),6,6),(78,3,s*(30+d),7.8+d*.2,7.8+d*.2),
                (92,0,s*(29+d),8.6+d*.4,8.4+d*.4),(102,0,s*(27+d),8+d*.4,8+d*.4)],folds,24)
            m.body([(68,4,s*(30+d),6.6,6.6),(72,4,s*(30+d),7.4,7.4),(74,4,s*(30+d),7.6,7.6)],edge,24)
        m.oval((10.4,s*(27.6+d),63),(2.6,2.7,5.6),skin,(0,-25,0))
        m.body([(99,0,s*(28+d),8+d*.5,8+d*.5),(103,0,s*(27+d),9+d*.5,8.5+d*.5),
            (115,0,s*(24+d),10+d*.6,10+d*.3),(121,0,s*(22+d),9+d*.5,9),
            (124,0,s*(21+d),6,6),(125,0,s*(20+d),2,2)],cloth,32)
        m.body([(98.7,0,s*(28+d),8+d*.5,8+d*.5),(100,0,s*(28+d),8.6+d*.5,8.5+d*.5),
                (102,0,s*(27.5+d),9+d*.5,8.9+d*.5)],edge)
        m.bone=lambda p:blend('Shin'+k,'Thigh'+k,(p.z-36)/14)
        m.body([(25,0,12*s,7.6,7.3),(38,1,11*s,8.4+d*.32,8.5+d*.3),(44,2,11*s,8.8+d*.31,8.9+d*.29),
            (59,1,10*s,10+d*.37,9.7+d*.4),(72,0,10*s,11,10),(80,0,9*s,9,8)],'403436',24)
        m.bone=lambda p:blend('Boot'+k,'Shin'+k,(p.z-9)/12)
        m.body([(6,0,12*s,8,7.5),(13,0,12*s,8.2,7.6),(29,1,12*s,9.4,8.7),
            (31,1,12*s,10.2,9.8),(35,1,12*s,10.1,9.6),(36,1,12*s,9.1,8.4)],'75432A')
        m.body([(30,1,12*s,10.3,9.9),(32,1,12*s,10.7,10),(35,1,12*s,10.5,10)],leather)
        m.bone='Boot'+k
        m.body([(0,5,12*s,13,8),(1,5,12*s,14,9),(3,5,12*s,14,9)],'392522')
        m.body([(2,5,12*s,13.8,9),(6,5,12*s,14,9),(10,4,12*s,12,8.4),
                (14,0,12*s,8,7.6),(16,0,12*s,6,6)],'805034')
    return m.finish(name,rig)

def necklace(name,rig,d=0):
    m=Mesh()
    m.bone=lambda p:blend('Chest','Neck',(p.z-124)/9)
    path=[(20.8+d,0,106,.69),(19.3+d,6,110,.69),(16+d,11,116,.69),
          (10+d*.6,15+d*.6,123,.69),(1,13,127,.69),(-9,8,128,.69),(-11,0,128.6,.69)]
    path+=[(x,-y,z,w) for x,y,z,w in reversed(path[1:-1])]
    m.tube(path+path[:1],'462823',10,5)
    m.oval((21+d,0,105),(1.4,3.3,4.3),'F9BD51')
    m.oval((22+d,0,105),(.95,2.1,3),'208784')
    return m.finish(name,rig)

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
