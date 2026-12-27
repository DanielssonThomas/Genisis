"""Run in Blender. Test deformed forearms including hands against each other and the tunic front."""
import bpy,sys
from pathlib import Path
from mathutils.bvhtree import BVHTree

def test(name,action,shape='base',loaded=False):
    if not loaded: bpy.ops.wm.open_mainfile(filepath=str(Path(__file__).with_name(name+'.blend')))
    rig=bpy.data.objects['Armature']
    rig.animation_data.action=bpy.data.actions[action]
    rig.animation_data.action_slot=rig.animation_data.action.slots[0]
    ob=bpy.data.objects[name]
    data=ob.data
    if shape!='base':
        for name_key in shape.split('+'):
            data.shape_keys.key_blocks[name_key].value=1.
    groups=[g.name for g in ob.vertex_groups]
    def side(v):
        x,y,z=v.co
        bones={groups[i.group] for i in v.groups if i.weight>.05}
        if z<95 and any(b.startswith(('Hand','Elbow')) for b in bones):
            return 0 if y<0 else 1
        if z>=95 and abs(y)>18 and any(b.startswith('Arm') for b in bones):
            return 3 if y<0 else 4
        if x>0 and 80<z<126 and abs(y)<23 and 'Chest' in bones and not any(b.startswith('Arm') for b in bones):
            return 2
        return -1
    part=[side(v) for v in data.vertices]
    faces=[[],[],[],[],[]]
    for f in data.polygons:
        which=part[f.vertices[0]]
        if which>=0 and all(part[i]==which for i in f.vertices):faces[which].append(tuple(f.vertices))
    assert all(faces)
    ids=[list({v for f in face for v in f}) for face in faces]
    for j in range(5):
        lookup={v:i for i,v in enumerate(ids[j])}
        faces[j]=[tuple(lookup[v] for v in f) for f in faces[j]]
    failures=[]
    scene=bpy.context.scene
    for frame in range(1,1+int(rig.animation_data.action.frame_range[1])):
        scene.frame_set(frame)
        points=ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).data.vertices
        right,left,shirt,cap_r,cap_l=[BVHTree.FromPolygons([points[v].co for v in ids[j]],faces[j]) for j in range(5)]
        overlaps=(len(right.overlap(left)),len(right.overlap(shirt)),len(left.overlap(shirt)),
                  len(right.overlap(cap_l)),len(left.overlap(cap_r)))
        if any(overlaps):failures.append((frame,*overlaps))
    print('CONTACT',name,action,shape,len(failures),[f[0] for f in failures],flush=True)
    if failures:
        print('PEAK PAIRS R-L, R-chest, L-chest, R-sleeve, L-sleeve', [max(f[i] for f in failures) for i in range(1,6)])
    return not failures

if __name__=='__main__':
    ok=True
    for pair in sys.argv[sys.argv.index('--')+1:]:
        ok=test(*pair.split('/')) and ok
    if not ok: raise ValueError('Check crossed surfaces')
