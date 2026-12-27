"""Hand silhouettes, continuous sleeve caps and curved leather lasts."""
from forms import *

def arm_skin(p,k,d):
    if p.z>112: return blend('Chest','Arm'+k,(abs(p.y)-15-d*.5)/11)
    if p.z<75: return blend('Hand'+k,'Elbow'+k,(p.z-65)/9)
    return blend('Elbow'+k,'Arm'+k,(p.z-85)/14)

def hand(m,skin,d,s,k):
    y=s*(30+d)
    clay=Mesh()
    clay.body([(59,4.7,y,4.9,1.9),(61.5,4.6,y,5.9,3.0),(65,4.5,y,5.1,3.65),
               (69.5,4,y,4.1,3.8),(74,3.3,y,4.9,4.5),(83,2,s*(29+d),6.45+d*.28,6.25+d*.27),
               (92,0,s*(29+d),6.45+d*.31,6.21+d*.3),(100,0,s*(28+d),6.3+d*.28,6.1+d*.28),
               (101.5,0,s*(28+d),4,4)],skin,28)
    # From the little finger to the index. The resting palm curls slightly inward.
    for i,(dx,length) in enumerate([(-4.17,5.15),(-1.45,6.94),(1.42,7.7),(4.16,7.05)]):
        x=4.7+dx
        t=length
        width=1.14 if not i else 1.32
        clay.tube([(x,y,62.3,1.5),(x+.06*dx,y,59.7,width+.14),
                   (x+.11*dx,y-s*.77,60-.6*t,width),
                   (x+.14*dx,y-s*(2.33-.22*i),60-t,1.04),(x+.14*dx,y-s*(2.86-.26*i),59.45-t,.4)],skin,12)
    clay.tube([(7,y,66,2.4),(9.5,y-2*s,64.7,2.3),(11.3,y-3.1*s,62.8,1.74),
               (12.2,y-4.85*s,60.9,1.35),(12.2,y-5.3*s,60.4,.51)],skin,16)
    m.bone=lambda p:arm_skin(p,k,d)
    m.zone=.5
    m.sculpt(clay,.47,lambda p,n:linear(skin,.91+.08*n.z+.05*cos(.19*p.z)),.19,3)
    m.zone=1.

