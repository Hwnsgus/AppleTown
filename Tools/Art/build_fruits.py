"""Build Fruits.blend/.json, FBX and icons. fruit_at: where fruit hangs, in Unreal axes. blender ... --python build_fruits.py -- export|icons|look FILE"""
import sys,json
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import fruits as F, collectibles
def gpu():
    p=bpy.context.preferences.addons['cycles'].preferences
    try:
        p.compute_device_type='OPTIX'; p.get_devices()
        for d in p.devices: d.use=d.type=='OPTIX'
        bpy.context.scene.cycles.device='GPU'
    except TypeError: pass
a=sys.argv[sys.argv.index('--')+1:]; scene=lambda:bpy.context.scene.collection
if a[0]=='export':
    reset()
    for i,f in enumerate(F.FRUITS): export(f(),'Object/Collectible',((i-2)*60,-260,14))
    for i,k in enumerate(F.SPEC):
        export(F.tree(k),'Object/Collectible',((i-2)*330,0,0))
        MANIFEST['SM_'+k+'Tree'].update(fruit=k,fruit_at=[[round(y,1),round(x,1),round(z,1)] for x,y,z in F.anchors(k)])
    bpy.context.view_layer.update(); bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'Fruits.blend'),compress=True)
    (OUT/'Fruits.json').write_text(json.dumps(MANIFEST,indent=2),encoding='utf8')
    for o in bpy.data.objects:
        q=[v.co for v in o.data.vertices]; print('SIZE',o.name,[(round(min(p[i] for p in q)),round(max(p[i] for p in q))) for i in range(3)],MANIFEST[o.name]['triangles'])
elif a[0]=='icons':
    for f in F.FRUITS:
        reset(); m=f(); m.object(scene()); z=[v.z for v in map(Vector,m.vertices)]
        studio((0,0,(min(z)+max(z))/2),48,(.13,-1,.25),(256,256),16,True); render(OUT/'Icons'/('T_'+m.name[3:]+'.png'))
else:
    reset(); g=Shape('lawn'); g.box((0,0,-8),(9000,9000,15),'B1CE72'); g.object(scene())
    for i,(k,f) in enumerate(zip(F.SPEC,F.FRUITS)):
        x=(i-2)*330; o=F.tree(k).object(scene()); o.location=(x,0,0)
        for p in F.anchors(k): o=f().object(scene()); o.location=Vector(p)+Vector((x,0,0))
    row=[collectibles.apple]+F.FRUITS
    for i,f in enumerate(row): o=f().object(scene()); o.scale=(3.2,)*3; o.location=((i-2.5)*190,-420,46)
    studio((0,-150,130),1750,(.06,-1,.42),(1800,1000),48); gpu(); render(Path(a[1]))
