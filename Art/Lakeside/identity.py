"""Additive rest-space shapes. All garments retain the same 17-bone rig."""
from math import copysign

def ramp(lo,hi,x):
    t=min(1,max(0,(x-lo)/(hi-lo)))
    return t*t*(3-2*t)

def shapes(obj,m):
    obj.shape_key_add(name='Basis')
    body=hasattr(m,'eyes')
    names=['Build','Shoulders','Torso','Bearing']
    if body: names+=['Face','Cut','Blink','Glance','CurlL','CurlR']
    keys={k:obj.shape_key_add(name=k,from_mix=False).data for k in names}
    for i,vert in enumerate(obj.data.vertices):
        x,y,z=vert.co
        w=m.weights[i]
        arm=any(k.startswith(('Arm','Elbow','Hand')) for k in w)
        def delta(name,dx=0,dy=0,dz=0):
            if abs(dx)+abs(dy)+abs(dz)>.001: keys[name][i].co=(x+dx,y+dy,z+dz)
        # Shared with the necklace. Keep shoulder breadth out of the wrists.
        band=ramp(47,76,z)*(1-ramp(103,131,z))
        delta('Build',.108*x*band,.076*y*band if not arm else 0)
        across=ramp(12,31,abs(y))*ramp(83,112,z)*(1-ramp(116,131,z))
        delta('Shoulders',dy=copysign(2.4*across,y))
        delta('Torso',dz=-3.6*ramp(45,76,z)*(1-ramp(90,119,z)))
        delta('Bearing',dx=5.1*ramp(82,163,z))
        if not body: continue
        jaw=ramp(125,142,z)*(1-ramp(147,171,z))
        delta('Face',1.64*jaw*ramp(2,20,x),-.124*jaw*y,-2.62*jaw)
        if not arm and ('Hips' in w or 'Chest' in w):
            flare=(1-ramp(63,88,z))*ramp(45,60,z)
            delta('Cut',.095*x*flare,.12*y*flare,-4.8*flare)
        if i in m.eyes:
            delta('Blink',.08,0,(149.7-z)*.876-.38+.105*(abs(y)-8.6)**2)
            delta('Glance',-.31*copysign(1,y),.76,.18)
        if arm and z<62 and abs(y)>16:
            bend=ramp(62,51,z)
            delta('CurlL' if y>0 else 'CurlR',-.42*bend,-copysign(3.2*bend,y),2.52*bend)
    for key in obj.data.shape_keys.key_blocks:
        if key.name!='Basis': key.value=0.
    return obj
