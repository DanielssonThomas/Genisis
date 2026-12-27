"""One-shot communication and joint clearance studies. Rotations are in rest-space degrees."""
from math import sin,pi,cos

def ease(a,b,t):
    x=max(0,min(1,(t-a)/(b-a)))
    return x*x*(3-2*x)

def pulse(t,a,b,c,d):
    return ease(a,b,t)*(1-ease(c,d,t))

def idle(t):
    b=sin(2*pi*t)
    drift=.5-.5*cos(2*pi*t)
    return {'Hips':(0,0,0,0,1.15*b,-.38*drift),'ThighL':(-1.07*b,0,0),'ThighR':(-1.07*b,0,0),
            'BootL':(1.07*b,0,0),'BootR':(1.07*b,0,0),
            'Chest':(-.9*b,b*1.55,1.1*drift),
            'Neck':(.6*b,-3-b*1.1,0),'Head':(.94*drift,-4+.95*b,2.4*b),
            'ArmR':(-4,1.42*b,0),'ArmL':(4,-1.2*b,0),
            'ElbowR':(0,-11,0),'ElbowL':(0,-9,0)}

def water(t):
    turn=pulse(t,.02,.22,.59,.78)
    offer=pulse(t,.11,.34,.64,.91)
    wrist=pulse(t,.19,.39,.61,.89)
    beat=pulse(t,.4,.48,.51,.63)
    rise=sin(2*pi*t)
    return {**idle(t),'Head':(3*turn,-4-6*turn+5*beat,-5*turn+3*rise),
            'Chest':(rise,-2*offer+rise,-8*offer),'ArmR':(-4-23*offer,-54*offer,-8*offer),
            'ElbowR':(-1,-10-31*offer-9*beat,-6*offer),'HandR':(-10*wrist-6*beat,5*wrist+6*beat,-81*wrist-12*beat)}

def doubt(t):
    check=pulse(t,.12,.32,.49,.79)
    arms=pulse(t,.205,.448,.69,.932)
    over=pulse(t,.14,.407,.796,.995)
    return {**idle(t),'Head':(-9*check,-4+8*check,6*check*cos(5*pi*t)),
            'Chest':(-2*check,-5*check+.97*sin(2*pi*t),2*check),'ArmR':(-4-5*over,-51*over,23*over,14*over,4*over,8.35*over),
            'ElbowR':(0,-11-28*over,65*over),'HandR':(5*over,-42*over,8*over),
            'ArmL':(4+5*arms,-44*arms,-17*arms,15*arms,-3*arms,-3.95*arms),'ElbowL':(-4*arms,-9-73*arms,-77*arms),'HandL':(3*arms,-10*arms,10*arms)}

def reach(t):
    bend=pulse(t,.02,.15,.26,.45)
    lift=pulse(t,.52,.67,.83,.98)
    pose={'Hips':(0,0,0,-6*bend,0,-17*bend),'Chest':(0,21*bend-8*lift,0),
          'Head':(0,-20*lift-10*bend,0)}
    for s,k in ((1,'L'),(-1,'R')):
        pose.update({'Arm'+k:(s*(5+14*lift),-32*bend-146*lift,0),'Elbow'+k:(0,-8-17*lift,0),
                     'Thigh'+k:(0,-52*bend,0),'Shin'+k:(0,89*bend,0),'Boot'+k:(0,-37*bend,0)})
    return pose

def nod(t):
    return {**idle(t),'Head':(0,-4+13*pulse(t,.09,.24,.31,.52)+6*pulse(t,.5,.61,.66,.8),6*pulse(t,.01,.24,.63,.97)),
            'HandL':(4*pulse(t,.2,.4,.46,.91),0,17*pulse(t,.22,.46,.55,.86)),
            'ArmL':(4,-16*pulse(t,.16,.34,.56,.94),0),'ElbowL':(0,-10-48*pulse(t,.18,.4,.52,.79),0)}

clips=[('Answer',90,nod),('Idle',90,idle),('Indicate',120,water),('Hesitate',120,doubt),('Reach',120,reach)]
