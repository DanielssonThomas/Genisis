"""UE 5.9.0 legacy FBX commandlet. Create once or reopen the fitted shell pairs."""
from hashlib import sha256
import json
from pathlib import Path
import re
import unreal as u


ROOT = Path(__file__).absolute().parents[2]
DEST = '/Game/Art/CarrierShells'
CONTENT = ROOT / 'Content/Art/CarrierShells'
PROFILES = ('Mara', 'MaraWinter', 'Medium', 'Finn', 'FinnWinter')


def require(ok, detail):
    if not ok:
        raise RuntimeError(f'CarrierShells refused {detail}')


def configure(obj, **settings):
    for key, value in settings.items():
        obj.set_editor_property(key, value)


def prepare(name, folder, source, editor, paint):
    options = u.FbxImportUI()
    configure(options, automated_import_should_detect_type=False, import_materials=False,
              import_textures=False, import_mesh=True, import_as_skeletal=False,
              import_animations=False, create_physics_asset=False,
              mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH)
    configure(options.get_editor_property('static_mesh_import_data'),
              combine_meshes=True, auto_generate_collision=False, build_nanite=False,
              generate_lightmap_u_vs=False, import_uniform_scale=1.0,
              vertex_color_import_option=u.VertexColorImportOption.REPLACE,
              normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    task = u.AssetImportTask()
    configure(task, filename=str(source), destination_name=name,
              destination_path=folder, automated=True, replace_existing=False,
              replace_existing_settings=False, save=False, options=options)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    path = f'{folder}/{name}.{name}'
    require(list(task.imported_object_paths) == [path], task.imported_object_paths)
    mesh, = task.get_objects()
    mesh.set_material(0, paint)
    if editor.is_section_collision_enabled(mesh, 0, 0):
        editor.enable_section_collision(mesh, False, 0, 0)
    return mesh


def main():
    args = u.SystemLibrary.get_command_line()
    label, = re.findall(r'(?:^|\s)-FittedTrial=([A-Za-z0-9_-]+)(?=\s|$)', args)
    trial = ROOT / 'Saved/CarryingGear' / label
    create = u.SystemLibrary.parse_param(args, 'CreateShells')
    require(create != u.SystemLibrary.parse_param(args, 'ReopenShells'), 'one mode')
    require(not create or not CONTENT.exists(), CONTENT)
    require(CONTENT.parent.resolve() == CONTENT.parent, 'linked destination')
    paint = u.load_asset('/Game/Art/Lakeside/M_Paint.M_Paint')
    require(isinstance(paint, u.Material), 'paint')
    u.load_module('StaticMeshEditor')
    editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    pending = []
    for profile in PROFILES:
        folder = f'{DEST}/{profile}'
        receipt = json.loads((trial / profile / 'export.json').read_text())
        for name in ('Basket', 'Pack'):
            source = trial / profile / (name + '.fbx')
            require(source.resolve(strict=True) == source and
                    sha256(source.read_bytes()).hexdigest() == receipt[name]['sha256'], source)
            path = f'{folder}/{name}.{name}'
            require(not create or not u.EditorAssetLibrary.does_asset_exist(path), path)
            mesh = prepare(name, folder, source, editor, paint) if create else u.load_asset(path)
            require(isinstance(mesh, u.StaticMesh) and mesh.get_path_name() == path, path)
            data = mesh.get_editor_property('asset_import_data')
            require(Path(data.get_first_filename()).resolve(strict=True) == source and
                    data.get_editor_property('normal_import_method') ==
                    u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS, 'source and normals')
            slot, = mesh.get_editor_property('static_materials')
            require(str(slot.get_editor_property('material_slot_name')) == 'Paint' and
                    mesh.get_material(0) == paint and editor.has_vertex_colors(mesh) and
                    editor.get_num_uv_channels(mesh, 0) == 1, 'paint and UVs')
            require(editor.get_simple_collision_count(mesh) == editor.get_convex_collision_count(mesh) == 0
                    and not editor.is_section_collision_enabled(mesh, 0, 0), 'collision')
            require(editor.get_lod_count(mesh) == 1 and mesh.get_num_sections(0) == 1 and
                    mesh.get_num_triangles(0) == receipt[name]['triangles'], path)
            box = mesh.get_bounding_box()
            require(43 < box.max.x < 60 and 9 < box.max.z < 14 and
                    abs(box.min.z + (24 if name == 'Basket' else 34)) < .02, box)
            pending.append((mesh, CONTENT / profile / (name + '.uasset')))
            u.log(f'CarrierShells {path} triangles={mesh.get_num_triangles(0)}')
    for mesh, output in pending:
        if create:
            require(not output.exists() and u.EditorAssetLibrary.save_loaded_asset(mesh, False), output)
        u.log(f'CarrierShells {output} sha256={sha256(output.read_bytes()).hexdigest()}')
    u.log('CarrierShells complete')


main()
