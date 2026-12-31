"""UE 5.9. Only the orchard set is writable. Match the pinned Riverbank import."""
from pathlib import Path
import unreal as u

src = Path(__file__).resolve().parents[3]/'Saved/Ecology/Orchard'
root = '/Game/Art/Ecology'
args = u.SystemLibrary.get_command_line()
wood = u.load_asset('/Game/Art/Lakeside/M_WoodPaint')
assert wood
u.load_module('StaticMeshEditor')
editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
levels = [(1.,1.),(.49,.19),(.17,.067)]


def configure(obj, **settings):
    for k,v in settings.items(): obj.set_editor_property(k,v)


def transfer(name):
    opt = u.FbxImportUI()
    configure(opt, automated_import_should_detect_type=False,import_materials=False,import_textures=False,
              import_mesh=True,import_as_skeletal=False,import_animations=False,create_physics_asset=False,
              mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH)
    configure(opt.get_editor_property('static_mesh_import_data'),combine_meshes=True,build_nanite=False,
              auto_generate_collision=False,generate_lightmap_u_vs=False,
              vertex_color_import_option=u.VertexColorImportOption.REPLACE,
              normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    task = u.AssetImportTask()
    configure(task,filename=str(src/f'{name}.fbx'),destination_name=name,destination_path=root,
              automated=True,replace_existing=True,replace_existing_settings=True,save=False,options=opt)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    assert list(task.imported_object_paths)==[f'{root}/{name}.{name}']
    mesh, = task.get_objects()
    mesh.set_material(0,wood)
    lod = u.StaticMeshReductionOptions()
    configure(lod,auto_compute_lod_screen_size=False,reduction_settings=[
        u.StaticMeshReductionSettings(percent_triangles=p,screen_size=z) for p,z in levels])
    editor.set_lods_with_notification(mesh,lod,True)
    # The legacy FBX reimport can retain the previous render thresholds.
    # Apply the same sizes to both render and source data before saving.
    assert editor.set_lod_screen_sizes(mesh,[z for _,z in levels])
    assert u.EditorAssetLibrary.save_loaded_asset(mesh,False)


def verify(name):
    mesh = u.load_asset(f'{root}/{name}')
    assert mesh and mesh.get_path_name()==f'{root}/{name}.{name}'
    assert mesh.get_material(0)==wood and len(mesh.get_editor_property('static_materials'))==1
    assert editor.has_vertex_colors(mesh) and editor.get_num_uv_channels(mesh,0)==1
    assert editor.get_simple_collision_count(mesh)==editor.get_convex_collision_count(mesh)==0
    assert editor.get_lod_count(mesh)==len(levels)
    sizes = list(editor.get_lod_screen_sizes(mesh))
    assert len(sizes)==len(levels) and all(abs(z-expected)<.001 for z,(_,expected) in zip(sizes,levels)), sizes
    faces = [mesh.get_num_triangles(i) for i in range(len(levels))]
    assert faces[0]>faces[1]>faces[2]>0 and all(mesh.get_num_sections(i)==1 for i in range(len(levels)))
    box = mesh.get_bounding_box()
    if name.endswith('Stump'): assert box.min.z < -40 and 30 < box.max.z < 50
    elif name.endswith('Fruit'): assert box.min.z>80
    else: assert box.min.z < -40 and 330<box.max.z<850
    u.log(f'Orchard {name} triangles={faces} radius={mesh.get_bounds().sphere_radius:.2f} box={box}')


names = [n for n in ('Apple','Plum','Mango','Coconut','Banana') if u.SystemLibrary.parse_param(args,'Orchard'+n)]
assert names
for name in names:
    for suffix in ('','Fruit') if name=='Banana' else ('','Fruit','Stump'):
        if not u.SystemLibrary.parse_param(args,'ReadBack'): transfer(name+suffix)
        verify(name+suffix)
u.log('Orchard verified')
