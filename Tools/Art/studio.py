from meshkit import *

def studio(center, span, offset=(.32,-1,.34), size=(1280,640), samples=16, transparent=False):
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.cycles.samples=samples
    scene.cycles.use_denoising=True
    scene.cycles.max_bounces=4
    scene.cycles.diffuse_bounces=2
    scene.render.resolution_percentage=100
    scene.render.resolution_x,scene.render.resolution_y=size
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA' if transparent else 'RGB'
    scene.render.film_transparent=transparent
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.render.threads_mode='FIXED'
    scene.render.threads=6
    w=bpy.data.worlds.new('Almond')
    w.use_nodes=True
    w.node_tree.nodes['Background'].inputs[0].default_value=(.83,.93,1,1)
    w.node_tree.nodes['Background'].inputs[1].default_value=.68
    scene.world=w
    def light(name,pos,power,shade,size):
        source=bpy.data.lights.new(name,'AREA')
        source.energy=power*span*span
        source.color=shade
        source.shape='DISK'
        source.size=span*size
        ob=bpy.data.objects.new(name,source)
        scene.collection.objects.link(ob)
        ob.location=Vector(center)+Vector(pos)*span
        ob.rotation_euler=(-Vector(pos)).to_track_quat('-Z','Y').to_euler()
    light('Morning',(-.56,-.7,1.16),23,(1,.86,.66),.67)
    light('Window',(.73,-.32,.32),5.5,(.75,.88,1),.7)
    light('Sky',(.27,.6,.93),20,(1,.94,.76),.55)
    data=bpy.data.cameras.new('Portrait')
    cam=bpy.data.objects.new('Portrait',data)
    scene.collection.objects.link(cam)
    cam.location=Vector(center)+Vector(offset)*span*1.7
    cam.rotation_euler=(-Vector(offset)).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO'
    cam.data.ortho_scale=span
    data.clip_end=span*12
    scene.camera=cam
    return cam

def render(file):
    if "--meshes-only" in sys.argv: return
    bpy.context.scene.render.filepath=str(file)
    bpy.ops.render.render(write_still=True)
