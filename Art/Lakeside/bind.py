"""Write consistent rest and cluster matrices before Blender's binary FBX serialization."""
from contextlib import contextmanager
import struct
import numpy as np
from io_scene_fbx import encode_bin

def read(node):
    # A 16-double FBX array fits the exporter's uncompressed 128-byte cutoff.
    assert struct.unpack_from('<III',node.props[0])==(16,0,128)
    return np.frombuffer(node.props[0],dtype='<f8',offset=12).reshape(4,4).T.copy()

def set_matrix(node,matrix):
    node.props[0]=node.props[0][:12]+matrix.T.astype('<f8').tobytes()

def rigid(matrix):
    # Blender's single precision bone bases are near-orthogonal. FBX evaluates
    # their inverses as rigid transforms. Use a single rotation for both records.
    u,scale,v=np.linalg.svd(matrix[:3,:3])
    assert np.max(abs(scale-1))<.0001,scale
    matrix[:3,:3]=u@v
    return matrix

def rest(root):
    objects=next(e for e in root.elems if e.id==b'Objects')
    # Blender emits a mesh-only bind for shape keys before the full skin bind.
    # Both use the same pose ID. Keep the complete pose after checking its root.
    poses=[e for e in objects.elems if e.id==b'Pose']
    def entries(e): return [n for n in e.elems if n.id==b'PoseNode']
    pose,=[e for e in poses if len(entries(e))>1]
    for extra in poses:
        if extra is pose: continue
        node,=entries(extra)
        root_node=entries(pose)[0]
        assert node.elems[0].props==root_node.elems[0].props
        assert np.array_equal(read(node.elems[1]),read(root_node.elems[1]))
        objects.elems.remove(extra)
    nodes=[e.elems[1] for e in pose.elems if e.id==b'PoseNode']
    binds=[rigid(read(n)) for n in nodes]
    for node,m in zip(nodes,binds): set_matrix(node,m)
    count=0
    for deformer in objects.elems:
        if deformer.id!=b'Deformer': continue
        a={n.id:n for n in deformer.elems}
        if b'TransformLink' not in a: continue
        link=rigid(read(a[b'TransformLink']))
        assert any(np.allclose(link,m,rtol=0,atol=1.e-10) for m in binds[2:])
        local=np.linalg.solve(link,binds[0])
        assert np.max(abs(local-read(a[b'Transform'])))<.001
        set_matrix(a[b'TransformLink'],link)
        set_matrix(a[b'Transform'],local)
        count+=1
    assert count==len(nodes)-2

@contextmanager
def skin_export(enabled):
    write=encode_bin.write
    def save(path,root,version):
        rest(root)
        write(path,root,version)
    if enabled: encode_bin.write=save
    try: yield
    finally: encode_bin.write=write
