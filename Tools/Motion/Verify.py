"""Read-only comparison of delivered action scenes to the 35-object art pin."""
from pathlib import Path
import bpy,sys,numpy as np
root=Path(__file__).resolve().parents[2]
art=root/'Art'
sys.path[:0]=[str(art/'Lakeside'),str(art/'Motion'),str(root/'Tools'/'Lakeside')]
import Inspect,Deformation,strides,hands,dialogue,handling
library={'Mara':strides.people+hands.library,'Hare':strides.hares}
all_names={label for clips in library.values() for label,_,_ in clips}
packages={p.stem for p in (root/'Content'/'Art'/'Motion').glob('*.uasset')}
assert all_names==packages,(all_names-packages,packages-all_names)
extras={'Dialogue':dialogue.library,'Handling':handling.library}
expected={label for clips in extras.values() for label,_,_ in clips}
delivered={p.stem for p in (root/'Content'/'Art'/'Expression').glob('*.uasset')}
assert expected==delivered,(expected-delivered,delivered-expected)
scenes=[('Generated',name,clips) for name,clips in library.items()]
scenes.extend((batch,'Mara',clips) for batch,clips in extras.items())
for batch,name,clips in scenes:
    approved=Inspect.scene(art/'Lakeside'/(name+'.blend'),True)
    current=Inspect.scene(art/'Motion'/batch/(name+'.blend'),True,{key for key,_,_ in clips})
    drift=[key for key in approved if current.get(key)!=approved[key]]
    assert not drift,drift
    mesh=bpy.data.objects[name]
    rig=mesh.parent
    data=mesh.data
    xyz=Deformation.xyz
    base=xyz(data)
    weights=[{mesh.vertex_groups[g.group].name:g.weight for g in v.groups} for v in data.vertices]
    assert all(1<=len(w)<=4 and min(w.values())>=0 for w in weights)
    hare=name=='Hare'
    if hare:
        core=[i for i,w in enumerate(weights) if set(w)<=set(['Spine','Chest']) and base[i,2]<17]
        assert len(core)>40
    else:
        core=[i for i,w in enumerate(weights) if w.get('Head',0)>.999]
    samples=0
    peak=0
    def links():
        return {b.name:b.matrix.copy() for b in rig.pose.bones}
    for key,count,_ in clips:
        a=bpy.data.actions[key]
        rig.animation_data.action=a
        rig.animation_data.action_slot=a.slots[0]
        assert tuple(a.frame_range)==(1,count+1)
        contact={}
        for f in range(count+1):
            bpy.context.scene.frame_set(1+f)
            points=xyz(mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()).data)
            assert np.isfinite(points).all()
            m=links()
            assert all(abs(v.determinant()-1)<.001 for v in m.values())
            assert (m['Root'].translation.length<.001)
            for b in rig.pose.bones:
                if b.name.startswith(('Hips','Spine')): continue
                assert b.location.length<.001
            # Rigid head and hair, or low abdominal volume, after subtracting the parent motion.
            bone='Spine' if hare else 'Head'
            inv=np.array(rig.data.bones[bone].matrix_local @ m[bone].inverted())
            rest=points[core]@inv[:3,:3].T+inv[:3,3]
            error=float(np.linalg.norm(rest-base[core],axis=1).max())
            peak=max(peak,error)
            assert error<(2 if hare else .01),(name,key,f,error)
            if hare: assert points[:,2].min()>-.05,(key,f)
            if key in ['Pace','Creep','Dash']:
                stride,stance={'Pace':(96,.5),'Dash':(139,.37),'Creep':(73,.59)}[key]
                for side,offset in [('L',0),('R',.5)]:
                    u=(f/count+offset)%1
                    if u>stance:continue
                    ankle=m['Boot'+side].translation
                    residual=ankle.x-stride*(stance*.5-u)
                    assert abs(residual)<.8 and abs(ankle.z-12)<.02,(key,f,residual,ankle.z)
                    contact.setdefault(side,[]).append(residual)
            samples+=1
        if contact:print('Stance X max absolute residual cm',key,max(abs(x) for v in contact.values() for x in v))
    print('PASS',name,len(clips),'actions',samples,'frames, protected geometry, rig, paint, weights, transform and core residual cm',peak,flush=True)
