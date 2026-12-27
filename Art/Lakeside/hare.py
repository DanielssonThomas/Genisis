"""Heather hare. Separate ear swivels, a folded hock and a cream throat."""
from forms import *
from gestures import pulse

def alert(t):
    listen=pulse(t,.05,.22,.46,.85)
    return {'Face':(0,-5*listen,24*listen),'EarL':(15*listen,22*listen,0),
            'EarR':(-5*sin(t*tau),-17*listen,0),'Chest':(0,-3*listen,0)}

def crouch(t):
    c=pulse(t,.05,.66,1.,1.3)
    return {'Chest':(0,27*c,0),'Face':(0,-12*c,0),'EarL':(0,-39*c,0),'EarR':(0,-47*c,0),
            'PawL':(0,-53*c,0),'PawR':(0,-55*c,0)}

def bound(t):
    # Push off, stretch and collect, with the forefeet touching first.
    air=pulse(t,.04,.32,.39,.71)
    push=pulse(t,0,.24,.34,.63)
    tuck=pulse(t,.51,.73,.77,1)
    result={'Spine':(0,0,0,0,0,20*air+5*push),'Chest':(0,27-10*push+9*tuck,0),
            'Face':(0,-16,0),'EarL':(0,-58,0),'EarR':(-6,-47,0)}
    for s,k in ((1,'L'),(-1,'R')):
        result['Hip'+k]=(0,55*push-13*tuck,0)
        result['Hock'+k]=(0,79*push-12*tuck,0)
        result['Paw'+k]=(0,-54-38*push+10*tuck+s*5*air,0)
    return result

