"""Forward-facing quadruped clips. Solve both links against an ankle path in cm."""
from math import sin, cos, pi, tau, acos, atan2, degrees
from forms import V, clip


def angles(top, bend, ankle, target, rise):
    a,b,c=map(V,(top,bend,ankle))
    u,v=b-a,c-b
    d=V(target)-a-V((0,rise))
    l,r=u.length,v.length
    size=min(d.length,l+r-.01)
    def angle(t): return atan2(t.y,t.x)
    sign=1 if u.x*v.y-u.y*v.x>0 else -1
    first=angle(d)-sign*acos(max(-1,min(1,(l*l+size*size-r*r)/(2*l*size))))
    second=first+sign*acos(max(-1,min(1,(size*size-l*l-r*r)/(2*l*r))))
    return [(degrees(angle(old)-new)+180)%360-180 for old,new in ((u,first),(v,second))]


def step(t,length,stance,lift):
    if t<stance: return length*(stance*.5-t),0
    f=(t-stance)/(1-stance)
    return length*(stance*(f*f*(3-2*f)-.5)-(1-stance)*f*(1-f)*(1-2*f)),lift*sin(pi*f)**2


def pose(spec,act,t):
    bear=spec.__name__=='bear'
    deer=spec.__name__=='deer'
    stride,sprint,offset,drop,reach,tilt=spec.motion
    q=t*tau
    wave=sin(q)
    fast=act in ('Run','Escape','Rush')
    travel=fast or act in ('Walk','Stalk','Start','Stop','Turn')
    feeding=act in ('Eat','Drink')
    rest=1 if act=='Rest' else .5+.5*cos(pi*t) if act=='Rise' else 0
    push=sin(pi*t)**4 if act=='Defend' else 0
    jump=max(0,sin(pi*(t-.15)/.70))**2 if act=='Leap' else 0
    start=act=='Start'
    stop=act=='Stop'
    nod=wave*2
    neck=nod
    head=-nod*.6
    look=3*cos(q)
    chest=wave*.8
    rise=.45*wave
    if travel:
        rise=(-3.5+3*sin(2*q-.7)) if fast else -1.6+1.4*sin(2*q)
        chest=(3 if fast else 1.8)*sin(2*q+.8)
        neck=(12 if act in ('Rush','Stalk') else -7 if act=='Escape' else 2)+chest
        head=-chest*.7+2*sin(2*q-.6)
        if act=='Stalk': rise-=4
        if act=='Turn': look=28*sin(pi*t)
        if start or stop: rise-=3*sin(pi*t)
    elif feeding:
        rise=-drop+.55*wave
        chest=5
        neck=reach-chest+(2 if act=='Drink' else 4)*wave
        head=tilt-neck-chest+(1 if act=='Drink' else 5)*sin(q*2)
        look=(2 if act=='Drink' else 8)*cos(q)
    elif act in ('Alert','Threat','Defend'):
        chest=-4-6*push
        neck=-10+(19 if not bear and act!='Alert' else 0)+nod
        head=5+push*10
        rise=-2+wave
        look=8*sin(q)
        if not bear and not deer:
            neck+=13-31*push
            head-=7*push
            rise-=3*sin(pi*t)**2
    elif act=='Scent':
        look=19*wave
        neck=7+7*cos(q)
        head=4*sin(q*2)
    elif act=='Leap':
        rise=-6*sin(pi*t)**2
        chest=-9*wave
        neck=5*wave
    rise-=(31 if bear else 19 if not deer else 3)*rest
    neck+=(44 if deer else 14)*rest
    if deer: look+=21*rest
    state={'Spine':(0,0,0,0,0,rise+28*jump),'Chest':(0,chest,0),
           'Neck':(0,neck,0),'Head':(0,head,look),
           'Tail':(0,12*wave-(38 if deer and fast else 0),(9 if bear else 25)*sin(2*q+.6))}
    for side,k in enumerate('LR'):
        twitch=max(0,sin(q+side*2))**8
        state['Ear'+k]=((side*2-1)*twitch*13,(-22 if fast else -4)+8*twitch,5*wave)
        for j,(top,bend,ankle,width) in enumerate(spec.legs):
            suffix=('Back' if j else 'Front')+k
            dx=lift=0
            if travel:
                phase=(t+side*(.15 if fast else .5)+(0 if j else .52 if fast else offset))%1
                dx,lift=step(phase,sprint if fast else stride,.29 if fast else .56,15 if fast else 8)
                if start or stop:
                    amount=t if start else 1-t
                    dx*=amount
                    lift*=amount
            if not j and not side and bear:
                dx+=43*push
                lift+=44*push
            if j and deer:
                dx-=27*push
                lift+=24*push
            lift+=12*jump
            dx+=(-1 if j else 1)*((0 if deer else rest*13)-jump*14)
            if deer and j and side:
                dx+=14*rest
                lift+=3*rest
            a,b=angles(top,bend,ankle,(ankle[0]+dx,ankle[1]+lift),rise)
            state['Thigh'+suffix]=(0,a-(0 if j else chest),0)
            state['Shin'+suffix]=(0,b-a,0)
            state['Foot'+suffix]=(0,-b+min(25,lift*1.35),0)
    return state


def author(spec,rig):
    frames=dict(Idle=99,Scent=81,Alert=54,Walk=36,Run=21,Stalk=54,Escape=22,
                Start=32,Stop=33,Turn=40,Leap=39,Eat=51,Drink=66,Rest=96,Rise=45,
                Threat=47,Defend=35,Rush=24)
    if spec.__name__=='deer': del frames['Rush']
    for name,length in frames.items():
        clip(rig,name,length,lambda t:pose(spec,name,t))
    import bpy
    rig.animation_data.action=bpy.data.actions['Idle']
    bpy.context.scene.frame_end=frames['Idle']+1
    bpy.context.scene.frame_set(1)
