"""Original rest-space keys, centimetres, +X forward. The same 17-bone rig fits all six outfits."""
from math import sin,cos,tau,hypot,atan2,acos,degrees,pi
from gestures import pulse

def legs(p,k,x,z):
    # Planar two-link inverse kinematics using the actual M1 thigh and shin vectors.
    a,b=hypot(2,30),hypot(2,31)
    d=hypot(x,z)
    assert d<=a+b+.001,(x,z,d)
    aim=atan2(x,z)
    u=aim+acos(min(1,(d*d+a*a-b*b)/(2*d*a)))
    v=aim-acos(min(1,(d*d+b*b-a*a)/(2*d*b)))
    hip=degrees(atan2(2,30)-u)
    shin=degrees(atan2(-2,31)-v)
    p.update({'Thigh'+k:(0,hip,0),'Shin'+k:(0,shin-hip,0),'Boot'+k:(0,-shin,0)})

def travel(t,stride=96,stance=.5,clearance=8,bend=0,lean=4):
    a=tau*t
    down=3.1+2.7*cos(a)**2+bend
    p={'Hips':(0,0,-2.4*cos(a),0,1.7*sin(a),-down),'Chest':(0,lean,7*cos(a)),
       'Head':(0,-lean*.7,-4*cos(a))}
    for side,k in [(1,'L'),(-1,'R')]:
        u=(t+(.5 if side<0 else 0))%1
        v=max(0,(u-stance)/(1-stance))
        # Constant ground velocity on stance. Round the reversal in the airborne part.
        x=stride*(stance*.5-u if not v else -stance*.5*cos(pi*v))
        legs(p,k,x,61-down-clearance*sin(pi*v)**2)
        p['Arm'+k]=(side*4,side*18*cos(a-.13),0)
        p['Elbow'+k]=(0,-14-6*side*cos(a),0)
    return p

def leap(t,high=1):
    load=pulse(t,0,.105,.115,.26)
    push=pulse(t,.11,.32,.43,.78)
    land=pulse(t,.41,.62,.7,.99)
    lift=sin(pi*max(0,min(1,(t-.13)/.59)))**2
    p={'Spine':(0,-6*push+5*land,0,0,0,(10+high*14)*lift+2*push),
       'Chest':(0,6+10*load+13*land,0),'Face':(0,-6-10*land,0),
       'EarL':(3,-9-41*push-15*land,0),'EarR':(-4,-6-37*push-22*land,0)}
    for side,k in [(1,'L'),(-1,'R')]:
        p['Hip'+k]=(0,39*push-8*land,0)
        p['Hock'+k]=(0,54*push-12*land,0)
        p['Paw'+k]=(0,-13-25*load-31*push-17*land+side*6*lift,0)
    return p

people=[('Pace',36,travel)]
hares=[('Spring',30,leap)]

def jump(t):
    squat=pulse(t,0,.15,.16,.34)+pulse(t,.56,.76,.78,1.)
    air=sin(pi*max(0,min(1,(t-.2)/.54)))**2
    p={'Hips':(0,0,0,-6*squat,0,29*air-13*squat),
       'Chest':(0,18*squat+6*air,0),'Head':(0,-12*squat,0)}
    for side,k in [(1,'L'),(-1,'R')]:
        legs(p,k,6*squat+side*7*air,61-13*squat-(11+side*4)*air)
        p['Arm'+k]=(side*(4+17*air),24*squat-49*air,0)
        p['Elbow'+k]=(0,-13-15*air,0)
    return p

def nibble(t):
    b=sin(t*tau)
    return {'Chest':(0,34+3*b,0),'Face':(0,30+6*b,4*b),
            'PawL':(0,-51,0),'PawR':(0,-51,0),'EarL':(7,-36,0),'EarR':(-4,-40+8*b,0)}

people.extend([('Dash',30,lambda t:travel(t,139,.37,15,2,12)),
               ('Creep',36,lambda t:travel(t,73,.59,6,9,16)),('Vault',36,jump)])
hares.extend([('Hop',30,lambda t:leap(t,0)),('Nibble',54,nibble)])
