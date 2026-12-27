"""Workbench stills from the actual editable scene. Run in Blender after Bake."""
from pathlib import Path
import bpy,sys,subprocess
from mathutils import Vector
root=Path(__file__).resolve().parents[2]
study='--joints' in sys.argv
batch=sys.argv[-1] if '--batch' in sys.argv else 'Generated'
if batch!='Generated':
    source=root/'Art'/'Motion'/batch/'Mara.blend'
    with bpy.data.libraries.load(str(source)) as (src,_):
        labels=list(src.actions)
    with bpy.data.libraries.load(str(root/'Art'/'Lakeside'/'Mara.blend')) as (src,_):
        labels=sorted(set(labels)-set(src.actions))
    for label in labels:
        bpy.ops.wm.open_mainfile(filepath=str(source))
        rig=bpy.data.objects['Armature']
        action=bpy.data.actions[label]
        rig.animation_data.action=action
        rig.animation_data.action_slot=action.slots[0]
        scene=bpy.context.scene
        scene.render.engine='BLENDER_WORKBENCH'
        scene.display.shading.color_type='VERTEX'
        scene.render.resolution_percentage=100
        scene.render.resolution_x=scene.render.resolution_y=320
        cam=bpy.data.cameras.new('Review')
        cam.type='ORTHO'
        cam.ortho_scale=213
        scene.camera=obj=bpy.data.objects.new('Review',cam)
        scene.collection.objects.link(obj)
        look=Vector((12,0,85))
        for j,offset in enumerate([(350,-60,18),(75,-350,40),(-310,160,40)]):
            obj.location=look+Vector(offset)
            obj.rotation_euler=(look-obj.location).to_track_quat('-Z','Y').to_euler()
            for i,t in enumerate([0,.24,.46,.58,.77,1]):
                scene.frame_set(1+round(t*(action.frame_range[1]-1)))
                scene.render.filepath=str(root/'Saved'/'Motion'/label/f'{j*6+i:02}.png')
                bpy.ops.render.render(write_still=True)
    sys.exit(0)
samples=[('Mara','Reach'),('Mara','Scoop'),('Mara','Bite'),('Hare','Spring')]
for name,label in (samples if study else [('Mara','Pace'),('Hare','Spring')]):
    bpy.ops.wm.open_mainfile(filepath=str(root/'Art'/'Motion'/'Generated'/(name+'.blend')))
    rig=bpy.data.objects['Armature']
    a=bpy.data.actions[label]
    rig.animation_data.action=a
    rig.animation_data.action_slot=a.slots[0]
    scene=bpy.context.scene
    scene.render.engine='BLENDER_WORKBENCH'
    scene.display.shading.color_type='VERTEX'
    scene.display.shading.show_cavity=True
    scene.render.resolution_percentage=100
    scene.render.resolution_x=scene.render.resolution_y=320
    cam=bpy.data.cameras.new('Review')
    cam.type='ORTHO'
    cam.ortho_scale=112 if name=='Hare' else 211
    scene.camera=obj=bpy.data.objects.new('Review',cam)
    scene.collection.objects.link(obj)
    look=Vector((0,0,45 if name=='Hare' else 85))
    obj.location=look+Vector((130,-350,62))
    obj.rotation_euler=(look-obj.location).to_track_quat('-Z','Y').to_euler()
    if study:
        scene.render.resolution_x=720
        scene.render.resolution_y=600
        cam.ortho_scale=130 if label=='Bite' else 150 if name=='Hare' else 155
        look=Vector((18,0,108 if label=='Bite' else 46 if name=='Hare' else 56))
        obj.location=look+Vector((74,-350,24))
        obj.rotation_euler=(look-obj.location).to_track_quat('-Z','Y').to_euler()
        folder=root/'Saved'/'Motion'/label
        folder.mkdir(exist_ok=True)
    total=int(a.frame_range[1])
    for i in range(total if study else 8):
        scene.frame_set(1+(i if study else round(i*(total-1)/8)))
        path=folder/('%04d.png'%i) if study else root/'Saved'/'Motion'/(name+str(i)+'.png')
        scene.render.filepath=str(path)
        bpy.ops.render.render(write_still=True)
    if study:
        output=root/'Saved'/'Lake'/('Rig'+label+'.mp4')
        output.parent.mkdir(exist_ok=True)
        subprocess.run(['ffmpeg','-loglevel','error','-y','-framerate','15','-i',str(folder/'%04d.png'),
                        '-frames:v',str(total),'-c:v','libx264','-crf','15','-pix_fmt','yuv420p',
                        '-movflags','+faststart',str(output)],check=True)
