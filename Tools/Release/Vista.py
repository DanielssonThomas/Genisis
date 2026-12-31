"""UE 5.9.0 commandlet. Create or update only the distant terrain pass."""
from pathlib import Path
import unreal as u

graph = u.MaterialEditingLibrary
library = u.EditorAssetLibrary
folder = '/Game/Art/Environment'
path = folder + '/Vista'
material = (u.load_asset(path) if library.does_asset_exist(path) else
            u.AssetToolsHelpers.get_asset_tools().create_asset(
                'Vista', folder, u.Material, u.MaterialFactoryNew()))
material.set_editor_property('material_domain', u.MaterialDomain.MD_POST_PROCESS)
material.set_editor_property('blendable_location', u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
# The existing discovery mask and selection outlines keep the last word.
material.set_editor_property('blendable_priority', -5)
graph.delete_all_material_expressions(material)


def expression(kind, x, y, **settings):
    node = graph.create_material_expression(material, kind, x, y)
    for name,value in settings.items():
        node.set_editor_property(name,value)
    return node


sources = {
    'Frame': expression(u.MaterialExpressionSceneTexture, -920, -360,
                        scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0),
    'Position': expression(u.MaterialExpressionWorldPosition, -920, -136),
    'Eye': expression(u.MaterialExpressionCameraPositionWS, -920, 20),
    'BackRay': expression(u.MaterialExpressionCameraVectorWS, -920, 155),
    'Relief': expression(u.MaterialExpressionTextureObjectParameter, -920, 320,
                         parameter_name='Relief',texture=u.load_asset('/Engine/EngineResources/WhiteSquareTexture')),
    'WorldMetres': expression(u.MaterialExpressionScalarParameter, -920, 820,
                              parameter_name='WorldMetres',default_value=1000.),
    'Season': expression(u.MaterialExpressionVectorParameter, -920, 620,
                         parameter_name='Season',default_value=u.LinearColor(0,1,0,1)),
}
pins = []
for name in sources:
    pin = u.CustomInput()
    pin.set_editor_property('input_name',name)
    pins.append(pin)
effect = expression(u.MaterialExpressionCustom, -400, 0, inputs=pins,
                    code=Path(__file__).with_suffix('.hlsl').read_text(encoding='utf-8'))
for name,source in sources.items():
    assert graph.connect_material_expressions(source, 'Color' if name=='Frame' else '',effect,name)
assert graph.connect_material_property(effect,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
graph.recompile_material(material)
assert library.save_loaded_asset(material,False)
u.log('Created overview pass ' + material.get_path_name())
