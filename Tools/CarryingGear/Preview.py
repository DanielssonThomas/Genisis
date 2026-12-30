"""Read the protected cast in memory. Sample attachment and render comparison boards."""
import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

# Illustrative occupied, full and excess states. No inventory data enters the scene.
HEIGHTS = {'empty': None, 'occupied': -7, 'full': -3, 'excess': 1}
POSES = [('Walk', 1), ('Walk', 16), ('Reach', 24), ('Reach', 82), ('Walk', 8)]


def surface(mesh, matrix, faces=None):
    if faces is None:
        faces = [f.vertices[:] for f in mesh.polygons]
    return BVHTree.FromPolygons([matrix @ v.co for v in mesh.vertices], faces)


def fit(rig, body, gear, load, depth):
    chest = rig.pose.bones['Chest']
    rest = chest.bone.matrix_local.copy()
    assert (rest.translation - Vector((0, 0, 92))).length < .01
    mount = rest.translation + Vector((-30 - depth, 0, 24))
    shell = gear.data
    bindings = gear.vertex_groups['Bindings'].index
    anchor = {v.index for v in shell.vertices if any(g.group == bindings for g in v.groups)}
    walls = [p.vertices[:] for p in shell.polygons if p.vertices[0] not in anchor]
    loops = [[p.vertices[:] for p in shell.polygons if p.vertices[0] in anchor
              and side * shell.vertices[p.vertices[0]].co.y > 0] for side in (-1, 1)]
    assert walls and all(loops)
    wall = surface(shell, Matrix.Identity(4), walls)
    straps = [surface(shell, Matrix.Identity(4), faces) for faces in loops]
    loads = {state: surface(load.data, Matrix.Translation((0, 0, dz)))
             for state, dz in HEIGHTS.items() if dz is not None}
    for state, lining in loads.items():
        assert not wall.overlap(lining), ('lining crosses wall', state)
    samples = {}
    for action, frame in POSES:
        clip = bpy.data.actions[action]
        rig.animation_data.action = clip
        rig.animation_data.action_slot = clip.slots[0]
        bpy.context.scene.frame_set(frame)
        transform = rig.matrix_world @ chest.matrix @ rest.inverted() @ Matrix.Translation(mount)
        graph = bpy.context.evaluated_depsgraph_get()
        model = body.evaluated_get(graph)
        cast = surface(model.data, transform.inverted() @ model.matrix_world)
        contacts = [len(cast.overlap(loop)) for loop in straps]
        assert all(contacts), (body.name, action, frame, 'loose binding', contacts)
        assert not cast.overlap(wall), (body.name, action, frame, gear.name, 'crosses body')
        for state, lining in loads.items():
            assert not cast.overlap(lining), (body.name, action, frame, state)
        samples[f'{action}-{frame}'] = contacts
    return transform, samples


def board(path, people, gear, load, transform):
    # Snapshot one pose. Only the diagnostic scene receives the copies.
    graph = bpy.context.evaluated_depsgraph_get()
    models = [(bpy.data.meshes.new_from_object(o.evaluated_get(graph),
               preserve_all_data_layers=True, depsgraph=graph), o.matrix_world.copy()) for o in people]
    scene = bpy.data.scenes.new(gear.name + ' fit')
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.render.resolution_x = 1280
    scene.render.resolution_y = 1600
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    scene.view_settings.view_transform = 'Standard'
    shade = scene.display.shading
    shade.light = 'STUDIO'
    shade.color_type = 'VERTEX'
    shade.show_specular_highlight = False
    shade.show_cavity = True
    scene.world = bpy.data.worlds.new('Slate')
    scene.world.color = (.19, .23, .24)
    camera = bpy.data.cameras.new('Orthographic')
    camera.type = 'ORTHO'
    camera.ortho_scale = 5 * 220
    camera.clip_end = 3000
    scene.camera = eye = bpy.data.objects.new('Fit camera', camera)
    scene.collection.objects.link(eye)
    eye.location = (0, -1200, 0)
    eye.rotation_euler = Vector((0, 1, 0)).to_track_quat('-Z', 'Y').to_euler()
    tilted = (-1, -.65, .9)
    for row, ray in enumerate([(1, 0, 0), (0, -1, 0), (-1, 0, 0), tilted, tilted]):
        view = (-Vector(ray)).to_track_quat('-Z', 'Y').to_matrix().to_4x4()
        rotation = eye.rotation_euler.to_matrix().to_4x4() @ view.inverted()
        scale = Matrix.Scale(.32 if row == 4 else 1, 4)
        for col, dz in enumerate(HEIGHTS.values()):
            cell = Matrix.Translation(((col - 1.5) * 220, 0, (2 - row) * 220))
            pose = cell @ scale @ rotation @ Matrix.Translation((0, 0, -96))
            parts = models + [(gear.data, transform)]
            if dz is not None:
                parts.append((load.data, transform @ Matrix.Translation((0, 0, dz))))
            for mesh, matrix in parts:
                obj = bpy.data.objects.new(mesh.name, mesh)
                scene.collection.objects.link(obj)
                obj.matrix_world = pose @ matrix
    scene.render.filepath = str(path)
    bpy.ops.render.render(scene=scene.name, write_still=True)


def preview(out, cast, fits, parts):
    results = {}
    for name, depth in fits.items():
        bpy.ops.wm.open_mainfile(filepath=str(cast / (name + '.blend')), load_ui=False,
                                 use_scripts=False)
        people = [o for o in bpy.context.scene.objects if o.type == 'MESH']
        with bpy.data.libraries.load(str(out / (parts[0] + '.blend'))) as (_, dst):
            dst.objects = list(parts)
        gear, load = dst.objects
        transform, samples = fit(bpy.data.objects['Armature'], bpy.data.objects[name],
                                 gear, load, depth)
        board(out / (name + '.png'), people, gear, load, transform)
        results[name] = dict(depth_cm=depth, binding_face_pairs=samples)
    return dict(states_cm=HEIGHTS, pose=POSES[-1], fits=results)
