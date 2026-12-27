"""One-shot communication and joint clearance studies. Rotations are in rest-space degrees."""
from math import sin,pi,cos

def ease(a,b,t):
    x=max(0,min(1,(t-a)/(b-a)))
    return x*x*(3-2*x)

def pulse(t,a,b,c,d):
    return ease(a,b,t)*(1-ease(c,d,t))

def idle(t):
    b=sin(2*pi*t)
    return {'Chest':(0,b*1.6,0),'Neck':(0,-3-b*1.1,0),'ArmR':(-4,2,0),'ArmL':(4,2,0),
            'ElbowR':(0,-11,0),'ElbowL':(0,-9,0)}

def water(t):
    turn=pulse(t,.02,.22,.59,.78)
    offer=pulse(t,.11,.34,.64,.91)
    wrist=pulse(t,.19,.39,.61,.89)
    beat=pulse(t,.4,.48,.51,.63)
    return {**idle(t),'Head':(3*turn,-7-4*turn+5*beat,-5*turn+3),
            'Chest':(0,-2*offer,-8*offer),'ArmR':(-4-23*offer,-54*offer,-8*offer),
            'ElbowR':(-1,-10-31*offer-9*beat,-6*offer),'HandR':(-12*wrist,5*wrist,-94*wrist)}

def doubt(t):
    check=pulse(t,.12,.32,.49,.79)
    arms=pulse(t,.21,.45,.73,.96)
    over=pulse(t,.145,.41,.79,.999)
    return {**idle(t),'Head':(-9*check,-4+8*check,2+9*check*cos(6*pi*t)),
            'Chest':(-3*check,-6*check,2*check),'ArmR':(-4-5*over,-51*over,23*over,13*over,4*over,6*over),
            'ElbowR':(0,-11-28*over,65*over),'HandR':(5*over,-44*over,11*over),
            'ArmL':(4+5*arms,-44*arms,-17*arms,12*arms,-3*arms,-4.1*arms),'ElbowL':(-4*arms,-9-73*arms,-77*arms),'HandL':(3*arms,-10*arms,10*arms)}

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
    return {**idle(t),'Head':(0,-4+13*pulse(t,.09,.24,.31,.52)+6*pulse(t,.5,.61,.66,.8),6),
            'ArmL':(4,-16*pulse(t,.16,.34,.56,.94),0),'ElbowL':(0,-10-48*pulse(t,.18,.4,.52,.79),0)}

clips=[('Answer',90,nod),('Idle',90,idle),('Indicate',120,water),('Hesitate',120,doubt),('Reach',120,reach)]
