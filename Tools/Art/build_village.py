"""Assemble one editable Blender scene from the placement exported by place_orchard.py.
This script runs in its own --background --factory-startup Blender process.
"""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *

reset()
data=OUT
layout=json.loads((data/'Layout/Orchard.json').read_text(encoding='utf8'))
parts=json.loads((data/'Residents.json').read_text(encoding='utf8'))
assets={}
for file in ['Residents','Buildings','Garden','Items','Landscape','Facades']:
    with bpy.data.libraries.load(str(data/(file+'.blend')),link=False) as (src,dst):
        dst.meshes=[name for name in src.meshes if name.startswith('SM_')]
    for m in dst.meshes:
        assets[m.name]=m

groups={'':bpy.context.scene.collection}
def collection(path):
    if path not in groups:
        parent,_,name=path.rpartition('/')
        group=bpy.data.collections.new(name)
        collection(parent).children.link(group)
        groups[path]=group
    return groups[path]

def place(name,model,group,parent=None,loc=(0,0,0)):
    obj=bpy.data.objects.new(name,assets[model] if model else None)
    group.objects.link(obj)
    obj.parent=parent
    obj.location=loc
    if not model:
        obj.empty_display_type='PLAIN_AXES'
        obj.empty_display_size=24
    return obj

for entry in layout:
    x,y,z=entry['xyz']
    name=entry['name']
    yaw=entry['yaw']
    if entry['group']=='Residents':
        group=collection('Residents/'+name)
        root=place(name,None,group)
        joints={}
        for mesh,spec in parts.items():
            if spec['folder'].split('/')[-1]!=name:continue
            joint=mesh.split('_')[-1]
            joints[joint]=place(name+' '+joint,mesh,group,root,spec['pivot'])
        eyes=joints['Eyes']
        eyes.parent=joints['Head']
        eyes.location-=joints['Head'].location
        joints['Head'].rotation_euler.x=radians(-7)
    else:
        group=collection(entry['group'])
        root=place(name[3:],name,group)
        if name=='SM_OrchardTree':
            for anchor in [(73,118,190),(-14,138,218),(-92,103,179)]:
                place('Apple','SM_Apple',group,root,anchor)
    # Unreal north is X and east is Y. In the studio east is X, north is Y.
    root.location=(y,x,z)
    root.rotation_euler.z=radians(180-yaw)
    root.scale=(entry['scale'],)*3

spec=json.loads((data/'Layout/Spaces.json').read_text(encoding='utf8'))
width,height=[n*spec['tile_cm'] for n in spec['island']['total']]
camera=studio((0,185,94),4840,(.055,-1,.92),(1800,1080),10)
camera.name='Village overview'
camera.data.clip_end=30000
scene=bpy.context.scene
scene.render.threads=4
scene.render.use_persistent_data=False
# The source village uses level terrain. Only Unreal's view material bends the horizon.
bpy.context.view_layer.update()
bpy.ops.object.select_all(action='DESELECT')
for a in bpy.context.screen.areas:
    if a.type=='VIEW_3D':
        s=a.spaces.active
        s.shading.type='SOLID'
        s.shading.color_type='VERTEX'
        s.shading.show_cavity=True
        s.overlay.show_overlays=False
        s.region_3d.view_distance=4050
        s.region_3d.view_rotation=Euler((radians(42),0,radians(3))).to_quaternion()
        s.region_3d.view_location=(0,150,80)
        s.clip_end=36000
        s.clip_start=2
plan=camera.copy()
plan.data=camera.data.copy()
plan.name='Island plan'
plan.location=(0,0,15000)
plan.rotation_euler=(0,0,0)
plan.data.ortho_scale=width
scene.collection.objects.link(plan)
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'OrchardVillage.blend'),compress=True)
render(ROOT/'Docs/Gallery/Village.png')
scene.camera=plan
scene.render.resolution_x,scene.render.resolution_y=1920,round(1920*height/width)
scene.cycles.samples=7
render(ROOT/'Docs/Gallery/Island.png')
