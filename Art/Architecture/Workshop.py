"""Original post and beam kit. Blender 5.3, centimetres, door facing -X."""
import bpy, math, random, sys
from pathlib import Path
from mathutils import Vector
from math import cos,sin,pi

root=Path(__file__).resolve().parents[2]
out=root/'Saved/M4/FBX'
out.mkdir(parents=True,exist_ok=True)
path=root/'Art/Architecture/Workshop.blend'
brace_only='--brace-only' in sys.argv
if brace_only:
    if Path(bpy.data.filepath).resolve()!=path:
        raise RuntimeError('Open Workshop.blend from this checkout for a Brace update')
else:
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
    if brace_only:
        obj=sc.objects[part]
        previous=obj.data
        obj.data=mesh
        bpy.data.meshes.remove(previous)
        mesh.name=part
    else:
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
    brace()

def wrap(path,normal,tint):
    # Closed six-sided cord. Transport each section in the plane of the turn.
    first=len(verts)
    for i,p in enumerate(path):
        tangent=((p-path[i-1]).normalized()+(path[(i+1)%len(path)]-p).normalized()).normalized()
        across=normal.cross(tangent)
        for k in range(6):
            angle=k*pi/3
            verts.append(p+1.9*(across*cos(angle)+normal*sin(angle)))
    for i in range(len(path)):
        a=first+i*6
        b=first+(i+1)%len(path)*6
        for k in range(6):
            m=(k+1)%6
            face((a+k,a+m,b+m,b+k),tint)

def brace():
    begin('Brace')
    for side in (-1,1):
        # The open Bough has no jamb. Bear on the shared front post and
        # the overlapping heights of the Bough and gable crossbeams.
        beam((-112,side*126,38),(-112,side*75,203),7,honey,8.5)
        for turn,tint in enumerate((rope,0xd4a15b,rope)):
            z=45+turn*4
            y=126-(z-38)*51/165
            foot=[(-121,y-5),(-118,y-8),(-101,114),(-93,116),(-87,122),
                  (-87,130),(-94,137),(-102,138),(-118,y+8),(-121,y+5)]
            wrap([Vector((x,side*w,z)) for x,w in foot],Vector((0,0,1)),tint)
            # Wrap across the slope, enclosing the horizontal rail behind it.
            head=[(-121,190),(-118,186),(-99,187),(-91,190),(-88,197),
                  (-88,208),(-94,216),(-103,216),(-118,205),(-121,201)]
            wrap([Vector((x,side*(75+turn*4),z)) for x,z in head],Vector((0,1,0)),tint)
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

def gable(family,rise,tiles,trim,enclosed):
    # The ridge runs along X. Ends of both inclined rafters bear on side posts.
    begin(family+'Frame')
    for x in (-99,99):
        for sign in (-1,1):
            y=sign*126
            beam((x,y,18),(x,y,213),11,bark)
            beam((x,y,128),(x,y*.55,203),7,honey)
            beam((x,sign*168,205-rise/3),(x,0,205+rise),10,bark)
            ties(x,y,176)
            if x<0: beam((x,sign*54,20),(x,sign*54,200),8,honey)
        beam((x,-151,199),(x,151,199),10,honey)
        beam((x,0,200),(x,0,206+rise),7,honey)
    for y in (-126,126): beam((-126,y,193),(121,y,193),10,bark)
    beam((-147,0,201+rise),(146,0,201+rise),12,bark)
    save()
    begin(family+'Wall')
    for j in range(10):
        z=33+j*16.5
        for sign in (-1,1):
            y=sign*126
            if j in (5,6,7) and enclosed:
                for q in (-1,1): beam((q*40,y,z),(q*107,y,z),9,honey,8.5)
            elif enclosed or j<6:
                beam((-112-rng.uniform(0,4),y,z),(112,y,z),9,0xc28347,8.7)
            if enclosed or j<4:
                beam((-100,y,z),(-100,sign*55,z),9,0xb9713c,8.6)
        beam((101,-132,z),(101,132,z),9,0xae6a39,8.6)
    for sign in (-1,1):
        if enclosed:
            beam((-47,sign*138,106),(47,sign*138,106),8,trim,6)
            for x in (-29,0,29): beam((x,sign*125,106),(x,sign*125,165),4,bark)
        for j in range(1,int(rise/14)):
            w=(1-14*j/rise)*127
            beam((sign*99,-w,204+j*14),(sign*99,w,204+j*14),8,trim,8)
    beam((-110,-75,188),(-110,75,188),8,trim,9)
    for sign in (-1,1):
        beam((-111,sign*53,138),(-111,sign*53,183),9,trim,9)
        ties(-110,sign*53,130)
    save()
    begin(family+'Roof')
    pitch=rise/126
    for side in (-1,1):
        for course in range(4):
            for j in range(12):
                x=(j-5.5)*24
                y=168-42*course+rng.uniform(-3,4)
                z=222+rise-pitch*y+course*3
                beam((x,side*y,z),(x,side*(y-54),z+54*pitch),12.8,tiles[course],8,cut=False)
        for x in (-147,147):
            beam((x,side*172,217-pitch*46),(x,0,238+rise),8,honey,10)
        beam((-154,side*163,211-37*pitch),(154,side*163,211-37*pitch),8,bark)
    beam((-162,0,243+rise),(164,0,243+rise),13,bark)
    for x in (-147,147):beam((x-6,0,243+rise),(x+6,0,243+rise),15,rope)
    save()

if brace_only:
    brace()
    bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)
else:
    basic()
    bough()
    gable('Croft',74,[0xa65d32,0xc17135,0xd58442,0xe89e52],teal,False)
    gable('Lodge',104,[0x744132,0x964334,0xb35336,0xc85f3e],0x367871,True)
    gable('Stilt',119,[0x385651,0x3b675f,0x478478,0x649888],0xa04836,True)
    begin('Piles')
    for y in (-128,128):
        beam((-124,y,55),(123,y,55),11)
        for x in (-98,98):
            beam((x,y,-49),(x+2,y,17),30,stone,n=7,cut=False)
            beam((x,y,14),(x,y,58),19,bark)
            beam((x,y,19),(x*.57,y,55),8,honey)
    for j in range(3):
        x=-178+26*j
        beam((x,-63,15+j*19),(x,63,15+j*19),15,honey,9)
        for y in (-51,51): beam((x,y,-14),(x,y,12+j*19),10)
    save()
    begin('Damage')
    for side in (-1,1):
        for x in (-114,115):
            points=[(x,side*y,z) for y,z in [(88,88),(69,70),(89,58),(72,45),(93,26)]]
            for a,b in zip(points,points[1:]): beam(a,b,3,0x39211c,n=6,cut=False)
        for j in range(3):
            beam((-104+j*20,side*146,8),(2+j*22,side*185,13),8,bark,5)
    save()
    bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(path))
    for o in bpy.context.scene.objects:
        assert o.data.color_attributes.get('Paint') and o.data.uv_layers.get('Surface')
        assert all(math.isfinite(x) for v in o.data.vertices for x in v.co)
        assert min(o.dimensions)>0
    print('Workshop verified',len(bpy.context.scene.objects))
