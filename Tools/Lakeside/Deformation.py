"""Read-only diagnostics for the approved, separate M1 mesh shells. No save or export."""
import bpy,numpy as np
from pathlib import Path
from mathutils.bvhtree import BVHTree

art=Path(__file__).resolve().parents[2]/'Art'/'Lakeside'

def xyz(mesh):
    points=np.empty(len(mesh.vertices)*3,np.float32)
    mesh.vertices.foreach_get('co',points)
    return points.reshape(-1,3)

def components(data,edges,rest):
    # Original lofted surfaces have separate rings and cap faces.
    parents=list(range(len(rest)))
    def find(i):
        while parents[i]!=i:
            parents[i]=parents[parents[i]]
            i=parents[i]
        return i
    for a,b in edges.tolist():
        parents[find(b)]=find(a)
    shells={}
    for f in data.polygons:
        shells.setdefault(find(f.vertices[0]),[]).append(tuple(f.vertices))
    result=[]
    for faces in shells.values():
        idx=sorted({i for face in faces for i in face})
        remap={v:i for i,v in enumerate(idx)}
        result.append((idx,[[remap[i] for i in f] for f in faces],rest[idx]))
    return result

def measure(name,only=None):
    bpy.ops.wm.open_mainfile(filepath=str(art/(name+'.blend')),load_ui=False)
    mesh=bpy.data.objects[name]
    rig=mesh.parent
    data=mesh.data
    rest=xyz(data)
    ed=np.empty(len(data.edges)*2,np.int32)
    data.edges.foreach_get('vertices',ed)
    edges=ed.reshape(-1,2)
    shells=components(data,edges,rest)
    def span(p): return (p[:,2].min(),p[:,2].max())
    parts={}
    pairs=[]
    for idx,faces,p in shells:
        low,high=span(p)
        side='L' if p[:,1].mean()>0 else 'R'
        bones={mesh.vertex_groups[g.group].name for i in idx for g in data.vertices[i].groups if g.weight>.01}
        if name=='Hare':
            if low<5 and high>44: parts['body']=idx,faces
            if 'Hip'+side in bones and high>24: parts['hip'+side]=idx,faces
            if 'Paw'+side in bones: parts['paw'+side]=idx,faces
            if 'Ear'+side in bones: parts['ear'+side]=idx,faces
            if 'Face' in bones and len(idx)>400: parts['head']=idx,faces
        else:
            if low<70 and high>126 and 'Hips' in bones: parts['coat']=idx,faces
            if 98<low<100 and high>=124: parts['sleeve'+side]=idx,faces
            if low<55 and high>110 and 'Hand'+side in bones: parts['arm'+side]=idx,faces
    if name=='Hare': pairs=[('body','head')]
    for side in ['L','R']:
        pairs+=([('hip'+side,'body'),('paw'+side,'body'),('ear'+side,'head')] if name=='Hare'
            else [('sleeve'+side,'coat'),('sleeve'+side,'arm'+side)])
    assert all(a in parts and b in parts for a,b in pairs),(name,parts.keys())
    def lengths(p): return np.linalg.norm(p[edges[:,1]]-p[edges[:,0]],axis=1)
    base=lengths(rest)
    watched=base>=1
    for clip in bpy.data.actions:
        if only and clip.name not in only: continue
        rig.animation_data.action=clip
        rig.animation_data.action_slot=clip.slots[0]
        end=int(clip.frame_range[1])
        peak=(0,)
        lost={}
        biggest=0.
        for f in range(1,end+1):
            bpy.context.scene.frame_set(f)
            points=xyz(mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()).data)
            assert np.isfinite(points).all()
            if only:
                assert all(abs(b.matrix.determinant()-1)<.001 for b in rig.pose.bones)
                if name=='Hare': assert points[:,2].min()>-.05,(clip.name,f,points[:,2].min())
            if f==1: start=points
            else: biggest=max(biggest,float(np.linalg.norm(points-last,axis=1).max()))
            last=points
            length=lengths(points)
            ratio=np.divide(length,base,out=np.zeros_like(base),where=watched)
            edge=int(ratio.argmax())
            if peak[0]<ratio[edge]:
                names={mesh.vertex_groups[g.group].name for i in edges[edge] for g in data.vertices[i].groups}
                peak=(float(ratio[edge]),f,sorted(names),float(base[edge]),float(length[edge]))
            trees={label:BVHTree.FromPolygons(points[idx].tolist(),faces) for label,(idx,faces) in parts.items()}
            for a,b in pairs:
                if not trees[a].overlap(trees[b]): lost.setdefault(a+'-'+b,[]).append(f)
        if only: assert not lost,(name,clip.name,lost)
        seam=float(np.linalg.norm(start-last,axis=1).max())
        print('AUDIT',name,clip.name,end,'frames','peak %.3fx frame %d %s %.2f->%.2f cm'%peak,
            'max step %.3f cm endpoint %.3f cm'%(biggest,seam),'without surface crossing',
            {k:(len(v),min(v),max(v)) for k,v in lost.items()},flush=True)

if __name__=='__main__':
    for name in ['Hare','Finn','Mara','Birch','Linn','FinnWinter','MaraWinter']: measure(name)
