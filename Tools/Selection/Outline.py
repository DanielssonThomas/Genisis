"""UE 5.9.0 Python commandlet. Writes only the observer post-process material."""
import unreal as u

graph = u.MaterialEditingLibrary
path = "/Game/Art/Selection"
material = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else (
    u.AssetToolsHelpers.get_asset_tools().create_asset("Selection", "/Game/Art", u.Material, u.MaterialFactoryNew()))
material.set_editor_property("material_domain", u.MaterialDomain.MD_POST_PROCESS)
material.set_editor_property("blendable_location", u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
graph.delete_all_material_expressions(material)
edge = graph.create_material_expression(material, u.MaterialExpressionCustom, -440, 0)
sources = {
    "Frame": "PPI_POST_PROCESS_INPUT0", "Depth": "PPI_SCENE_DEPTH",
    "Mask": "PPI_CUSTOM_STENCIL", "Surface": "PPI_CUSTOM_DEPTH"
}
pins = []
for name in sources:
    pin = u.CustomInput()
    pin.set_editor_property("input_name", name)
    pins.append(pin)
for name in ("Chart","Position","Enabled","WorldMetres"):
    pin = u.CustomInput()
    pin.set_editor_property("input_name", name)
    pins.append(pin)
edge.set_editor_property("inputs", pins)
texture = graph.create_material_expression(material,u.MaterialExpressionTextureObjectParameter,-900,880)
texture.set_editor_property("parameter_name","Exploration")
texture.set_editor_property("texture",u.load_asset("/Engine/EngineResources/WhiteSquareTexture"))
position = graph.create_material_expression(material,u.MaterialExpressionWorldPosition,-900,1100)
enabled = graph.create_material_expression(material,u.MaterialExpressionScalarParameter,-900,1300)
enabled.set_editor_property("parameter_name","Highlight")
side = graph.create_material_expression(material,u.MaterialExpressionScalarParameter,-900,1500)
side.set_editor_property("parameter_name","WorldMetres")
side.set_editor_property("default_value",1000.)
assert graph.connect_material_expressions(side,"",edge,"WorldMetres")
assert graph.connect_material_expressions(texture,"",edge,"Chart")
assert graph.connect_material_expressions(position,"",edge,"Position")
assert graph.connect_material_expressions(enabled,"",edge,"Enabled")
for i, (name, source) in enumerate(sources.items()):
    sample = graph.create_material_expression(material, u.MaterialExpressionSceneTexture, -860, i*210)
    sample.set_editor_property("scene_texture_id", getattr(u.SceneTextureId, source))
    assert graph.connect_material_expressions(sample, "Color", edge, name)
edge.set_editor_property("code", """
// One texel per discovery cell. Only shade pixels inside the playable valley.
float2 mapUV = float2(Position.y,-Position.x)/(100.*WorldMetres)+.5;
float3 scene = Frame.rgb;
if(all(mapUV>=0) && all(mapUV<=1)){
    float unknown=1-Texture2DSampleLevel(Chart,ChartSampler,mapUV,0).r;
    float grey=dot(scene,float3(.21,.72,.07));
    float haze=lerp(.72,.36,smoothstep(12000.,80000.,Depth.r));
    scene=lerp(scene,grey*float3(.49,.65,.76)+float3(.09,.13,.16),unknown*haze);
}
if(Enabled<.5) return scene;
float2 uv = GetDefaultSceneTextureUV(Parameters, PPI_CustomDepth);
float2 pixel = View.BufferSizeAndInvSize.zw;
float size = clamp(View.ViewSizeAndInvSize.y / 720., 1., 3.);
float self = Surface.r <= Depth.r + 2 ? Mask.r : 0;
float rim = 0;
[unroll] for(int i=0;i<8;i++){
    float2 q=uv+round(size*float2(cos(i*.785398),sin(i*.785398)))*pixel;
    float tag=SceneTextureLookup(q,PPI_CustomStencil,false).r;
    if(tag>0 && tag!=self){
        float z=SceneTextureLookup(q,PPI_CustomDepth,false).r;
        float opaque=SceneTextureLookup(q,PPI_SceneDepth,false).r;
        if(z<=opaque+2 && z<=Depth.r+12) rim=max(rim,tag);
    }
}
float3 ink = rim>1.5 ? float3(.31,1.,.79) : float3(1.,.82,.47);
float light = smoothstep(.54,.87,dot(Frame.rgb,float3(.21,.72,.07)));
ink = lerp(ink,ink*float3(.26,.39,.39),light);
return lerp(scene,ink,rim>1.5?.96:rim>.5?.72:0);
""")
assert graph.connect_material_property(edge, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
graph.recompile_material(material)
assert u.EditorAssetLibrary.save_loaded_asset(material, False)
