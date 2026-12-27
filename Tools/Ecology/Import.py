"""UE 5.7 legacy FBX reader. Only Ecology and the new Fox subtree are writable."""
from pathlib import Path
import json
import unreal as u
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Ecology/FBX'
args=u.SystemLibrary.get_command_line()
reading=u.SystemLibrary.parse_param(args,'ReadBack')
lib=u.EditorAssetLibrary
wood=u.load_asset('/Game/Art/Lakeside/M_WoodPaint')
paint=u.load_asset('/Game/Art/Lakeside/M_Paint')
assert paint and wood


def transfer(name,rig=None,frames=0):
    animated=frames>0
    static=not name.startswith('Fox')
    dest='/Game/Art/Ecology/' if static else '/Game/Art/Wildlife/Fox/'
    if not reading:
        opt=u.FbxImportUI()
        kind=u.FBXImportType
        mode=kind.FBXIT_STATIC_MESH if static else kind.FBXIT_ANIMATION if animated else kind.FBXIT_SKELETAL_MESH
        for k,v in dict(automated_import_should_detect_type=False,import_materials=False,import_textures=False,
                        import_mesh=not animated,import_as_skeletal=not static,import_animations=animated,
                        create_physics_asset=False,skeleton=rig,mesh_type_to_import=mode).items():
            opt.set_editor_property(k,v)
        if animated:
            opt.anim_sequence_import_data.set_editor_property('use_default_sample_rate',True)
        else:
            data=opt.get_editor_property('static_mesh_import_data' if static else 'skeletal_mesh_import_data')
            data.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
            data.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
            if static:
                data.set_editor_property('combine_meshes',True)
                data.set_editor_property('auto_generate_collision',False)
                data.set_editor_property('generate_lightmap_u_vs',False)
        task=u.AssetImportTask()
        for k,v in dict(filename=str(src/(name+'.fbx')),destination_path=dest,destination_name=name,
                        automated=True,replace_existing=True,replace_existing_settings=True,save=True,options=opt).items():
            task.set_editor_property(k,v)
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        assert dest+name+'.'+name in list(task.imported_object_paths),task.imported_object_paths
        obj=u.load_asset(dest+name)
        if static:
            obj.set_material(0,wood)
            sub=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
            lod=u.StaticMeshReductionOptions()
            lod.set_editor_property('auto_compute_lod_screen_size',False)
            lod.set_editor_property('reduction_settings',[u.StaticMeshReductionSettings(percent_triangles=p,screen_size=z)
                for p,z in [(1.,1.),(.49,.19),(.17,.067)]])
            sub.set_lods_with_notification(obj,lod,False)
        elif not animated:
            slot=obj.get_editor_property('materials')[0].copy()
            slot.set_editor_property('material_interface',paint)
            obj.set_editor_property('materials',[slot])
            lib.save_loaded_asset(obj.get_editor_property('skeleton'),False)
        lib.save_loaded_asset(obj,False)
    obj=u.load_asset(dest+name)
    if rig: assert obj.get_editor_property('skeleton')==rig,name
    if animated: assert abs(obj.get_play_length()-frames/30)<.001,name
    elif static:
        assert obj.get_material(0)==wood
        assert u.get_editor_subsystem(u.StaticMeshEditorSubsystem).get_lod_count(obj)==3
    else: assert obj.get_editor_property('materials')[0].get_editor_property('material_interface')==paint
    u.log('Eco verified '+obj.get_path_name())
    return obj


if not u.SystemLibrary.parse_param(args,'OnlyFox'):
    for tree in ['SilverBirch','RiverWillow','BirchGrove','WillowGrove','Herbs','Fungi']:
        transfer(tree)
if not u.SystemLibrary.parse_param(args,'OnlyPlants'):
    prior='/Game/Art/Wildlife/Fox/Fox_Skeleton'
    mesh=transfer('Fox',u.load_asset(prior) if lib.does_asset_exist(prior) else None)
    skeleton=mesh.get_editor_property('skeleton')
    assert skeleton and skeleton.get_path_name().split('.')[0]==prior
    for name,length in json.loads((src/'Fox.json').read_text()).items():
        transfer(name,skeleton,length)
u.log('Ecology imports verified')
