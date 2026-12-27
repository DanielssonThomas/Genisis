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
    tan='98572F'; honey='B67341'; cream='FFE4AF'
    m.bone=lambda p:blend('Spine','Chest',(p.z-14)/15)
    m.body([(4,-8,0,5,5),(8,-7,0,13,10),(18,-6,0,15,12),(25,-3,0,14,10),
            (33,6,0,10,8.5),(40,11,0,8.4,7),(45,13,0,6,6)],tan)
    m.oval((11,0,32),(5.6,6.5,13),cream,(0,16,0))
    m.bone='Spine'
    m.oval((-21,0,14),(5,5,6),cream,(0,-30,0))
    m.bone='Face'
    m.oval((15,0,46),(11,8.6,8.7),honey,(0,8,0),32)
    m.oval((23,0,44),(6.3,5.1,4.7),cream,(0,6,0),24)
    m.oval((28.4,0,45.5),(1.65,2.1,1.25),'442723')
    for s,k in ((1,'L'),(-1,'R')):
        m.bone='Face'
        m.oval((19,7.4*s,47.6),(3,1.45,2.45),cream,(0,0,-s*20))
        m.oval((19.5,7.8*s,47.9),(2.3,1.35,2.1),'281819',(0,0,-s*20))
        m.oval((20.6,8.9*s,48.6),(.55,.46,.55),'FFFAEC',n=10)
        m.tube([(29,0,44,.16),(28,2*s,42.6,.25),(26.2,4*s,42.5,.1)],'6D402C',7)
        for j in range(3):
            m.tube([(25,4*s,43+j*.55,.11),(23,9*s,43+j,.08),(20-j,15*s,42+j*1.6,.03)],cream,5,1)
        m.bone='Ear'+k
        m.body([(50,12,4*s,1.5,1.7),(55,10,5*s,2.3,2.9),(65,5,8*s,2.7,4.1),
                (72,1,10*s,1.9,3.2),(77,-1,11*s,.14,.12)],
                lambda p,a,j:'392929' if p.z>70+2*cos(a) else 'ECA683' if cos(a)>.58 and p.z>54 else tan,22,5)
        m.bone=lambda p:blend('Paw'+k,'Chest',(p.z-21)/8)
        m.tube([(7,s*4,32,1),(8,s*4.5,26,4.35),(10,5*s,18,3.2),(13,5*s,5,2.15),(15,5*s,2.5,2.4),
                (18,5*s,2.2,1.9),(19,5*s,2,.4)],tan,16)
        m.bone='Hip'+k
        m.oval((-7,8*s,14),(9.5,6.3,14.4),honey,(0,30,0),24)
        m.tube([(-2,9*s,16,3.8),(-7,10*s,10,3.6),(-14,9*s,4,2.5)],tan,16)
        m.bone='Hock'+k
        m.oval((-2,9*s,2.8),(13.7,3.65,2.8),tan,n=24,shape=.83)
    # Catch accidental weight inheritance from a previous limb in the mirrored pass.
    for side in (-1,1):
        eye=[w for p,w in zip(m.pts,m.weights) if p.y*side>7.5 and p.x>18 and 46<p.z<50]
        assert eye and all(w=={'Face':1} for w in eye)
    obj=m.finish('Hare',rig)
    export('Hare',rig,obj)
    for name,length,fn in [('Listen',84,alert),('Crouch',24,crouch),('Bound',15,bound)]:
        clip(rig,name,length,fn)
        export(name,rig,animated=True)
