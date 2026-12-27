"""Red fox. Long brush, high pinnae, dark stockings and pointed mask."""
from math import sin, cos, tau, pi
from anatomy import profile, eye, blend, linear
from movement import angles, step
from forms import clip

legs=[((23,38),(19,21),(24,4),6.6),((-21,38),(-13,23),(-26,4),7)]
joint=10
neck=(24,40)
skull=(34,55)
nose=(55,52)
ear=(32,7,61)
tail=(-31,41)
tip=(-85,19)
body=[(-34,37,2,4),(-30,37,8,10),(-23,37,11,12),(-11,37,10,10),
      (1,36,9,10),(15,36,10,12),(23,37,11,14),(30,40,9,11),(34,43,3,6)]
sections=[
    [(2,24,2.7,2),(8,23,2,1.8),(19,21,2.6,2),(25,21,4,3),
     (35,23,7,5),(40,22,6,4),(45,22,2,2)],
    [(2,-26,2,2),(10,-27,2,2),(15,-28,3,2.4),(23,-22,5,3),
     (30,-20,9,5),(37,-22,9,6),(44,-23,5,3),(46,-23,2,1)]]
cream='ffe1b6'
coat='d86621'
dark='42272a'


def color(p,a,j):
    return cream if sin(a)<-.72 else linear(coat,.9+.14*sin(a))


def leg_color(p,a,j):
    return dark if p.z<15+2*sin(a) else coat


def face(m):
    m.bone='Tail'
    profile(m,[(-88,21,.3,.5),(-82,20,5,6),(-73,20,9,10),(-62,22,11,12),
               (-51,27,10,11),(-41,35,7,8),(-34,39,5,6),(-26,41,3,4)],
            lambda p,a,j:cream if p.x<-74+2*sin(4*a) else 'c9541b')
    m.bone=lambda p:blend('Chest','Neck',(p.z-34)/12)
    m.body([(30,24,0,7,6),(37,26,0,10,10),(43,28,0,10,11),
            (50,31,0,9,9),(56,34,0,7,7),(59,34,0,3,3)],
           lambda p,a,j:cream if cos(a)>.28 else coat,24)
    m.bone='Head'
    profile(m,[(24,55,2,3),(28,55,9,9),(34,56,12,11),(40,56,11,10),
               (45,54,8,7),(50,52,5,4),(55,52,2,2)],
            lambda p,a,j:cream if sin(a)<-.28 else coat)
    m.oval((54.5,0,53),(2.2,3,2.1),'281b21',n=14)


def details(m,s,k):
    m.bone='Ear'+k
    m.body([(60,32,7*s,3,4),(64,32,8*s,4,6),(69,31,9*s,3,4),
            (75,30,11*s,1.5,1.8),(78,30,12*s,.2,.3)],
           lambda p,a,j:dark if p.z>73 or cos(a)<-.15 else coat,14,2)
    m.body([(64,35.6,8*s,.8,4),(68,34.4,9*s,.9,3),(74,31.7,11*s,.3,.3)],'efad85',10,2)
    eye(m,s,(43.3,9.1,57.4),2.15,55)
    m.tube([(45,7*s,60,.4),(42,9*s,61,1),(39,10*s,61,.2)],'ffc579',7)
    m.tube([(43,6*s,52,2),(34,9*s,52,4),(27,14*s,51,.1)],cream,12)
    m.tube([(55,0,51,.2),(52,3*s,51,.25),(49,5*s,51,.15)],dark,6)


def foot(m,x,y):
    m.body([(0,x+1,y,4,2.6),(1,x+1,y,4.4,2.9),(3,x+1,y,4,2.7),(6,x,y,2,2)],dark,14,2)


def pose(action,t):
    q=t*tau
    wave=sin(q)
    fast=action in ('Run','Escape','Rush')
    moving=fast or action in ('Walk','Stalk','Start','Stop','Turn')
    low=action=='Stalk'
    feeding=action in ('Eat','Drink')
    rest=1 if action=='Rest' else .5+.5*cos(pi*t) if action=='Rise' else 0
    jump=max(0,sin(pi*(t-.15)/.7))**2 if action=='Leap' else 0
    rise=(-2+1.35*sin(2*q)-3*low if moving else .36*wave)-15*rest-5*jump
    neckAngle=2*wave+15*low+17*rest
    tilt=0
    yaw=3*cos(q)
    if feeding:
        rise=-4.5+.45*wave
        neckAngle=112+2*wave
        tilt=53-neckAngle+2*sin(2*q)
    if action=='Scent': yaw=19*wave; neckAngle=11+7*wave
    if action in ('Threat','Defend','Alert'):
        neckAngle=-11+wave*3
        yaw=12*sin(q)
    result={'Spine':(0,0,0,0,0,rise+24*jump),'Chest':(0,0,0),
            'Neck':(0,neckAngle,0),'Head':(0,tilt-neckAngle*.45*(not feeding),yaw),
            'Tail':(0,4*wave+14*rest+12*fast,10*sin(q+.6)+41*rest)}
    for side,k in enumerate('LR'):
        result['Ear'+k]=((side*2-1)*7*max(0,wave)**6,-23*fast-8*rest,5*sin(q+side))
        for j,(top,bend,ankle,width) in enumerate(legs):
            suffix=('Back' if j else 'Front')+k
            dx=lift=0
            if moving:
                phase=(t+side*(.14 if fast else .5)+(0 if j else .54 if fast else .27))%1
                dx,lift=step(phase,71 if fast else 34,.30 if fast else .56,9 if fast else 4)
            dx+=(-1 if j else 1)*(rest*10-jump*8)
            lift+=7*jump
            a,b=angles(top,bend,ankle,(ankle[0]+dx,ankle[1]+lift),rise)
            result['Thigh'+suffix]=(0,a,0)
            result['Shin'+suffix]=(0,b-a,0)
            result['Foot'+suffix]=(0,-b+min(19,lift*1.5),0)
    return result


def animate(rig):
    for name,length in dict(Idle=89,Scent=74,Alert=54,Walk=32,Stalk=50,Run=18,Escape=19,Rush=21,
                            Start=26,Stop=27,Turn=38,Leap=39,Eat=48,Drink=58,Rest=96,Rise=45,
                            Threat=46,Defend=35).items():
        clip(rig,name,length,lambda t:pose(name,t))
