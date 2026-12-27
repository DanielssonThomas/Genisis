"""Ring lofts in centimetres. X forward, Z up. Paint and weights live on the editable mesh."""
from math import *
from mathutils import Vector as V, Euler, Quaternion
import bpy

def linear(c, gain=1):
    if isinstance(c,tuple): return c
    return tuple(min(1,((v/255+.055)/1.055)**2.4*gain) for v in bytes.fromhex(c))+(1.,)

def blend(a,b,t):
    t=min(1,max(0,t))
    return {a:1-t,b:t}

def smooth(rows,steps=3):
    a=[V(row) for row in rows]
    for i in range(len(a)-1):
        p,q,r,s=a[max(i-1,0)],a[i],a[i+1],a[min(i+2,len(a)-1)]
        for j in range(steps):
            t=j/steps
            yield .5*(2*q+(r-p)*t+(2*p-5*q+4*r-s)*t*t+(3*q-p-3*r+s)*t*t*t)
    yield a[-1]

class Mesh:
    def __init__(self):
        self.pts=[]; self.faces=[]; self.paint=[]; self.weights=[]; self.uv=[]
        self.bone='Root'
        self.zone=1.

    def point(self,p,col,uv):
        w=self.bone(p) if callable(self.bone) else self.bone
        self.weights.append({w:1} if isinstance(w,str) else w)
        self.pts.append(p); self.paint.append((*linear(col)[:3],self.zone)); self.uv.append(uv)
        return len(self.pts)-1

    def loft(self,rows,n,col,shape,cap=True):
        rings=[]
        for j,row in enumerate(rows):
            ring=[]
            for i in range(n):
                a=tau*i/n
                p=shape(row,a)
                c=col(p,a,j) if callable(col) else col
                ring.append(self.point(p,c,(i/n,j/(len(rows)-1))))
            if rings:
                last=rings[-1]
                for i in range(n): self.faces.append((last[i-1],last[i],ring[i],ring[i-1]))
            rings.append(ring)
        if cap: self.faces.extend([tuple(reversed(rings[0])),tuple(rings[-1])])

    def body(self,rows,col,n=32,steps=3,wave=0):
        def section(v,a):
            z,x,y,w,d=v
            return V((x+max(.05,w)*cos(a),y+max(.05,d)*sin(a),z+wave*cos(a*7)))
        self.loft(list(smooth(rows,steps)),n,col,section)

    def oval(self,p,size,col,rot=(0,0,0),n=20,shape=1):
        R=Euler(tuple(map(radians,rot))).to_matrix()
        def sp(t): return copysign(abs(t)**shape,t)
        def section(b,a):
            return V(p)+R@(V((sp(cos(b)*cos(a)),sp(cos(b)*sin(a)),sp(sin(b))))*V(size))
        self.loft([1.569*(2*j/(n//2)-1) for j in range(n//2+1)],n,col,section)

    def tube(self,rows,col,n=10,steps=3,flat=1):
        data=list(smooth(rows,steps))
        frames=[]
        u=None
        for j,row in enumerate(data):
            d=(data[min(j+1,len(data)-1)].xyz-data[max(j-1,0)].xyz).normalized()
            if u is None: u=d.orthogonal()
            v=d.cross(u).normalized()
            u=v.cross(d).normalized()
            frames.append((row.xyz,max(.02,row.w)*u,max(.02,row.w)*v*flat))
        self.loft(frames,n,col,lambda r,a:r[0]+r[1]*cos(a)+r[2]*sin(a))

    def sculpt(self,source,voxel,paint,detail=.28,relax=4):
        """Unify overlapping masses, relax the seams and skin the resulting surface."""
        data=bpy.data.meshes.new('Clay')
        data.from_pydata(source.pts,[],source.faces)
        obj=bpy.data.objects.new('Clay',data)
        bpy.context.collection.objects.link(obj)
        bpy.context.view_layer.objects.active=obj
        data.remesh_voxel_size=voxel
        bpy.ops.object.voxel_remesh()
        smoothing=obj.modifiers.new('Polish','SMOOTH')
        smoothing.factor=.76
        smoothing.iterations=relax
        simplify=obj.modifiers.new('Contours','DECIMATE')
        simplify.ratio=detail
        simplify.use_collapse_triangulate=True
        evaluated=obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
        result=evaluated.data
        start=len(self.pts)
        assert len(result.polygons)>50
        for vertex in result.vertices:
            p=vertex.co.copy()
            self.point(p,paint(p,vertex.normal),(.5+.002*p.y,.002*p.z))
        for poly in result.polygons:
            self.faces.append(tuple(start+i for i in poly.vertices))
        bpy.data.objects.remove(obj,do_unlink=True)
        if not data.users: bpy.data.meshes.remove(data)

    def finish(self,name,rig=None,flat=False):
        data=bpy.data.meshes.new(name)
        data.from_pydata(self.pts,[],self.faces); data.update()
        assert not data.validate(),name
        uv=data.uv_layers.new(name='Surface')
        colors=data.color_attributes.new(name='Paint',type='BYTE_COLOR',domain='CORNER')
        uv=data.uv_layers['Surface']
        colors=data.color_attributes['Paint']
        for face in data.polygons:
            face.use_smooth=not flat
            seam=any(self.uv[i][0]>.75 for i in face.vertices)
            cap=len(face.vertices)>4
            # Triplanar projection on the dominant face axis for remeshed triangles.
            axis=max(range(3),key=lambda a:abs(face.normal[a])) if len(face.vertices)==3 else None
            for j,loop in enumerate(face.loop_indices):
                i=data.loops[loop].vertex_index
                x,y=self.uv[i]
                if axis is not None:
                    x,y=[self.pts[i][k]/64 for k in range(3) if k!=axis]
                    seam=False
                a=tau*j/len(face.vertices)
                uv.data[loop].uv=(.5+.49*cos(a),.5+.49*sin(a)) if cap else (x+int(seam and x<.25),y)
                colors.data[loop].color=self.paint[i]
        assert len(uv.data)==len(data.loops)
        assert all(isfinite(x) for pair in uv.data for x in pair.uv)
        assert all(isfinite(x) for v in data.vertices for x in v.normal)
        obj=bpy.data.objects.new(name,data)
        bpy.context.collection.objects.link(obj)
        mat=bpy.data.materials.get('Paint') or bpy.data.materials.new('Paint')
        mat.use_nodes=True
        nodes=mat.node_tree.nodes
        if not nodes.get('Pigment'):
            color=nodes.new('ShaderNodeVertexColor'); color.layer_name='Paint'; color.name='Pigment'; color.location=(-420,240)
            mat.node_tree.links.new(color.outputs[0],nodes.get('Principled BSDF').inputs[0])
        data.materials.append(mat)
        if rig:
            groups={b.name:obj.vertex_groups.new(name=b.name) for b in rig.data.bones}
            for i,w in enumerate(self.weights):
                assert abs(sum(w.values())-1)<.00001 and min(w.values())>=0
                for b,value in w.items():
                    if value>0: groups[b].add([i],value,'REPLACE')
            obj.modifiers.new('Skin','ARMATURE').object=rig
            obj.parent=rig
        return obj

def rigging(bones):
    obj=bpy.data.objects.new('Armature',bpy.data.armatures.new('Deformation'))
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.object.mode_set(mode='EDIT')
    for name,parent,a,b in bones:
        bone=obj.data.edit_bones.new(name); bone.head=a; bone.tail=b
        if parent: bone.parent=obj.data.edit_bones[parent]
    bpy.ops.object.mode_set(mode='OBJECT')
    assert [b.name for b in obj.data.bones if not b.parent]==['Root']
    return obj

def clip(obj,name,frames,pose):
    obj.animation_data_create()
    action=bpy.data.actions.new(name); action.use_fake_user=True
    obj.animation_data.action=action
    for frame in range(frames+1):
        state=pose(frame/frames)
        for b in obj.pose.bones:
            xyz=state.get(b.name,(0,0,0))
            r=b.bone.matrix_local.to_quaternion()
            b.rotation_quaternion=r.inverted()@Euler(tuple(map(radians,xyz[:3]))).to_quaternion()@r
            b.location=r.inverted()@V(xyz[3:] or (0,0,0))
            b.keyframe_insert('rotation_quaternion',frame=frame+1)
            b.keyframe_insert('location',frame=frame+1)
    bpy.context.scene.frame_end=frames+1
    bpy.context.scene.frame_set(1)
    return action
