"""UE 5.7. Always import into a new disposable Stages project."""
from pathlib import Path
import unreal as u

saved = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())).resolve()
source = saved / 'Stages'
assert saved.parent.parent.name == 'Stages' and saved.parent.parent.parent.name == 'Saved'
assert source.is_dir()
rig = u.load_asset('/Game/Art/Lakeside/Mara_Skeleton')
paint = u.load_asset('/Game/Art/Lakeside/M_Paint')
assert rig and paint
target = '/Game/Art/Stages'
reopen = u.SystemLibrary.parse_param(u.SystemLibrary.get_command_line(), 'StageReopen')
for name in ('MaraLate', 'MaraLateCord', 'MaraWinterLate', 'MaraWinterLateCord'):
    path = target + '/' + name
    if not reopen:
        assert not u.EditorAssetLibrary.does_asset_exist(path)
        options = u.FbxImportUI()
        for key, value in dict(automated_import_should_detect_type=False, import_materials=False,
                import_textures=False, import_mesh=True, import_as_skeletal=True, import_animations=False,
                create_physics_asset=False, mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,
                skeleton=rig).items():
            options.set_editor_property(key, value)
        data = options.get_editor_property('skeletal_mesh_import_data')
        data.set_editor_property('vertex_color_import_option', u.VertexColorImportOption.REPLACE)
        data.set_editor_property('normal_import_method', u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        task = u.AssetImportTask()
        for key, value in dict(filename=str(source / (name + '.fbx')), destination_path=target,
                destination_name=name, automated=True, save=False, options=options).items():
            task.set_editor_property(key, value)
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        assert list(task.imported_object_paths) == [path + '.' + name], task.imported_object_paths
        mesh = u.load_asset(path)
        slot, = mesh.get_editor_property('materials')
        material = slot.copy()
        material.set_editor_property('material_interface', paint)
        mesh.set_editor_property('materials', [material])
        assert u.EditorAssetLibrary.save_loaded_asset(mesh, False)
    mesh = u.load_asset(path)
    assert mesh.get_editor_property('skeleton') == rig
    slot, = mesh.get_editor_property('materials')
    assert slot.get_editor_property('material_interface') == paint
    u.log('Stage skin ' + mesh.get_path_name())
u.log('Stage assets verified')
