import unreal


def start(delta):
    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor.get_editor_world()
    if world and world.get_name() == "Clearing":
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).editor_request_begin_play()


handle = unreal.register_slate_post_tick_callback(start)
