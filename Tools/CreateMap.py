import unreal

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert levels.new_level("/Game/Maps/Clearing")
spawn = unreal.EditorLevelLibrary.spawn_actor_from_class
spawn(unreal.PlayerStart, unreal.Vector(0, 0, 110))
ground = spawn(unreal.StaticMeshActor, unreal.Vector(0, 0, -50))
ground.static_mesh_component.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Cube"))
ground.set_actor_scale3d(unreal.Vector(256, 256, 1))
spawn(unreal.DirectionalLight, unreal.Vector(0, 0, 800), unreal.Rotator(0, -50, 30))
assert levels.save_current_level()
