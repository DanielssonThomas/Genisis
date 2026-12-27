"""Import only named actions against the published UE skeletons."""
import unreal as u,json
from pathlib import Path
src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Motion'
manifest=json.loads((src/'manifest.json').read_text())
dest='/Game/Art/Motion' if manifest['batch']=='Generated' else '/Game/Art/Expression'
for label,(body,count) in manifest['actions'].items():
    rig=u.load_asset('/Game/Art/Lakeside/'+body+'_Skeleton')
    assert rig
    options=u.FbxImportUI()
    for k,v in dict(automated_import_should_detect_type=False,import_materials=False,import_textures=False,
                    import_mesh=False,import_as_skeletal=True,import_animations=True,create_physics_asset=False,
                    mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION,skeleton=rig).items():
        options.set_editor_property(k,v)
    options.anim_sequence_import_data.set_editor_property('use_default_sample_rate',True)
    task=u.AssetImportTask()
    for k,v in dict(filename=str(src/(label+'.fbx')),destination_path=dest,destination_name=label,
                    automated=True,replace_existing=True,replace_existing_settings=True,save=True,options=options).items():
        task.set_editor_property(k,v)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    obj=u.load_asset(dest+'/'+label)
    assert obj and obj.get_path_name() in list(task.imported_object_paths),label
    assert obj.get_editor_property('skeleton')==rig and abs(obj.get_play_length()-count/30)<.001,label
    u.log('MOTION imported '+obj.get_path_name())
u.log('MOTION ready')
