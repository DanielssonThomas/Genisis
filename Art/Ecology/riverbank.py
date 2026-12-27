"""Original riparian families, centimetres. Wrapped boughs and Paint from Lakeside."""
from math import sin, cos, pi
from random import Random
from forms import Mesh, V, linear
from leaves import bough, radial, blade


def tree(willow, seed):
    m = Mesh()
    rng = Random(seed)
    bark = '74523a' if willow else 'ebdfbf'
    palette = ['547f40','719542','819e42','9ab349'] if willow else ['548541','73a040','92b547','afbf4c']
    lean = rng.uniform(-18,20)
    h = (315 if willow else 515)+lean
    def axis(t):
        return V((lean*t+sin(t*6)*6, t*t*12, t*h))
    def pigment(p,a,j):
        if not willow and (p.z<24 or (j%4==1 and sin(j*1.72+3*a)>.47)):
            return '574838'
        return linear(bark,.85+.14*sin(4*a+p.z*.012))
    m.tube([(*axis(i/16),(24 if willow else 14)*(1-i/17)) for i in range(-1,17)],pigment,11,1)
    for i in range(6):
        a=i*2.4
        m.tube([(*radial(a,40,-9),4),(*radial(a,16,6),10),(*axis(.17),8)],bark,6,2)
    for i in range(13):
        t=.23+i*.055
        a=i*2.39996+rng.uniform(-.28,.28)
        start=axis(t)
        radius=(167 if willow else 106)*(1-.67*t**3)*rng.uniform(.8,1.14)
        elbow=start+radial(a-.22,radius*.53,84 if willow else 61)
        end=start+radial(a,radius,103 if willow else 97)
        m.tube([(*start,9 if willow else 6),(*elbow,4),(*end,1.4)],bark,7,2)
        for k in range(4):
            angle=a+(k-1.6)*.69
            p=elbow.lerp(end,.22+.18*k)
            color=palette[min(3,(i+k%2)//4)]
            length=rng.uniform(47,76)
            bough(m,p,angle,length,31 if willow else 33,rng.uniform(-28,17),color,True)
            tip=p+radial(angle,length*.76,5)
            if willow:
                # A curved pendant blade with a central crease and ragged lower edge.
                for j in range(3):
                    aim=angle+(j-1)*.52
                    base=tip+radial(aim,4+j*5)
                    fall=min(base.z-27,rng.uniform(100,204))
                    def curtain(row,b):
                        u,w=row
                        return base+radial(aim,35*sin(u*2.55)+4*w*sin(b),-fall*u)+radial(aim+pi/2,w*15*cos(b))
                    m.loft([(0,.65),(.31,1),(.61,.74),(.83,.51),(1,.02)],6,
                           lambda q,b,n:linear(color,.88+.14*sin(b)-.08*n),curtain)
            else:
                for j in range(3):
                    bough(m,tip,angle+(j-1)*.95,rng.uniform(28,48),19,rng.uniform(-15,27),palette[min(3,i//4+1)])
    return m


def patch(fungi):
    m=Mesh()
    rng=Random(403+fungi)
    for j in range(13):
        p=radial(j*2.4,rng.uniform(4,44),-2)
        h=rng.uniform(15,35)
        if fungi:
            m.tube([(*p,3),(*(p+V((1,1,h))),2)],'e4cfa2',7,1)
            m.body([(h+z,p.x+1,p.y+1,r,r*.94) for z,r in [(-3,4),(-2,10),(0,11),(4,7),(6,1)]],
                   lambda v,a,k:'fbd699' if k<2 else 'b44f28',10,1)
        else:
            for i in range(6):
                blade(m,p,i*1.05,22,6,h+9,21,'609653')
            m.tube([(*p,1),(*(p+V((0,0,h+17))),.5)],'65934a',5,1)
            for i in range(6):
                m.oval(p+radial(i*2.4,2,h+i*3),(2.6,2.6,3),'c89de3' if i<4 else 'fee7ed',n=6)
    return m
