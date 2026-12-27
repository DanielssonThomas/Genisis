"""Read the published scenes in the current Blender and compare with native saves.
-- <published-directory> <native-directory> [convert] [people|hare]
No generator or modelling operations. Conversion only writes to a new directory.
"""
from pathlib import Path
import bpy, hashlib, json, sys
import numpy as np

def digest(value):
    return hashlib.sha256(json.dumps(value,separators=(',',':'),allow_nan=False).encode()).hexdigest()

def array(items,key,n,kind=np.float32):
    buf=np.empty(n*len(items),dtype=kind)
    items.foreach_get(key,buf)
    return hashlib.sha256(buf.tobytes()).hexdigest()

def matrix(m):
    return tuple(tuple(r) for r in m)

def scene(path,native,extra=frozenset()):
    bpy.ops.wm.open_mainfile(filepath=str(path),load_ui=False)
    assert bpy.app.version[:2]>=(5,3)
    assert bpy.data.version[:2]==(bpy.app.version[:2] if native else (4,3)),bpy.data.version
    world=bpy.context.scene
    rig=bpy.data.objects['Armature']
    animal=path.stem=='Hare'
    assert len(rig.data.bones)==(12 if animal else 17)
    assert {a.name for a in bpy.data.actions}==extra | ({'Listen','Crouch','Bound'} if animal else
           {'Walk','Reach','Idle','Answer','Hesitate','Indicate'})
    record={'rest':digest([(b.name,b.parent.name if b.parent else '',b.use_deform,b.use_connect,
          tuple(b.head_local),tuple(b.tail_local),matrix(b.matrix_local)) for b in rig.data.bones]),
          'scene':digest([world.render.fps,world.render.fps_base,world.unit_settings.scale_length,matrix(rig.matrix_world)])}
    for obj in world.objects:
        if obj.type!='MESH': continue
        data=obj.data
        assert obj.parent==rig and len(obj.modifiers)==1 and obj.modifiers[0].object==rig
        assert not data.shape_keys and all(abs(sum(g.weight for g in v.groups)-1)<1e-5 for v in data.vertices)
        record[obj.name+'/geometry']=digest([matrix(obj.matrix_local),matrix(obj.matrix_parent_inverse),
            array(data.vertices,'co',3),array(data.edges,'vertices',2,np.int32),
            array(data.loops,'vertex_index',1,np.int32),array(data.polygons,'loop_total',1,np.int32),
            [(p.use_smooth,p.material_index) for p in data.polygons]])
        record[obj.name+'/weights']=digest([[g.name for g in obj.vertex_groups],
            [[(g.group,g.weight) for g in v.groups] for v in data.vertices]])
        record[obj.name+'/paint']=digest([[m.name for m in data.materials],
            array(data.color_attributes['Paint'].data,'color',4),array(data.uv_layers['Surface'].data,'uv',2)])
    def value(s):
        v=getattr(s,'default_value',None)
        if isinstance(v,(float,int,str)) or v is None: return v
        return tuple(v)
    for m in bpy.data.materials:
        if not m.node_tree: continue
        nodes=[(n.name,n.type,getattr(n,'layer_name',''),[(s.identifier,value(s)) for s in n.inputs]) for n in m.node_tree.nodes]
        links=[(l.from_node.name,l.from_socket.identifier,l.to_node.name,l.to_socket.identifier) for l in m.node_tree.links]
        record['material/'+m.name]=digest([nodes,links])
    for a in bpy.data.actions:
        bag=a.layers[0].strips[0].channelbag(a.slots[0])
        record[a.name+'/keys']=digest([(c.data_path,c.array_index,c.extrapolation,
            [(tuple(k.co),tuple(k.handle_left),tuple(k.handle_right),k.interpolation) for k in c.keyframe_points])
            for c in bag.fcurves])
        rig.animation_data.action=a
        rig.animation_data.action_slot=a.slots[0]
        samples=[]
        for frame in range(1,int(a.frame_range[1])+1):
            world.frame_set(frame)
            samples.append([matrix(b.matrix) for b in rig.pose.bones])
        record[a.name+'/poses']=digest(samples)
    return record

if __name__=='__main__':
    args=sys.argv[sys.argv.index('--')+1:]
    original,target=map(lambda d:Path(d).resolve(),args[:2])
    if 'convert' in args[2:]:
        assert original!=target and not target.exists()
        target.mkdir(parents=True)
    for name in ['Mara','Finn','Linn','Birch','MaraWinter','FinnWinter','Hare']:
        if ('hare' in args[2:] and name!='Hare') or ('people' in args[2:] and name=='Hare'): continue
        source=original/(name+'.blend')
        dest=target/source.name
        if 'convert' in args[2:]:
            bpy.ops.wm.open_mainfile(filepath=str(source),load_ui=False)
            bpy.ops.wm.save_as_mainfile(filepath=str(dest),compress=True,copy=True)
        a=scene(source,False)
        b=scene(dest,True)
        changed=[k for k in set(a)|set(b) if a.get(k)!=b.get(k)]
        assert not changed,(name,changed)
        print('IDENTICAL',name,bpy.app.version_string,digest(a),len(a),'checks',flush=True)
