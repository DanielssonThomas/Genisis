"""UE 5.7 legacy FBX import. The published Lakeside shader is read only."""
from pathlib import Path
import json
import unreal as u

src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Wildlife'
args=u.SystemLibrary.get_command_line()
dest='/Game/Art/Wildlife/'
paint=u.load_asset('/Game/Art/Lakeside/M_Paint')
assert paint
lib=u.EditorAssetLibrary


def transfer(name,rig=None,frames=0):
    anim=frames>0
    opt=u.FbxImportUI()
    for k,v in dict(automated_import_should_detect_type=False,import_materials=False,
                    import_textures=False,import_mesh=not anim,import_as_skeletal=True,
                    import_animations=anim,create_physics_asset=False,skeleton=rig,
                    mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION if anim else
                    u.FBXImportType.FBXIT_SKELETAL_MESH).items():
        opt.set_editor_property(k,v)
    if anim:
        opt.anim_sequence_import_data.set_editor_property('use_default_sample_rate',True)
    else:
        data=opt.get_editor_property('skeletal_mesh_import_data')
        data.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
        data.set_editor_property('normal_import_method',u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    task=u.AssetImportTask()
    for k,v in dict(filename=str(src/(name+'.fbx')),destination_path=dest+species,destination_name=name,
                    automated=True,replace_existing=True,replace_existing_settings=True,save=True,options=opt).items():
        task.set_editor_property(k,v)
    if not u.SystemLibrary.parse_param(args,'ReadBack'):
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        assert path+name+'.'+name in list(task.imported_object_paths),task.imported_object_paths
        obj=u.load_asset(path+name)
        if not anim:
            slots=obj.get_editor_property('materials')
            assert len(slots)==1
            slot=slots[0].copy()
            slot.set_editor_property('material_interface',paint)
            obj.set_editor_property('materials',[slot])
        lib.save_loaded_asset(obj,False)
    obj=u.load_asset(path+name)
    if rig: assert obj.get_editor_property('skeleton')==rig,name
    if anim: assert abs(obj.get_play_length()-frames/30)<.001,name
    else: assert obj.get_editor_property('materials')[0].get_editor_property('material_interface')==paint
    u.log('WILD checked '+obj.get_path_name())
    return obj


for species in ('Bear','Boar','Deer'):
    if not u.SystemLibrary.parse_param(args,species): continue
    path=dest+species+'/'
    prior=path+species+'_Skeleton'
    mesh=transfer(species,u.load_asset(prior) if lib.does_asset_exist(prior) else None)
    skeleton=mesh.get_editor_property('skeleton')
    assert skeleton and skeleton.get_path_name().split('.')[0]==prior
    if not u.SystemLibrary.parse_param(args,'ReadBack'):
        assert lib.save_loaded_asset(skeleton,False)
        assert lib.save_loaded_asset(mesh,False)
    for name,length in json.loads((src/(species+'.json')).read_text()).items():
        transfer(name,skeleton,length)
    u.log('WILD ready '+species)
