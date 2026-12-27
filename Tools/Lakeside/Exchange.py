"""Check both moving speakers in the clearing. Use the same time and yaw as Grove."""
from pathlib import Path
import bpy
from math import sin,cos,pi,radians,floor
from mathutils import Matrix
from mathutils.bvhtree import BVHTree

folder=Path(__file__).resolve().parents[2]/'Art'/'Lakeside'
bpy.ops.wm.read_factory_settings(use_empty=True)
def load(name,clip,yaw,scale,y):
    with bpy.data.libraries.load(str(folder/(name+'.blend'))) as (src,dst):
        dst.objects=[name,'Armature']
        dst.actions=[clip]
    actor,rig=dst.objects
    for ob in (actor,rig): bpy.context.collection.objects.link(ob)
    rig.animation_data.action=dst.actions[0]
    groups={g.index for g in actor.vertex_groups if g.name.startswith(('Arm','Elbow','Hand'))}
    ids=[v.index for v in actor.data.vertices if any(g.group in groups and g.weight>.01 for g in v.groups)]
    indices={v:i for i,v in enumerate(ids)}
    faces=[[indices[i] for i in p.vertices] for p in actor.data.polygons if all(i in indices for i in p.vertices)]
    assert len(faces)>1000 and rig.animation_data.action_slot
    transform=Matrix.Translation((0,y,0))@Matrix.Rotation(radians(yaw),4,'Z')@Matrix.Diagonal((scale,-scale,scale,1))
    scene=bpy.context.scene
    def pose(t,phase,i):
        keys=actor.data.shape_keys.key_blocks
        reach=sin(pi*phase)**2
        keys['CurlL'].value=.29+.16*sin(t*2.7+i)-.12*reach
        keys['CurlR'].value=max(0,.28+.15*sin(t*3.3-i)-.21*reach)
        frame=1+phase*120
        scene.frame_set(floor(frame),subframe=frame-floor(frame))
        data=actor.evaluated_get(bpy.context.evaluated_depsgraph_get()).data.vertices
        return [transform@data[v].co for v in ids]
    return pose,faces
a,fa=load('Mara','Indicate',224,.968,61)
b,fb=load('Finn','Hesitate',136,1.035,-61)
fail=[]
gap=122
for frame in range(111):
    t=frame/30.
    p=a(t,min(1,t/3.64),0)
    q=b(t,t/4.94,1)
    clearance=min(v.y for v in p)-max(v.y for v in q)
    gap=min(gap,clearance)
    if clearance>0: continue
    left=BVHTree.FromPolygons(p,fa)
    for dz in range(-6,7):
        right=BVHTree.FromPolygons([(v.x,v.y,v.z+dz) for v in q],fb)
        if left.overlap(right): fail.append((frame,dz))
print('EXCHANGE 111 samples, minimum Y separation',gap,'intersection frames and offsets',fail,flush=True)
assert not fail
