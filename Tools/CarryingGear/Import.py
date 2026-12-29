"""Single-use UE 5.7.4 commandlet for the reviewed Basket trial, or a read-only reopen."""
from hashlib import sha256
from pathlib import Path
import re
import stat
import unreal as u


SCRIPT = Path(__file__).absolute()
ROOT = SCRIPT.parents[2]
CONTENT = ROOT / 'Content'
OUT = CONTENT / 'Art/CarryingGear'
DEST = '/Game/Art/CarryingGear'
PAINT = '/Game/Art/Lakeside/M_Paint.M_Paint'
FBX = {
    'Basket': '4c81686a5f0bc899068d32abda31f44e271153fb3a87e0e40627c1f0d0245cd9',
    'Load': '36c5239f5612167489faac17bae8fccb75ad367556e655eb61abc756fb592135',
}
LIB = u.EditorAssetLibrary


def require(ok, detail):
    if not ok:
        raise RuntimeError(f'CarryingGear refused {detail}')


def direct(path):
    info = path.lstat()
    require(not info.st_file_attributes & stat.FILE_ATTRIBUTE_REPARSE_POINT, path)
    require(path.is_dir() or (path.is_file() and info.st_nlink == 1), path)
    return path


def trial_folder(args):
    values = [arg.partition('=')[2] for arg in args.split()
              if arg.partition('=')[0].lower() == '-geartrial']
    require(len(values) == 1 and re.fullmatch(r'Basket-[a-zA-Z0-9_-]{1,32}', values[0]),
            'expected one -GearTrial=Basket-<label>')
    return ROOT / 'Saved/CarryingGear' / values[0]


TRIAL = trial_folder(u.SystemLibrary.get_command_line())


def digest(path):
    return sha256(direct(path).read_bytes()).hexdigest()


def provenance():
    for path in reversed(TRIAL.parents):
        direct(path)
    direct(TRIAL)
    for name, expected in FBX.items():
        path = TRIAL / (name + '.fbx')
        require(digest(path) == expected, path)
    require(digest(TRIAL / 'export.json') ==
            '9ef53337f60a2fe87b1e711d659d59791ffbd1b97d49efba73697c2fd8f610fb', 'export receipt')
    require(digest(TRIAL / 'audit.json') ==
            'bef4146460f090d9a90259b50cbc47e66e4be4d5ac54ec01a56424408500341f', 'audit receipt')


def inventory(folder):
    files = {}
    for path in direct(folder).iterdir():
        if direct(path).is_dir():
            files.update(inventory(path))
        else:
            files[path] = digest(path)
    return files


def guard(expected, writable):
    provenance()
    require(inventory(CONTENT) == expected, 'unexpected Content change')
    dirty = {p.get_path_name() for p in u.EditorLoadingAndSavingUtils.get_dirty_content_packages()}
    require(dirty <= {f'{DEST}/{name}' for name in writable}, dirty)
    require(not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(), 'dirty world')


def configure(obj, **settings):
    for key, value in settings.items():
        obj.set_editor_property(key, value)


def prepare(name, editor, paint):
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
    configure(task, filename=str(TRIAL / (name + '.fbx')), destination_name=name,
              destination_path=DEST, automated=True, replace_existing=False,
              replace_existing_settings=False, save=False, options=options)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    path = f'{DEST}/{name}.{name}'
    require(list(task.imported_object_paths) == [path], task.imported_object_paths)
    mesh, = task.get_objects()
    require(isinstance(mesh, u.StaticMesh) and mesh.get_path_name() == path, path)
    require(mesh.get_num_sections(0) == 1, name)
    mesh.set_material(0, paint)
    if editor.is_section_collision_enabled(mesh, 0, 0):
        editor.enable_section_collision(mesh, False, 0, 0)
    return mesh


