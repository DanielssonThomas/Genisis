import unreal as u

assets = u.AssetToolsHelpers.get_asset_tools()
editor = u.MaterialEditingLibrary
material = u.load_asset("/Game/Art/Meadow") if u.EditorAssetLibrary.does_asset_exist("/Game/Art/Meadow") else assets.create_asset("Meadow", "/Game/Art", u.Material, u.MaterialFactoryNew())
material.set_editor_property("used_with_instanced_static_meshes", True)
editor.delete_all_material_expressions(material)
colour = editor.create_material_expression(material, u.MaterialExpressionVertexColor, -460, 0)
assert editor.connect_material_property(colour, "", u.MaterialProperty.MP_BASE_COLOR)
rough = editor.create_material_expression(material, u.MaterialExpressionConstant, -420, 230)
rough.set_editor_property("r", 0.88)
assert editor.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS)
bounce = editor.create_material_expression(material, u.MaterialExpressionMultiply, -240, 450)
bounce.set_editor_property("const_b", 0.62)
assert editor.connect_material_expressions(colour, "", bounce, "A")
assert editor.connect_material_property(bounce, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
editor.recompile_material(material)
assert u.EditorAssetLibrary.save_loaded_asset(material)