def generate(export):
    bones=[('Root',None,(0,0,0),(0,0,5)),('Spine','Root',(-6,0,14),(0,0,24)),
           ('Chest','Spine',(0,0,24),(12,0,41)),('Face','Chest',(11,0,40),(23,0,46))]
    for s,k in ((1,'L'),(-1,'R')):
        bones.extend([('Ear'+k,'Face',(12,4*s,51),(3,7*s,73)),
                      ('Hip'+k,'Spine',(-7,6*s,20),(-14,7*s,4)),
                      ('Hock'+k,'Hip'+k,(-14,7*s,4),(3,8*s,3)),
                      ('Paw'+k,'Chest',(10,5*s,26),(14,5*s,3))])
    rig=rigging(bones)
    m=Mesh()
    clay=Mesh()
    # The trunk, compressed rear pelvis, cheek, limbs and ears are one sculpt.
    tan='975633'
    clay.body([(4,-8,0,6,6),(8,-8,0,13,10),(14,-7,0,15,12),(21,-6,0,15,11),
               (27,-2,0,13,9.5),(32,5,0,9,7.4),(37,10,0,7.9,6.35),
               (42,12,0,6.8,6),(45,14,0,6.5,5.3)],tan)
    clay.oval((10.4,0,29.3),(5.5,6.9,12.7),tan,(0,16,0))
    clay.oval((14.9,0,46.6),(10.2,8.05,8.82),tan,(0,9,0),32)
    clay.oval((21.1,0,44.4),(7.7,5.3,4.87),tan,(0,5,0),24)
    clay.oval((-21.1,0,14.4),(5.3,5.4,7.2),tan,(0,-34,0),24)
    for s,k in ((1,'L'),(-1,'R')):
        clay.oval((23.1,2.4*s,43.9),(5.42,3.54,3.75),tan,(0,-3,s*12))
        clay.body([(48,11,3.1*s,2.3,2.15),(54,10,4.4*s,2.8,2.7),(61,7.5,6.5*s,2.69,4.56),
                   (68,3.28,8.6*s,2.35,4.37),(74,.12,10.36*s,1.53,2.89),
                   (77,-1,11*s,.14,.12)],tan,26,4)
        # Haunch rolls forward over a narrow ankle and a long tapered plantar pad.
        clay.oval((-8.46,7.25*s,15.2),(9.72,6.6,13.87),tan,(0,30,0),26)
        clay.tube([(-2.9,9.2*s,16,4.15),(-7,10*s,10,3.76),(-13.76,9*s,4.2,2.79)],tan,16)
        # The folded sole touches the haunch at rest but must slide free on push-off.
        m.bone='Hock'+k
        m.tube([(-15.86,9*s,3.8,1.35),(-13.7,9*s,3.49,2.95),(-5,9*s,2.7,2.79),
                (5,10.4*s,2.85,3.02),(9.2,10.7*s,2.58,2.35),(10.8,10.7*s,2.32,.68)],
                lambda p,a,j:linear('A4673D',.94+.08*cos(a*3)+.09*sin(p.x*3)),18,4,.86)
        clay.tube([(6,s*4,32,1),(8,s*4.8,25,4.1),(10,5.36*s,18,3.1),(12.3,5.5*s,7,2.14),
                   (14,4.87*s,2.66,2.37),(17,5.3*s,2.34,2.37),(19,5.7*s,1.91,.73)],tan,18)
    def ease(a,b,x):
        t=max(0,min(1,(x-a)/(b-a)))
        return t*t*(3-2*t)
    def weights(p):
        x,y,z=p; k='L' if y>0 else 'R'
        if z>50: return blend('Face','Ear'+k,ease(50,56,z))
        if z>32: return blend('Chest','Face',ease(34,42,z))
        if x>4:
            return blend('Paw'+k,'Chest',ease(16,26,z)+.43*(1-ease(1,4,abs(y)))*ease(16,21,z))
        w=ease(4,11,abs(y))*(1-ease(19,29,z))
        ankle=(1-ease(3.2,7,z))*(1-ease(-14,-10,x))
        front=ease(15,31,z)
        return {'Hock'+k:ankle,'Hip'+k:w*(1-ankle),
                'Spine':(1-w)*(1-ankle)*(1-front),'Chest':(1-w)*(1-ankle)*front}
    def coat(p,n):
        x,y,z=p
        grain=.042*sin(z*2.9+x*3.1+sin(y*4.2))+.021*cos(x*8.7-y*4.1)
        value=.91+.115*n.z+grain+.12*ease(3,14,abs(y))
        def mix(a,b,f):return tuple(q+(r-q)*f for q,r in zip(a,b))
        base=mix(linear('885133'),linear('B47845'),ease(-18,10,x)*.82+.14*n.z)
        ruff=ease(9,14,x)*(1-ease(3.2,6,abs(y)))*ease(10,24,z)*(1-ease(39,44,z))
        cream=max(ruff,1-ease(-23,-19,x),ease(21,27,x)*(1-ease(45,48,z)),
                  .64*(1-ease(4,7,z))*ease(9,18,x))
        base=mix(base,linear('FFE2B5'),cream)
        if z>51:
            ear=ease(52,56,z)
            base=mix(base,linear('D98961'),ear*ease(.62,.95,n.x))
            base=mix(base,linear('362629'),ease(69,72,z+.85*sin(y*.84)))
        return tuple(v*value for v in base[:3])+(1.,)
    m.bone=weights
    m.sculpt(clay,.53,coat,.28,5)
    m.bone='Face'
    m.oval((28.24,0,45.55),(1.32,1.9,1.02),'422720',(0,-7,0))
    for s in (-1,1):
        m.oval((19,6.83*s,48),(3.1,1.11,2.47),'EDC38E',(0,0,-s*27))
        m.oval((19.44,7.23*s,48.09),(2.28,1.16,1.94),'261714',(0,0,-s*27))
        m.oval((20.43,8*s,48.8),(.46,.43,.46),'FFFAEC',n=10)
        m.tube([(16.4,7.47*s,49.12,.18),(18,7.65*s,50.22,.47),
                (20.36,6.46*s,50,.41),(21.72,5.34*s,49.4,.11)],'583720',8)
        m.tube([(29,0,45.15,.135),(28.54,1.6*s,43.77,.18),(27.28,3.54*s,43.26,.08)],'6D402C',7)
        for j in range(3):
            m.tube([(25.4,4*s,43+j*.55,.08),(23,9*s,43+j,.06),(20-j,15*s,42+j*1.6,.02)],'FDE1AC',5,1)
    # Catch accidental weight inheritance from a previous limb in the mirrored pass.
    for side in (-1,1):
        eye=[w for p,w in zip(m.pts,m.weights) if p.y*side>7.5 and p.x>18 and 46<p.z<50]
        assert eye and all(w=={'Face':1} for w in eye)
    obj=m.finish('Hare',rig)
    export('Hare',rig,obj)
    for name,length,fn in [('Listen',84,alert),('Crouch',24,crouch),('Bound',15,bound)]:
        clip(rig,name,length,fn)
        export(name,rig,animated=True)
