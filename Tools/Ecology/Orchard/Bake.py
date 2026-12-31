"""Blender 5.3.1. Export each stand and its aligned crop at a common ground pivot."""
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector

root = Path(__file__).resolve().parents[3]
src = root/'Art/Ecology/Orchard'
out = root/'Saved/Ecology/Orchard'
out.mkdir(parents=True,exist_ok=True)
sys.dont_write_bytecode = True
sys.path[:0] = [str(src),str(root/'Art/Lakeside')]
import trees
import tropics


def preview(name, parts):
    for obj in bpy.context.scene.objects:
        obj.hide_render = obj not in parts
    scene = bpy.context.scene
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.render.resolution_x = scene.render.resolution_y = 760
    scene.render.resolution_percentage = 100
    scene.view_settings.view_transform = 'Standard'
    shade = scene.display.shading
    shade.color_type = 'VERTEX'
    shade.show_specular_highlight = False
    shade.show_cavity = True
    cam = bpy.data.cameras.new('Ortho')
    cam.type = 'ORTHO'
    cam.clip_end = 5000
    scene.camera = eye = bpy.data.objects.new('Review',cam)
    scene.collection.objects.link(eye)
    box = parts[0].bound_box
    top = max(p[2] for p in box)
    cam.ortho_scale = max(*parts[0].dimensions,top)*1.23
    for i,(angle,elevation) in enumerate([(0,.09),(90,.09),(180,.09),(47,.49)]):
        ray = Vector((math.cos(math.radians(angle)),math.sin(math.radians(angle)),elevation))
        eye.location = Vector((0,0,top*.49))+ray*cam.ortho_scale*1.5
        eye.rotation_euler = (-ray).to_track_quat('-Z','Y').to_euler()
        scene.render.filepath = str(out/f'{name}{i}.png')
        bpy.ops.render.render(write_still=True)


def bake(name):
    path = src/f'{name}.blend'
    if 'edit' not in sys.argv:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene = bpy.context.scene
        scene.unit_settings.system = 'METRIC'
        scene.unit_settings.scale_length = .01
        bpy.context.preferences.filepaths.save_version = 0
        parts = tropics.palm() if name=='Coconut' else tropics.banana() if name=='Banana' else trees.grow(name)
        for part,suffix in zip(parts,['','Fruit','Stump']):
            obj = part.finish(name+suffix)
            if suffix=='Stump': obj.location.x = 480
        bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)
    bpy.ops.wm.open_mainfile(filepath=str(path))
    for obj in bpy.context.scene.objects:
        assert obj.type=='MESH' and obj.data.color_attributes['Paint'] and len(obj.data.uv_layers)==1
        assert obj.scale[:] == (1,1,1) and obj.rotation_euler[:] == (0,0,0)
        obj.location = (0,0,0)
        bpy.ops.object.select_all(action='DESELECT')
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        bpy.ops.export_scene.fbx(filepath=str(out/f'{obj.name}.fbx'),use_selection=True,
            apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',
            mesh_smooth_type='FACE',colors_type='SRGB',bake_anim=False,path_mode='STRIP')
        print('ORCHARD',obj.name,len(obj.data.loop_triangles),obj.dimensions[:])
    if 'preview' in sys.argv:
        preview(name,[bpy.data.objects[name],bpy.data.objects[name+'Fruit']])
        if name+'Stump' in bpy.data.objects: preview(name+'Stump',[bpy.data.objects[name+'Stump']])


for species in sys.argv[sys.argv.index('--')+1:]:
    if species not in ('edit','preview'): bake(species)
