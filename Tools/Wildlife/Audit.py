"""Reopen the authored rig and sample every native key, including endpoints."""
from pathlib import Path
import bpy,sys,numpy as np
from mathutils import Vector
root=Path(__file__).resolve().parents[2]
out=root/'Saved'/'Wildlife'
name=sys.argv[-1]
sys.path[:0]=[str(root/'Art'/'Wildlife'),str(root/'Art'/'Lakeside')]
sys.dont_write_bytecode=True
from importlib import import_module
spec=import_module(name.lower())
bpy.ops.wm.open_mainfile(filepath=str(root/'Art'/'Wildlife'/(name+'.blend')))
scene=bpy.context.scene
rig=bpy.data.objects['Armature']
model=bpy.data.objects[name+'Coat']
assert scene.unit_settings.scale_length==np.float32(.01) and scene.render.fps==30
assert model.parent==rig and model.data.color_attributes['Paint'] and model.data.uv_layers['Surface']
weights=[{model.vertex_groups[g.group].name:g.weight for g in v.groups} for v in model.data.vertices]
for w in weights:
    assert min(w.values())>=0 and abs(sum(w.values())-1)<.0001 and len(w)<=4
    if any(b.startswith(('Thigh','Shin','Foot')) for b in w):
        assert len({b[-2:] for b in w})==1
def coords(data):
    a=np.empty(3*len(data.vertices),np.float32)
    data.vertices.foreach_get('co',a)
    return a.reshape(-1,3)
base=coords(model.data)
face=np.array([i for i,w in enumerate(weights) if w=={'Head':1}])
assert len(face)>100
edges=np.array([e.vertices[:] for e in model.data.edges])
def lengths(v):
    return np.linalg.norm(v[edges[:,1]]-v[edges[:,0]],axis=1)
edges=edges[lengths(base)>.5]
rest=lengths(base)
scene.render.engine='BLENDER_WORKBENCH'
scene.render.resolution_x=456
scene.render.resolution_y=368
scene.render.resolution_percentage=100
scene.render.film_transparent=False
scene.world=bpy.data.worlds.new('Clay')
scene.world.color=(.5,.46,.39)
scene.view_settings.view_transform='Standard'
scene.view_settings.exposure=.75
shade=scene.display.shading
shade.light='STUDIO'
shade.color_type='VERTEX'
shade.show_specular_highlight=False
shade.show_cavity=True
shade.cavity_type='WORLD'
cam=bpy.data.cameras.new('Diagnostic')
cam.type='ORTHO'
cam.ortho_scale={'Bear':269,'Boar':195,'Deer':238}[name]
scene.camera=obj=bpy.data.objects.new('Review',cam)
scene.collection.objects.link(obj)
ray=Vector((.12,1,.09))
obj.location=Vector((15,0,{'Bear':66,'Boar':47,'Deer':78}[name]))+ray*400
obj.rotation_euler=(-ray).to_track_quat('-Z','Y').to_euler()
shots=['Walk','Run','Eat','Rest','Defend','Leap']
for action in bpy.data.actions:
    rig.animation_data.action=action
    count=int(action.frame_range.y)-1
    worst=0
    low=999
    high=-999
    muzzle=[]
    planted=[]
    for i in range(count+1):
        scene.frame_set(i+1)
        v=coords(model.evaluated_get(bpy.context.evaluated_depsgraph_get()).data)
        assert np.isfinite(v).all()
        head=rig.pose.bones['Head']
        transform=np.array(head.matrix@head.bone.matrix_local.inverted())
        assert np.max(abs(v[face]-base[face]@transform[:3,:3].T-transform[:3,3]))<.002
        muzzle.append(v[face,2].min())
        if action.name in ('Walk','Stalk','Run','Escape','Rush'):
            fast=action.name not in ('Walk','Stalk')
            stride,sprint,offset=spec.motion[:3]
            for j,(_,_,ankle,_) in enumerate(spec.legs):
                for side,k in enumerate('LR'):
                    phase=(i/count+side*(.15 if fast else .5)+(0 if j else .52 if fast else offset))%1
                    stance=.29 if fast else .56
                    if phase>=stance: continue
                    foot=rig.pose.bones['Foot'+('Back' if j else 'Front')+k].head
                    dx=foot.x-ankle[0]-(sprint if fast else stride)*(stance*.5-phase)
                    planted.append((abs(dx),abs(foot.z-ankle[1])))
        length=lengths(v)
        ratio=length/rest
        if ratio.max()>worst:
            e=ratio.argmax()
            worst=ratio[e]
            edge=(i+1,edges[e].tolist(),round(float(rest[e]),3),round(float(length[e]),3),[weights[x] for x in edges[e]])
        low=min(low,v[:,2].min())
        high=max(high,v[:,2].min())
        if action.name in shots and i in [round(count*f) for f in (.1,.35,.5,.75)]:
            scene.render.filepath=str(out/('%s-%d-%03d.png'%(name,shots.index(action.name),i)))
            bpy.ops.render.render(write_still=True)
    if planted:
        print('STANCE',name,action.name,len(planted),'samples max X/Z cm',np.max(planted,axis=0))
    print('AUDIT',name,action.name,count+1,'z',round(float(low),2),round(float(high),2),'face',round(float(min(muzzle)),2),round(float(max(muzzle)),2),'stretch',round(float(worst),3),edge)


# Optional scrubber frames use the saved mesh and the same pigment lighting.
if '--orbit' in sys.argv:
    from math import tau,cos,sin
    rig.animation_data.action=bpy.data.actions['Idle']
    scene.frame_set(1)
    scene.render.resolution_x=720
    scene.render.resolution_y=612
    scene.render.image_settings.file_format='JPEG'
    scene.render.image_settings.quality=93
    cam.ortho_scale={'Bear':232,'Boar':175,'Deer':216}[name]
    folder=out/'Review'/'Orbit'
    folder.mkdir(parents=True,exist_ok=True)
    for i in range(48):
        angle=i*tau/48
        ray=Vector((cos(angle),sin(angle),.14))
        obj.location=Vector((14,0,{'Bear':62,'Boar':44,'Deer':80}[name]))+ray*400
        obj.rotation_euler=(-ray).to_track_quat('-Z','Y').to_euler()
        scene.render.filepath=str(folder/f'{name}{i}.jpg')
        bpy.ops.render.render(write_still=True)
