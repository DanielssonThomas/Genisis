"""Rebuild the landscape and character materials with the Unreal Python editor."""
import unreal as u

graph = u.MaterialEditingLibrary
library = u.EditorAssetLibrary


def build(name, water):
    path = "/Game/Art/" + name
    mat = u.load_asset(path) if library.does_asset_exist(path) else (
        u.AssetToolsHelpers.get_asset_tools().create_asset(name, "/Game/Art", u.Material, u.MaterialFactoryNew()))
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    graph.delete_all_material_expressions(mat)

    def node(kind, x, y, **properties):
        expr = graph.create_material_expression(mat, getattr(u, "MaterialExpression" + kind), x, y)
        for key, value in properties.items():
            expr.set_editor_property(key, value)
        return expr

    def output(expr, prop):
        assert graph.connect_material_property(expr, "", getattr(u.MaterialProperty, "MP_" + prop))

    def connect(source, target, pin):
        assert graph.connect_material_expressions(source, "", target, pin)

    color = node("VertexColor", -950, 0)
    output(color, "BASE_COLOR")
    output(node("Constant", -300, 180, r=.25 if water else .54), "ROUGHNESS")
    output(node("Constant", -300, 280, r=.26 if water else .32), "SPECULAR")
    fill = node("Multiply", -700, 400, const_b=.34 if water else .46)
    connect(color, fill, "A")
    if name == "Canopy":
        pins = []
        for key in ("LocationWS", "Seconds", "Tint"):
            pin = u.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        breeze = node("Custom", -200, 820, inputs=pins, code="""
float mask = saturate((Tint.g - Tint.r*.64)*9);
float gust = sin(dot(LocationWS.xy,float2(.0028,.0036))+Seconds*1.35);
float flutter = sin(dot(LocationWS.xy,float2(.013,-.009))+Seconds*2.7);
return float3(2.6,.95,.56)*mask*(gust+.3*flutter);
""")
        connect(node("WorldPosition", -940, 770), breeze, "LocationWS")
        connect(node("Time", -940, 980), breeze, "Seconds")
        connect(color, breeze, "Tint")
        output(breeze, "WORLD_POSITION_OFFSET")
        mat.set_editor_property("two_sided", True)
    if name == "Ember":
        fill.set_editor_property("const_b", 4.5)
    if name == "Smoke":
        mat.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
        output(node("Constant", -320, 680, r=.085), "OPACITY")
    if water:
        # Temporal coverage reveals the lake bed only along the light green shallows.
        mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
        mat.set_editor_property("dither_opacity_mask", True)
        green = node("ComponentMask", -680, 1480, r=False, g=True, b=False)
        connect(color, green, "")
        coverage = node("Subtract", -420, 1480, const_a=1.12)
        connect(green, coverage, "B")
        output(coverage, "OPACITY_MASK")
        mat.set_editor_property("two_sided", False)
        # Two crossing wave trains in world centimetres keep adjoining triangles continuous.
        inputs = []
        for key in ("PositionWS", "Seconds"):
            pin = u.CustomInput()
            pin.set_editor_property("input_name", key)
            inputs.append(pin)
        waves = node("Custom", -650, 850, inputs=inputs, code="""
float2 p = PositionWS.xy;
p += 8*sin(p.yx*.024 + Seconds*.53) + 10*cos(p.xy*.013 - Seconds*.29);
float a = dot(p,float2(.041,.075)) + Seconds*1.35;
float b = dot(p,float2(.083,-.032)) - Seconds*.84;
float c = dot(p,float2(.16,.095)) + sin(b) + Seconds*1.72;
return normalize(float3(.033*cos(a)+.031*sin(b),.047*sin(a)+.028*cos(c),1));
""")
        connect(node("WorldPosition", -1000, 800), waves, "PositionWS")
        connect(node("Time", -1000, 1050), waves, "Seconds")
        mat.set_editor_property("tangent_space_normal", False)
        output(waves, "NORMAL")
        sky = node("Multiply", -490, 570)
        connect(node("Fresnel", -850, 580, exponent=3.0), sky, "A")
        connect(node("Constant3Vector", -850, 720, constant=u.LinearColor(.28, .58, .69, 1)), sky, "B")
        combined = node("Add", -260, 440)
        connect(fill, combined, "A")
        connect(sky, combined, "B")
        # A low warm sun reflected by the animated normals supplements screen-space
        # traces where the sky and far shore fall outside the camera frustum.
        pins = []
        for key in ("Wave", "ViewDir", "SunVector", "Sunlight"):
            pin = u.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        glints = node("Custom", -350, 1140, inputs=pins, code="""
float3 ray = reflect(-normalize(ViewDir), normalize(Wave));
float alignment = saturate(dot(ray, normalize(SunVector.rgb)));
return Sunlight * float3(1,.79,.43) * (0.72*pow(alignment,420) + .085*pow(alignment,36));
""")
        connect(node("VectorParameter", -920, 1530, parameter_name="SunVector", default_value=u.LinearColor(.63,-.72,.31,1)), glints, "SunVector")
        connect(node("ScalarParameter", -920, 1740, parameter_name="Sunlight", default_value=1.), glints, "Sunlight")
        connect(waves, glints, "Wave")
        connect(node("CameraVectorWS", -680, 1240), glints, "ViewDir")
        fill = node("Add", -110, 700)
        connect(combined, fill, "A")
        connect(glints, fill, "B")
    output(fill, "EMISSIVE_COLOR")
    graph.recompile_material(mat)
    assert library.save_loaded_asset(mat)


build("Canopy", False)
build("Ember", False)
build("Smoke", False)
build("Satin", False)
build("Ripple", True)
