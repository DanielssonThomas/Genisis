"""Centimetre profiles. Reuse Lakeside's Paint, UV and skin writer unchanged."""
from math import sin, cos, pi
from forms import Mesh, V, smooth, blend, linear, rigging


def profile(m, rows, color, n=28):
    # x, centre height, lateral radius, vertical radius
    m.loft(list(smooth(rows, 3)), n, color,
           lambda r,a: V((r.x, max(.05,r.z)*cos(a), r.y+max(.05,r.w)*sin(a))))


def skeleton(spec):
    fore, hind = spec.legs
    hip, shoulder = hind[0], fore[0]
    def mid(xz): return xz[0],0,xz[1]
    bones=[('Root',None,(0,0,0),(0,0,10)),
           ('Spine','Root',mid((0,hip[1])),mid((15,hip[1]))),
           ('Pelvis','Spine',mid(hip),mid(spec.tail)),
           ('Chest','Spine',mid(shoulder),mid(spec.neck)),
           ('Neck','Chest',mid(spec.neck),mid(spec.skull)),
           ('Head','Neck',mid(spec.skull),mid(spec.nose)),
           ('Tail','Pelvis',mid(spec.tail),mid(spec.tip))]
    for s,k in ((1,'L'),(-1,'R')):
        x,y,z=spec.ear
        bones.append(('Ear'+k,'Head',(x,s*y,z),(x-2,s*(y+5),z+10)))
        for j,(top,bend,ankle,width) in enumerate(spec.legs):
            suffix=('Back' if j else 'Front')+k
            a,b,c=[(x,width*s,z) for x,z in (top,bend,ankle)]
            bones.extend([('Thigh'+suffix,'Pelvis' if j else 'Chest',a,b),
                          ('Shin'+suffix,'Thigh'+suffix,b,c),
                          ('Foot'+suffix,'Shin'+suffix,c,(c[0]+8,c[1],3))])
    return rigging(bones)


def coat(spec):
    m=Mesh()
    def trunk(p):
        if p.x<0: return blend('Spine','Pelvis',-p.x/42)
        if spec.__name__=='deer': return blend('Spine','Chest',p.x/30)
        if p.x<spec.neck[0]-12: return blend('Spine','Chest',p.x/(spec.neck[0]-12))
        return blend('Chest','Neck',(p.x-spec.neck[0]+12)/28)
    m.bone=trunk
    profile(m,spec.body,spec.color,36)
    spec.face(m)
    for s,k in ((1,'L'),(-1,'R')):
        spec.details(m,s,k)
        for j,(_,bend,ankle,width) in enumerate(spec.legs):
            suffix=('Back' if j else 'Front')+k
            def limb(p):
                if p.z>ankle[1]+6:
                    return blend('Shin'+suffix,'Thigh'+suffix,.5+(p.z-bend[1])/spec.joint)
                return blend('Foot'+suffix,'Shin'+suffix,.5+(p.z-ankle[1])/12)
            m.bone=limb
            m.body([(z,x,s*width,r,d) for z,x,r,d in spec.sections[j]],spec.leg_color,20,3)
            m.bone='Foot'+suffix
            spec.foot(m,ankle[0],width*s)
    return m


def eye(m,s,xyz,r,angle=46):
    x,y,z=xyz
    m.bone='Head'
    rot=(0,0,s*angle)
    m.oval((x,s*y,z),(r*.62,r,r*1.14),'211611',rot,16)
    m.oval((x+r*.39,s*(y+r*.4),z+r*.43),(r*.20,)*3,'fff3cf',n=10)


def split_hoof(m,x,y,size):
    for side in (-1,1):
        m.body([(a*size,x+b*size,y+side*c*size,w*size,d*size) for a,b,c,w,d in
                [(0,1.3,2,5.4,1.9),(.6,1.3,2,5.7,2),(3,1,1.95,5.3,2.1),
                 (7,-.3,1.55,4,1.9),(8,-.4,1.4,3.3,1.5)]],'39251e',14,2)