def tunic(m,d,hem,cloth,edge,garment):
    clay=Mesh()
    profile=[(hem,0,0,20+d,25+d),(hem+2,0,0,20.4+d,25.3+d),(76,0,0,18+d,22+d),
            (88,0,0,14.4+d,18.3+d),(94,0,0,14.5+d,18.6+d),(96,0,0,15.4+d,19.5+d),
            (100,0,0,15+d,19+d),(111,1,0,17.8+d,21.5+d),
            (119,0,0,16+d,24+d),(124,0,0,13+d*.4,20+d),(127,0,0,9,10)]
    def cut(row,a):
        z,x,y,w,h=row
        fold=(.35*sin(10*a+.08*z)+.27*cos(7*a-.19*z))*min(1,abs(z-93)/10)*min(1,(z-hem)/5)
        return V((x+(w+fold)*cos(a),y+(h+fold)*sin(a),z+.34*cos(a*7)))
    clay.loft(list(smooth(profile,4)),56,cloth,cut)
    def cap(p):
        # The lower sleeve follows the cuff. Across the deltoid it eases back to
        # the collar, leaving the side of the shirt free to slide underneath.
        across=min(1,max(0,(abs(p.y)-12-d*.48)/18))
        top=min(1,max(0,(p.z-105)/18))
        w=1-top*(1-across*.68)
        return blend('Chest','ArmL' if p.y>0 else 'ArmR',w)
    def weight(p):
        if p.z<105: return garment(p)
        w=min(1,max(0,(abs(p.y)-12-d*.48)/16))
        w*=min(1,max(0,(p.z-105)/16))*.67
        return blend('Chest','ArmL' if p.y>0 else 'ArmR',w)
    def dye(p,n):
        a=atan2(p.y,p.x)
        dye=.95+.05*sin(11*a+p.z*.1)+.03*cos(17*a-p.z*.17)+.052*n.z
        dye-=.17*exp(-((p.z-92)/5)**2)
        return linear(cloth,dye)
    m.bone=weight
    m.zone=.25
    m.sculpt(clay,.87,dye,.29,5)
    m.bone=cap
    for s in (-1,1):
        # The sleeve has a curved armscye and a little ease above the rolled edge.
        def sleeve(row,a):
            z,y,w,h=row
            pinch=1-(.062+.035*cos(a*3))*exp(-((z-104)/2.3)**2)
            return V((cos(a)*w*pinch,s*y+h*sin(a)*pinch,z+.3*cos(4*a)))
        rows=[(99,28+d,8+d*.5,7.88+d*.47),(101,28+d,8.7+d*.5,8.5+d*.47),
              (104,27.4+d,9+d*.45,8.7+d*.38),(111,25.6+d,9.52+d*.44,9.24+d*.27),
              (117,23.3+d,9.76+d*.44,9.2+d*.23),(121,21+d,8.67+d*.38,8.4+d*.2),
              (123.9,18+d*.85,6.9,6.7),(124.52,15+d*.61,3.8,4.2),(124.7,14+d*.5,.6,1)]
        m.loft(list(smooth(rows,4)),40,lambda p,a,j:linear(cloth,.91+.046*sin(8*a+p.z*.23)+.09*sin(pi*j/32)),sleeve)
    m.zone=1.
    for s in (-1,1):
        m.tube([(2,s*11,126.7,.32),(2,s*(18+d),125.05,.32),(2,s*(24+d),123.15,.30),
                (2,s*(29+d),120.5,.28),(1,s*(32+d),115,.15)],edge,8)
    m.bone=garment
    m.body([(hem-.65,0,0,20.1+d,25.1+d),(hem+.3,0,0,20.7+d,25.7+d),(hem+1.35,0,0,20.5+d,25.6+d)],edge,56,wave=.34)
    for a in range(0,84,2):
        def stitch(i):
            t=i*tau/84
            return ((20.82+d)*cos(t),(25.82+d)*sin(t),hem+.52+.34*cos(7*t),.105)
        m.tube([stitch(a),stitch(a+1)],'AE834C',5,1)

def boots(m,s,k,leather):
    def hide(p,a,j):
        return linear('70412A',.75+.16*cos(a*2)+.07*sin(3*a+p.z*.29)+min(1,p.z*.07)*.18)
    m.bone=lambda p:blend('Boot'+k,'Shin'+k,(p.z-9)/12)
    m.body([(6,0,12*s,8,7.5),(13,0,12*s,8.2,7.6),(16,0,12*s,8.8,8.2),
            (19,0,12*s,8.1,7.6),(29,1,12*s,9.4,8.7),(34,1,12*s,9.8,9.1)],hide,32,wave=.5)
    m.body([(29,1,12*s,9.7,9.3),(30,1,12*s,10.5,9.9),(34.5,1,12*s,10.7,10.2),
            (35.7,1,12*s,10.1,9.6),(35.9,1,12*s,8.9,8.6)],leather,32,wave=.29)
    m.tube([(-5,17.6*s,9,.34),(-6,17*s,18,.4),(-5,19*s,30,.43)],'A16B3D')
    m.bone='Boot'+k
    def last(row,a):
        z,x,w,d=row
        return V((x+w*cos(a),12*s+d*(1+.1*cos(a))*sin(a),z))
    m.loft(list(smooth([(0,5,13.4,8.1),(.62,5,14.3,8.8),(2.6,5,14.2,8.9),(3,5,13.7,8.5)])),36,'35221D',last)
    m.loft(list(smooth([(2.95,5,14.1,8.85),(3.45,5,14.27,8.91),(4.1,5,13.72,8.66)])),36,'966038',last)
    m.loft(list(smooth([(3.7,5,13.8,8.6),(6,5,13.8,8.61),(10,4,12,8.15),
                       (14,0,8.3,7.6),(16,0,6,6)])),36,hide,last)
