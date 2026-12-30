"""UE 5.9.0 commandlet. Verify separate static geometry against the approved originals."""
from pathlib import Path
import unreal as u

library=u.EditorAssetLibrary
sub=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
config=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_config_dir()))/'DefaultGame.ini'
names=[line.split('=',1)[1] for line in config.read_text().splitlines() if line.startswith('+DistanceMesh=')]
assert 'Copse' in names and len(names)==len(set(names)), 'Missing distant woodland profile'
for name in names:
    assert name.isalpha()
    original='/Game/Art/Lakeside/'+name
    path='/Game/Art/Distance/'+name
    source=u.load_asset(original)
    assert source and sub.get_lod_count(source)==1
    if u.SystemLibrary.parse_param(u.SystemLibrary.get_command_line(),'BuildDistance'):
        mesh=(u.load_asset(path) if library.does_asset_exist(path) else library.duplicate_asset(original,path))
        assert mesh and mesh!=source
        options=u.StaticMeshReductionOptions()
        options.set_editor_property('auto_compute_lod_screen_size',False)
        options.set_editor_property('reduction_settings',[
            u.StaticMeshReductionSettings(percent_triangles=p,screen_size=z)
            for p,z in [(1.,1.),(.48,.044),(.21,.020),(.095,.009)]])
        sub.set_lods_with_notification(mesh,options,True)
        assert library.save_loaded_asset(mesh,False)
        continue
    assert library.does_asset_exist(path), 'No separate distant representation for '+name
    mesh=u.load_asset(path)
    assert sub.get_lod_count(mesh)==4
    faces=[mesh.get_num_triangles(i) for i in range(4)]
    sizes=list(sub.get_lod_screen_sizes(mesh))
    assert faces[0]==source.get_num_triangles(0)
    assert sub.get_number_verts(mesh,0)==sub.get_number_verts(source,0)
    assert all(a>b>0 for a,b in zip(faces,faces[1:])) and faces[-1]<faces[0]*.2
    assert all(mesh.get_num_sections(i)==1 for i in range(4))
    assert mesh.get_material(0)==source.get_material(0)
    assert len(sizes)==4 and sizes[0]>=.99 and .05>=sizes[1]>sizes[2]>sizes[3]>0
    u.log('Distance verified '+name+' faces='+str(faces)+' sizes='+str(sizes))
