"""UE 5.7 Editor only. Reimport to the same paths, preserving shared skeletons."""
import unreal as u
from pathlib import Path

root='/Game/Art/Lakeside'
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
graph=u.MaterialEditingLibrary
source=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Lake'/'FBX'
def path(name): return root+'/'+name
def get(name): return u.load_asset(path(name)) if lib.does_asset_exist(path(name)) else None

def master(name):
    m=get(name) or tools.create_asset(name,root,u.Material,u.MaterialFactoryNew())
    graph.delete_all_material_expressions(m)
    m.set_editor_property('used_with_skeletal_mesh',True)
    if name=='M_Paint': m.set_editor_property('used_with_morph_targets',True)
    m.set_editor_property('used_with_instanced_static_meshes',True)
    m.set_editor_property('two_sided',True)
    def node(t,x,y,**attrs):
        a=graph.create_material_expression(m,getattr(u,'MaterialExpression'+t),x,y)
        for k,v in attrs.items(): a.set_editor_property(k,v)
        return a
    def output(n,p): assert graph.connect_material_property(n,'',getattr(u.MaterialProperty,'MP_'+p))
    def link(a,b,pin): assert graph.connect_material_expressions(a,'',b,pin)
    def scalar(label,v,y): return node('ScalarParameter',-840,y,parameter_name=label,default_value=v)
    paint=node('VertexColor',-840,-320)
    def custom(code,inputs,y):
        pins=[]
        for key in inputs:
            pin=u.CustomInput()
            pin.set_editor_property('input_name',key)
            pins.append(pin)
        expr=node('Custom',-400,y,inputs=pins,code=code)
        for key,value in inputs.items(): link(value,expr,key)
        return expr
    if name=='M_Water':
        m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property('translucency_lighting_mode',u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
        m.set_editor_property('screen_space_reflections',True)
        m.set_editor_property('tangent_space_normal',False)
        m.set_editor_property('translucency_pass',u.MaterialTranslucencyPass.MTP_BEFORE_DOF)
        position=node('WorldPosition',-1250,-810)
        t=node('Time',-1250,-1020)
        wave=custom("""
float2 p=PositionWS.xy*float2(.021,.038);
float2 slope=0;
float weight=.128;
for(int j=0;j<4;j++){
    float2 q=p+Seconds*float2(.25+j*.095,-.17+j*.11);
    float2 c=floor(q), f=frac(q);
    float2 u=f*f*(3-2*f);
    float4 h=frac(sin(dot(c,float2(19.51,73.43))+float4(0,19.51,73.43,92.94))*8192.7);
    float2 g=float2(lerp(h.y-h.x,h.w-h.z,u.y),lerp(h.z-h.x,h.w-h.y,u.x))*f*(1-f)*6;
    slope+=g*weight*saturate(1-length(fwidth(p))*.54);
    p=float2(1.73*p.x-.84*p.y,.84*p.x+1.73*p.y)+.27*g;
    weight*=.58;
}
return normalize(float3(slope,1));
""",{'PositionWS':position,'Seconds':t},-760)
        output(wave,'NORMAL')
        depth=node('DepthFade',-810,-1250,fade_distance_default=155.,opacity_default=1.)
        eye=node('CameraVectorWS',-840,-1480)
        tint=custom("""
float f=pow(1-saturate(dot(Wave,Eye)),3);
float3 body=lerp(float3(.066,.38,.31),float3(.023,.158,.216),smoothstep(.04,.91,D));
float gleam=smoothstep(.103,.195,Wave.x-Wave.y*.43);
return lerp(body*(.94+.9*Wave.y),float3(.36,.58,.64),.09+.62*f)+gleam*float3(.125,.151,.166);
""",{'Wave':wave,'D':depth,'Eye':eye},-420)
        output(tint,'BASE_COLOR')
        opacity=custom('return .95*smoothstep(0,.82,D)+.22*D*(1-D);',{'D':depth},-150)
        opacity.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
        output(opacity,'OPACITY')
        paint=tint
        output(scalar('LakeMatte',.29,100),'ROUGHNESS')
    elif name=='M_Field':
        pos=node('WorldPosition',-1080,-610)
        def anchor(label,y):
            return node('VectorParameter',-1180,y,parameter_name=label,default_value=u.LinearColor(1e6,1e6,0,1))
        tint=custom("""
float2 p=Ground.xy;
float grain=0;
for(int j=0;j<3;j++){
    float2 q=p*(j==0?.015:j==1?.09:.38);
    float2 cell=floor(q), f=frac(q);
    f=f*f*(3-2*f);
    float4 h=frac(sin(dot(cell,float2(43.11,18.19))+float4(0,43.11,18.19,61.30))*1775.3);
    float n=lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y);
    grain+=(n-.5)*(j==0?.137:.21)*saturate(1-length(fwidth(q)));
}
// Short-range contact under the instep and folded paws, independent of sun azimuth.
float d=min(distance(p,First.xy),distance(p,Second.xy));
float ao=.46*exp(-d*d/665);
float2 h=p-Hare.xy;
ao=max(ao,.54*exp(-dot(h,h)/355)*saturate(1-Hare.z/20));
return Pigment*(1+grain)*(1-ao);
""",{'Ground':pos,'Pigment':paint,'First':anchor('ResidentA',-910),
     'Second':anchor('ResidentB',-1150),'Hare':anchor('HareFeet',-1390)},-350)
        output(tint,'BASE_COLOR')
        rough=custom('return saturate(.91-.34*Pigment.g);',{'Pigment':paint},-90)
        rough.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
        output(rough,'ROUGHNESS')
    else:
        if name=='M_Paint':
            def dye(key,y):
                return node('VectorParameter',-1120,y,parameter_name=key,default_value=u.LinearColor(1,1,1,1))
            alpha=node('ComponentMask',-840,-820,r=True,g=False,b=False,a=False)
            assert graph.connect_material_expressions(paint,'A',alpha,'')
            paint=custom("""
float2 f=UV*float2(94,117);
float aa=1-saturate(length(fwidth(f))*.3);
float grain=frac(sin(dot(floor(f),float2(73.5,31.2)))*3645.1);
float3 dye=Region<.375?Cloth.rgb:Region<.625?Skin.rgb:Region<.875?Hair.rgb:float3(1,1,1);
float thread=sin(f.x*2.7)*sin(f.y*3.1);
return Color*dye*(1+(.099*(grain-.5)+.046*thread)*aa);
""",{'UV':node('TextureCoordinate',-910,-590),'Color':paint,'Region':alpha,
     'Cloth':dye('ClothDye',-1090),'Skin':dye('SkinDye',-1310),'Hair':dye('HairDye',-1530)},-380)
        output(paint,'BASE_COLOR')
        output(scalar('Roughness',.73,110),'ROUGHNESS')
    if name=='M_Blade':
        # Keep the lit side of a bent blade facing upwards even on a back face.
        output(custom('return float3(0,0,Side);',{'Side':node('TwoSidedSign',-840,-1280)},-1090),'NORMAL')
        sink=custom("""
float d=distance(LocationWS,Eye);
float fade=smoothstep(Near,Far,d);
return float3(0,0,-fade*40);
""",{'LocationWS':node('WorldPosition',-1080,-840),'Eye':node('CameraPositionWS',-1080,-740),
     'Near':scalar('FadeStart',2100,-620),'Far':scalar('FadeEnd',6300,-520)},-720)
        output(sink,'WORLD_POSITION_OFFSET')
    output(scalar('Specular',.18,240),'SPECULAR')
    ambient=node('Multiply',-420,360)
    link(paint,ambient,'A')
    link(scalar('SkyFill',.14 if name=='M_Paint' else .31 if name=='M_Blade' else .18,380),ambient,'B')
    output(ambient,'EMISSIVE_COLOR')
    graph.recompile_material(m)
    lib.save_loaded_asset(m)
    return m

def load(name,kind='static',skel=None):
    task=u.AssetImportTask()
    opt=u.FbxImportUI()
    for k,v in dict(filename=str(source/(name+'.fbx')),destination_path=root,destination_name=name,
                    automated=True,replace_existing=True,replace_existing_settings=True,save=True,options=opt).items():
        task.set_editor_property(k,v)
    typ={'skin':u.FBXImportType.FBXIT_SKELETAL_MESH,'static':u.FBXImportType.FBXIT_STATIC_MESH,
         'anim':u.FBXImportType.FBXIT_ANIMATION}[kind]
    for k,v in dict(automated_import_should_detect_type=False,import_materials=False,import_textures=False,
                    import_mesh=kind!='anim',import_as_skeletal=kind!='static',import_animations=kind=='anim',
                    create_physics_asset=False,mesh_type_to_import=typ,skeleton=skel).items():
        opt.set_editor_property(k,v)
    if kind!='anim':
        data=opt.get_editor_property('static_mesh_import_data' if kind=='static' else 'skeletal_mesh_import_data')
        if kind=='skin' and name!='Hare':
            data.set_editor_property('import_morph_targets',True)
            old=get(name)
            if old:
                saved=old.get_editor_property('asset_import_data')
                saved.set_editor_property('import_morph_targets',True)
        data.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
        data.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        if kind=='static':
            data.set_editor_property('combine_meshes',True)
            data.set_editor_property('auto_generate_collision',False)
            data.set_editor_property('generate_lightmap_u_vs',False)
    else:
        opt.anim_sequence_import_data.set_editor_property('use_default_sample_rate',True)
    tools.import_asset_tasks([task])
    obj=get(name)
    assert obj and obj.get_path_name() in list(task.imported_object_paths),(name,task.imported_object_paths)
    if kind=='static':
        obj.set_material(0,blade if name in ['Tuft','Spray'] else paint)
        if name=='Gauge':
            bounds=obj.get_bounding_box()
            u.log('LAKE gauge '+str(bounds))
            assert abs(bounds.max.z-bounds.min.z-100)<.01
            assert abs(bounds.min.z)<.01 and abs(bounds.max.x-22)<.01 and abs(bounds.min.y+14)<.01
    if kind=='skin':
        slots=obj.get_editor_property('materials')
        assert len(slots)==1
        mat=slots[0].copy()
        mat.set_editor_property('material_interface',paint)
        obj.set_editor_property('materials',[mat])
        assert obj.get_editor_property('materials')[0].get_editor_property('material_interface')==paint
        if skel: assert obj.get_editor_property('skeleton')==skel
    if kind=='anim':
        assert obj.get_editor_property('skeleton')==skel
        seconds=dict(Walk=1,Idle=3,Indicate=4,Hesitate=4,Reach=4,Answer=3,Listen=2.8,Crouch=.8,Bound=.5)
        assert abs(obj.get_play_length()-seconds[name])<.001,name
        u.log('LAKE length '+str(obj.get_play_length()))
    lib.save_loaded_asset(obj,False)
    u.log('LAKE imported '+obj.get_path_name())
    return obj

def requested(family):
    args=u.SystemLibrary.get_command_line()
    return any(u.SystemLibrary.parse_param(args,'Lake'+key) for key in ('all',family))

paint=master('M_Paint')
if requested('pilot'):
    load('Gauge')
if requested('people') or requested('pilot'):
    human=load('Mara','skin',get('Mara_Skeleton')).skeleton
    lib.save_loaded_asset(human,False)
    load('MaraCord','skin',human)
    assert abs(load('Walk','anim',human).get_play_length()-1)<.01
if requested('people'):
    for name in ['Finn','Linn','LinnCord','Birch','MaraWinter','MaraWinterCord','FinnWinter']: load(name,'skin',human)
    for name in ['Idle','Indicate','Hesitate','Reach','Answer']: load(name,'anim',human)
if requested('hare'):
    animal=load('Hare','skin',get('Hare_Skeleton')).skeleton
    lib.save_loaded_asset(animal,False)
    for name in ['Listen','Crouch','Bound']: load(name,'anim',animal)
if requested('woodland'):
    water=master('M_Water')
    field=master('M_Field')
    blade=master('M_Blade')
    for name in ('Oak','Spruce','Scree','Ledge','Fern','Lupine','Daisy','Sedge','Tuft','Spray','Stake','Log','Copse','Fir','Thicket','Buttercup'):
        load(name)
lib.save_directory(root)
u.log('LAKE import complete')
