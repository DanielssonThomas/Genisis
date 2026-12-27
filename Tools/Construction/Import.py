"""UE 5.7 legacy FBX in this process only. Never write the shared material."""
from pathlib import Path
import unreal as u
source=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'M4/FBX'
root='/Game/Art/Architecture'
paint=u.load_asset('/Game/Art/Lakeside/M_WoodPaint')
assert paint
files=sorted(source.glob('*.fbx'))
assert files
for path in files:
    name=path.stem
    task=u.AssetImportTask()
    opt=u.FbxImportUI()
    for k,v in dict(filename=str(path),destination_name=name,destination_path=root,automated=True,
                    replace_existing=True,replace_existing_settings=True,save=True,options=opt).items():
        task.set_editor_property(k,v)
    for k,v in dict(automated_import_should_detect_type=False,import_materials=False,import_textures=False,
                    import_mesh=True,import_as_skeletal=False,import_animations=False,
                    mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH).items():
        opt.set_editor_property(k,v)
    data=opt.get_editor_property('static_mesh_import_data')
    for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,
                    vertex_color_import_option=u.VertexColorImportOption.REPLACE,
                    normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
        data.set_editor_property(k,v)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh=u.load_asset(root+'/'+name)
    assert mesh and mesh.get_path_name() in list(task.imported_object_paths),name
    mesh.set_material(0,paint)
    assert u.EditorAssetLibrary.save_loaded_asset(mesh,False)
    box=mesh.get_bounding_box()
    if name=='Survey': assert abs(box.max.z-46)<.1 and abs(box.max.y-156.6)<1
    if name=='BoughFrame': assert box.min.x < -129 and 226<box.max.z<240
    assert mesh.get_material(0)==paint and len(mesh.get_editor_property('static_materials'))==1
    u.log('M4 imported '+name+' '+str(box))
u.log('M4 verified '+str(len(files)))
