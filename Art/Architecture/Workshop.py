"""Original post and beam kit. Blender 5.3, centimetres, door facing -X."""
import bpy, math, random, sys
from pathlib import Path
from mathutils import Vector
from math import cos,sin,pi

root=Path(__file__).resolve().parents[2]
out=root/'Saved/M4/FBX'
out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
bpy.context.preferences.filepaths.save_version=0
bark=0x875035
honey=0xd39351
end=0xefbc73
teal=0x347771
rope=0xe6be76
stone=0x877e75
rng=random.Random()

def begin(name):
    global verts,faces,colors,part
    part=name
    verts,faces,colors=[],[],[]
    rng.seed(name+'473')

def face(ids,color,brightness=1):
    faces.append(ids)
    colors.append(tuple(min(1,((color>>c)&255)/255*brightness) for c in (16,8,0))+(1,))

def beam(a,b,r,c=bark,depth=None,n=9,cut=True):
    a,b=Vector(a),Vector(b)
    axis=(b-a).normalized()
    u=axis.cross(Vector((0,0,1)) if abs(axis.z)<.92 else Vector((1,0,0))).normalized()
    v=axis.cross(u)
    if depth:
        bevel=min(r,depth)*.38
        path=[(r,-depth+bevel),(r,depth-bevel),(r-bevel,depth),(-r+bevel,depth),
              (-r,depth-bevel),(-r,-depth+bevel),(-r+bevel,-depth),(r-bevel,-depth)]
        n=len(path)
    else:
        path=[(cos(2*pi*j/n)*r,sin(2*pi*j/n)*r*rng.uniform(.94,1.04)) for j in range(n)]
    tone=rng.uniform(.94,1.045)
    first=len(verts)
    edge=min(.2,r*.18/(b-a).length)
    for k,(t,scale) in enumerate([(0,.85),(edge,1),(1-edge,.97),(1,.81)]):
        base=len(verts)
        for x,y in path: verts.append(a.lerp(b,t)+(u*x+v*y)*scale)
        if k:
            for j in range(n):
                l=(j+1)%n
                face((base-n+j,base-n+l,base+l,base+j),c,tone*(1 if k==2 else 1.07))
    face(tuple(reversed(range(first,first+n))),end if cut else c,tone)
    face(tuple(range(base,base+n)),end if cut else c,tone)

def save():
    mesh=bpy.data.meshes.new(part)
    mesh.from_pydata(verts,[],faces)
    assert not mesh.validate(),part
    uv=mesh.uv_layers.new(name='Surface')
    paint=mesh.color_attributes.new(name='Paint',type='BYTE_COLOR',domain='CORNER')
    for f,color in zip(mesh.polygons,colors):
        a,b=sorted(range(3),key=lambda j:abs(f.normal[j]))[:2]
        for j in f.loop_indices:
            p=mesh.vertices[mesh.loops[j].vertex_index].co
            uv.data[j].uv=(p[a]*.01,p[b]*.01)
            paint.data[j].color_srgb=color
    obj=bpy.data.objects.new(part,mesh)
    sc.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.fbx(filepath=str(out/(part+'.fbx')),use_selection=True,
        apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',
        mesh_smooth_type='FACE',colors_type='SRGB',bake_anim=False,path_mode='STRIP')
    print('Module',part,len(mesh.vertices),len(mesh.polygons))

def ties(x,y,z):
    for j in range(3): beam((x,y,z+4*j),(x,y,z+4*j+4.3),13,rope,cut=False)

def basic():
    begin('Survey')
    for x in (-117,117):
        for y in (-150,150):
            beam((x,y,-16),(x,y,46),5,honey)
            beam((x,y,31),(x,y,39),6.6,rope,cut=False)
            if x<0: beam((x,y,34),(-x,y,34),1.6,rope,n=6)
            if y<0: beam((x,y,34),(x,-y,34),1.6,rope,n=6)
    save()
    begin('Bed')
    for y in range(-130,131,26):
        beam((-115,y,-4),(110,y,-4),17,0x956338,7,cut=False)
    save()
    begin('Sill')
    for y in (-128,128):
        beam((-120,y,9),(120,y,9),10,bark)
        for x in (-98,98): beam((x,y,-32),(x,y,13),16,bark)
    save()
    begin('Boards')
    for y in range(-132,133,22):
        beam((-113+rng.random()*3,y,21),(112,y,21),11.1,0xb67542,5)
    save()
    begin('Stock')
    beam((0,-95,0),(0,95,0),12,bark)
    for y in (-68,68): beam((0,y,0),(0,y+6,0),13,rope)
    save()
    begin('Plank')
    beam((0,-78,0),(0,78,0),11,honey,6)
    save()
    begin('Rock')
    beam((0,0,-10),(3,1,11),19,stone,n=7,cut=False)
    save()
    begin('Brace')
    for y in (-129,129):
        beam((-120,y,29),(-119,y*.41,159),8,honey,6)
        for z in (44,126):beam((-126,y*(1-(z-29)*.00454),z),(-132,y*(1-(z-29)*.00454),z),3,bark)
    save()

def bough():
    begin('BoughFrame')
    for y in (-126,126):
        for x,z in [(-98,220),(98,100)]:
            beam((x,y,18),(x,y,z),11)
            ties(x,y,z-29)
        beam((-129,y,226),(124,y,77),9,honey)
        beam((-98,y,140),(-40,y,171),7)
    beam((-98,-159,207),(-98,159,207),10)
    beam((98,-145,85),(98,145,85),9)
    save()
    begin('BoughWall')
    for j in range(4): beam((94,-136,34+j*15),(94,136,34+j*15),8,0xad6a38)
    for y in (-126,126):
        for j in range(8):
            x=89-j*22
            beam((x,y,25),(x+2,y,65+j*9),11.6,honey,8)
    save()
    begin('BoughRoof')
    for k in range(4):
        for j in range(14):
            y=(j-6.5)*24
            x=143-68*k+rng.uniform(-4,4)
            z=164-.59*x+3*k
            beam((x,y,z),(x-84,y,z+50),12.8,[0xb78337,0xdfa33c,0xe9b84f,0xf2c75e][k],9,cut=False)
    for y in (-128,128):
        beam((-145,y,271),(138,y,102),6,bark)
    beam((-131,-178,262),(-131,178,262),9,bark)
    save()

basic()
bough()
# Additional families share the same origin and assembly order.
path=root/'Art/Architecture/Workshop.blend'
bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)
bpy.ops.wm.open_mainfile(filepath=str(path))
for o in bpy.context.scene.objects:
    assert o.data.color_attributes.get('Paint') and o.data.uv_layers.get('Surface')
    assert all(math.isfinite(x) for v in o.data.vertices for x in v.co)
    assert min(o.dimensions)>0
print('Workshop verified',len(bpy.context.scene.objects))
