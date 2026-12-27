"""Report principal widths of the approved loft rings during M1 and M3 motion.
Read-only companion to the surface intersection and transform checks.
"""
from pathlib import Path
import math,sys,bpy,numpy as np
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'Tools'/'Lakeside'))
from Deformation import xyz,components

bpy.ops.wm.open_mainfile(filepath=str(root/'Art'/'Motion'/'Generated'/'Mara.blend'))
mesh=bpy.data.objects['Mara']
rig=mesh.parent
rest=xyz(mesh.data)
edges=np.empty(2*len(mesh.data.edges),np.int32)
mesh.data.edges.foreach_get('vertices',edges)
parts=components(mesh.data,edges.reshape(-1,2),rest)
rings={}
for idx,_,points in parts:
    low,high=points[:,2].min(),points[:,2].max()
    # Ring widths and key heights come from Art/Lakeside/settlers.py.
    if abs(low-53)<.01 and abs(high-113)<.01:
        n,levels=24,{'Wrist':70,'Elbow':92,'Arm':103}
    elif abs(low-25)<.01 and abs(high-80)<.01:
        n,levels=24,{'Knee':44,'Thigh':59}
    elif abs(low-6)<.01 and abs(high-36)<.01:
        n,levels=32,{'Ankle':13}
    elif abs(low-99)<.01 and abs(high-125)<.01:
        n,levels=32,{'Shoulder':115}
    else:continue
    for name,height in levels.items():
        section=np.asarray(idx)[abs(points[:,2]-height)<.01]
        assert len(section)==n,(name,len(section))
        rings.setdefault(name,[]).append(section)
assert len(rings)==7 and all(len(pair)==2 for pair in rings.values()),rings.keys()
def widths(points):
    sizes=[]
    for pair in rings.values():
        p=points[pair]
        sizes.append(np.linalg.svd(p-p.mean(axis=1,keepdims=True),compute_uv=False)[:,:2])
    return np.array(sizes)

base=widths(rest)
for group in ('M1','M3'):
    lo,hi={},{}
    step={}
    for clip in bpy.data.actions:
        original=clip.name in ('Answer','Idle','Hesitate','Walk','Reach','Indicate')
        if original!=(group=='M1'):continue
        rig.animation_data.action=clip
        rig.animation_data.action_slot=clip.slots[0]
        prev={}
        for f in range(1,int(clip.frame_range[1])+1):
            bpy.context.scene.frame_set(f)
            p=xyz(mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()).data)
            for name,val in zip(rings,widths(p)/base):
                assert np.isfinite(val).all() and val.min()>0
                lo[name]=min(lo.get(name,(math.inf,)),(float(val.min()),clip.name,f))
                hi[name]=max(hi.get(name,(0,)),(float(val.max()),clip.name,f))
            for joint in ('HandR','HandL','BootR','BootL'):
                current=rig.pose.bones[joint].matrix_basis.to_quaternion()
                if joint in prev:
                    angle=math.degrees(prev[joint].rotation_difference(current).angle)
                    step[joint]=max(step.get(joint,(0,)),(min(angle,360-angle),clip.name,f))
                prev[joint]=current
    for name in rings:print(group,name,'min %.3f %s %d max %.3f %s %d'%(lo[name]+hi[name]))
    for name,peak in step.items():print(group,name,'max local rotation step %.2f degrees %s %d'%peak)
