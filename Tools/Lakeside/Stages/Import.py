"""UE 5.9.0. Keep the pilot isolated and the runtime imports additive."""
from pathlib import Path
import unreal as u

saved = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())).resolve()
source = saved / 'Stages'
growth = u.SystemLibrary.parse_param(u.SystemLibrary.get_command_line(), 'StageGrowth')
if growth:
    source = saved / 'FamilyFBX'
else:
    assert saved.parent.parent.name == 'Stages' and saved.parent.parent.parent.name == 'Saved'
assert source.is_dir()
rig = u.load_asset('/Game/Art/Lakeside/Mara_Skeleton')
paint = u.load_asset('/Game/Art/Lakeside/M_Paint')
assert rig and paint
target = '/Game/Art/Stages'
reopen = u.SystemLibrary.parse_param(u.SystemLibrary.get_command_line(), 'StageReopen')
names = ('MaraLate', 'MaraLateCord', 'MaraWinterLate', 'MaraWinterLateCord')
if growth:
    names = [name + 'Growth' for name in ('Mara', 'Linn', 'MaraWinter', 'Finn', 'Birch', 'FinnWinter')]
    names += [name + 'Cord' for name in names[:3]]
    assert all((source / (name + '.fbx')).is_file() for name in names)
    # The protected material cannot be dirtied by editor auto-detection.
    if not paint.get_editor_property('used_with_morph_targets'):
        path = target + '/M_Fitted'
        if reopen:
            paint = u.load_asset(path)
        else:
            assert not u.EditorAssetLibrary.does_asset_exist(path)
            paint = u.EditorAssetLibrary.duplicate_asset('/Game/Art/Lakeside/M_Paint', path)
            paint.set_editor_property('used_with_morph_targets', True)
            u.MaterialEditingLibrary.recompile_material(paint)
            assert u.EditorAssetLibrary.save_loaded_asset(paint, False)
    assert paint.get_editor_property('used_with_morph_targets')
for name in names:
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
        if growth:
            data.set_editor_property('import_morph_targets', True)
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
if growth:
    import json
    actions = json.loads((source / 'actions.json').read_text())
    assert set(actions) == {'Mourn', 'Limp'}
    for label, count in actions.items():
        path = target + '/' + label
        if not reopen:
            assert not u.EditorAssetLibrary.does_asset_exist(path)
            options = u.FbxImportUI()
            for key, value in dict(automated_import_should_detect_type=False, import_materials=False,
                    import_textures=False, import_mesh=False, import_as_skeletal=True, import_animations=True,
                    create_physics_asset=False, mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION,
                    skeleton=rig).items():
                options.set_editor_property(key, value)
            options.anim_sequence_import_data.set_editor_property('use_default_sample_rate', True)
            task = u.AssetImportTask()
            for key, value in dict(filename=str(source / (label + '.fbx')), destination_path=target,
                    destination_name=label, automated=True, save=True, options=options).items():
                task.set_editor_property(key, value)
            u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            assert list(task.imported_object_paths) == [path + '.' + label]
        sequence = u.load_asset(path)
        assert sequence.get_editor_property('skeleton') == rig
        assert abs(sequence.get_play_length() - count / 30) < .001
        u.log('Stage motion ' + sequence.get_path_name())
u.log('Stage assets verified')
