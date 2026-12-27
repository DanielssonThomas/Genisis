"""Upper-body clips. Gesture accents are offset from the gaze and the secondary hand."""
from math import sin,cos,tau
from gestures import pulse,idle
from strides import legs

def arm(p,side,raise_by,bend,open_by=5,twist=0,palm=0):
    k='L' if side>0 else 'R'
    p['Arm'+k]=(side*open_by,-raise_by,0)
    p['Elbow'+k]=(0,-bend,-side*twist)
    p['Hand'+k]=(0,0,-side*palm)

def address(t,style):
    p=idle(t)
    h=pulse(t,.02,.22,.62,.89)
    b=pulse(t,.1,.33,.51,.91)
    late=pulse(t,.21,.45,.58,.96)
    tap=pulse(t,.32,.42,.46,.58)
    p['Chest']=(0,3*h,-4*h)
    if style in ('Offer','Point','Check','Beat','ChopBeat','Welcome'):
        lift,bend,spread,wrist={
            'Offer':(34,40,13,65),'Point':(78,2,12,8),'Check':(35,63,14,-28),
            'Beat':(17,44,6,12),'ChopBeat':(45,34,8,2),'Welcome':(29,43,20,45)}[style]
        side=1 if style in ('Check','Beat','Welcome') else -1
        arm(p,side,lift*b+(12 if style=='ChopBeat' else 4)*tap,10+bend*b-10*tap,4+spread*b,0,wrist*late)
        if style=='Welcome':arm(p,-side,28*late,10+34*late,4+15*late,0,40*late)
        p['Head']=(0,-6*h+8*tap,-6*side*h)
    if style in ('Arc','Shrug','Shield'):
        p['Chest']=(-4*h,-6*h,0)
        p['Head']=(7*h,-3*h,0)
        for side,w in [(-1,b),(1,late)]:
            up,spread=(46,32) if style=='Arc' else (20,22) if style=='Shrug' else (38,0)
            arm(p,side,up*w,10+55*w,4+spread*w,32*w if style=='Shield' else 0,48*w)
    if style=='Fold':
        p['Chest']=(0,-3*h,9*h)
        arm(p,-1,50*b,10+69*b,5+7*b,71*b)
        arm(p,1,39*late,10+49*late,5+7*late,70*late)
    if style=='Stretch':
        arm(p,1,51*b,10+17*late,4+22*b)
        arm(p,-1,26*late,10+15*late,4+23*late)
        p['Chest']=(-5*b,-7*b,0)
    if style=='Cuff':
        arm(p,1,24*b,10+38*b,4,50*b)
        arm(p,-1,38*late,10+24*late,4,39*late)
    return p

def task(t,kind):
    p=idle(t)
    wave=.5-.5*cos(t*tau)
    if kind in ('Scoop','Tend','SetDown','Resting'):
        d=1 if kind=='Resting' else wave
        down=19 if kind=='Resting' else 31
        p['Hips']=(0,0,0,-10*d,0,-down*d)
        p['Chest']=(0,(19 if kind=='Resting' else 45)*d,0)
        p['Head']=(0,9*d,0)
        for side,k in [(1,'L'),(-1,'R')]:
            legs(p,k,10*d,61-down*d)
            arm(p,side,(34 if kind=='SetDown' else 46)*d,10+6*d+(9*side*wave if kind=='Tend' else 0),4,13*d)
    elif kind in ('Cradle','Burden'):
        heavy=kind=='Burden'
        p['Chest']=(0,-7 if heavy else -2,0)
        for side in (-1,1):arm(p,side,32 if heavy else 23,58 if heavy else 63,2,22,55)
    elif kind in ('Hew','Strike','Break'):
        hit=pulse(t,.26,.49,.55,.88)
        wind=pulse(t,0,.22,.24,.49)
        low=kind=='Break'
        p['Chest']=(0,6+(39 if low else 16)*hit-5*wind,13*wind-9*hit)
        p['Head']=(0,9-9*hit,0)
        arm(p,-1,42+23*wind-22*hit,45+12*wind-31*hit,10,9)
        arm(p,1,18+12*hit,25+14*hit,6)
    elif kind in ('Sip','Bite'):
        w=pulse(t,0,.4,.66,1)
        p['Head']=(0,(-12 if kind=='Sip' else 12)*w,-7*w)
        arm(p,-1,72*w,10+91*w,4,49*w,16*w)
        arm(p,1,14*w,10+43*w,5,21*w)
    else:
        p['Chest']=(0,15+4*wave,0)
        p['Head']=(0,20,4*sin(t*tau))
        for side in (-1,1):arm(p,side,28+side*9*wave,43-side*7*wave,3,44)
    return p

gestures=['Offer','Point','Check','Beat','ChopBeat','Welcome','Arc','Shrug','Shield','Fold','Stretch','Cuff']
jobs=['Scoop','Tend','SetDown','Resting','Cradle','Burden','Hew','Strike','Break','Sip','Bite','Make']
library=[(k,48,lambda t,k=k:address(t,k)) for k in gestures]+[(k,36,lambda t,k=k:task(t,k)) for k in jobs]