def inspect(name, mesh, editor, paint):
    require(isinstance(mesh, u.StaticMesh) and mesh.get_path_name() == f'{DEST}/{name}.{name}', name)
    data = mesh.get_editor_property('asset_import_data')
    require(isinstance(data, u.FbxStaticMeshImportData) and
            Path(data.get_first_filename()).resolve(strict=True) == TRIAL / (name + '.fbx'), data)
    require(data.get_editor_property('normal_import_method') ==
            u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS, 'normals')
    slot, = mesh.get_editor_property('static_materials')
    require(str(slot.get_editor_property('material_slot_name')) == 'Paint' and
            mesh.get_material(0) == paint, slot)
    require(editor.has_vertex_colors(mesh) and editor.get_num_uv_channels(mesh, 0) == 1, 'paint or UV')
    require(editor.get_lod_count(mesh) == 1 and mesh.get_num_sections(0) == 1, name)
    require(editor.get_simple_collision_count(mesh) == editor.get_convex_collision_count(mesh) == 0
            and not editor.is_section_collision_enabled(mesh, 0, 0), 'collision')
    vertices, triangles = (1712, 3412) if name == 'Basket' else (384, 764)
    require(mesh.get_num_triangles(0) == triangles and mesh.get_num_vertices(0) >= vertices, name)
    box = mesh.get_bounding_box()
    lo, hi = box.min, box.max
    if name == 'Basket':
        require(abs(lo.x + 11.8) < .02 and 20 < hi.x < 25 and
                abs(lo.y + 19.2) < .02 and abs(hi.y - 19.2) < .02 and
                abs(lo.z + 24) < .02 and 4 < hi.z < 10, box)
    else:
        require(-8 < lo.x < -7 and 7 < hi.x < 8 and -15 < lo.y < -13 and 13 < hi.y < 15
                and abs(lo.z + 9) < .02 and abs(hi.z - 10) < .02, box)
    u.log(f'Gear117 {name} source={FBX[name]} triangles={triangles} vertices={mesh.get_num_vertices(0)} '
          f'cm={box} Paint={PAINT} nonwhite=True collision=False')


def main():
    args = u.SystemLibrary.get_command_line()
    require(u.SystemLibrary.get_engine_version().startswith('5.7.4-51494982'), 'engine')
    require('-run=pythonscript' in args.lower() and
            all(u.SystemLibrary.parse_param(args, flag) for flag in ('unattended', 'NullRHI', 'NoSound')),
            'headless commandlet flags')
    require('-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False' in args and
            not u.SystemLibrary.get_console_variable_bool_value('Interchange.FeatureFlags.Import.FBX'),
            'Interchange FBX')
    modes = [m for m in ('GearImport', 'GearReopen') if u.SystemLibrary.parse_param(args, m)]
    require(len(modes) == 1, modes)
    create = modes[0] == 'GearImport'
    provenance()
    tools = direct(ROOT / 'Tools')
    gear = direct(tools / 'CarryingGear')
    require(SCRIPT == direct(gear / 'Import.py'), 'script')
    project = direct(ROOT / 'Genisis.uproject')
    require(project.is_file() and
            Path(u.Paths.convert_relative_path_to_full(u.Paths.get_project_file_path())) == project, 'project')
    require(Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) == CONTENT, CONTENT)
    expected = inventory(CONTENT)
    outputs = {name: OUT / (name + '.uasset') for name in FBX}
    if create:
        registry = u.AssetRegistryHelpers.get_asset_registry()
        require(not OUT.exists() and not registry.get_assets_by_path(DEST, True), 'existing destination')
    else:
        require(set(direct(OUT).iterdir()) == set(outputs.values()), 'reopen inventory')
    require(expected[CONTENT / 'Art/Lakeside/M_Paint.uasset'] ==
            '767263c0cb944117df3f51bbad51a622f588fb29122085f025e323e176d1473f', PAINT)
    paint = u.load_asset(PAINT)
    require(isinstance(paint, u.Material) and paint.get_path_name() == PAINT, PAINT)
    u.load_module('StaticMeshEditor')
    editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    require(editor, 'mesh subsystem')
    guard(expected, ())
    meshes = {}
    for name in FBX:
        path = f'{DEST}/{name}.{name}'
        if create:
            require(not LIB.does_asset_exist(path), path)
            meshes[name] = prepare(name, editor, paint)
        else:
            meshes[name] = u.load_asset(path)
        inspect(name, meshes[name], editor, paint)
        guard(expected, meshes if create else ())

    if create:
        for name, output in outputs.items():
            guard(expected, meshes)
            require(not output.exists() and LIB.save_loaded_asset(meshes[name], False), output)
            expected[output] = digest(output)
    guard(expected, ())
    require(set(direct(OUT).iterdir()) == set(outputs.values()), 'unexpected output')
    for output in outputs.values():
        u.log(f'Gear117 {output.name} SHA256={expected[output]}')
    u.log(f'Gear117 {modes[0]} complete')


main()
