"""Build the museum, boutique and town office. Groups: Civic (fronts and rooms).
Usage: blender ... --python build_civic.py -- export | --look DIR name [fast]   (name is a function in civic.py)"""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import civic as C

def ue(p): return [round(p['y'],2),round(p['x'],2)]

def layout():
    """Write placement data in the room-map axes: X towards the back wall, Y to the right of the screen."""
    out={'note':'Centimetres. Room meshes are placed at the origin with yaw 180, like SM_RoomHall. X is towards the back wall, Y is screen right.','rooms':{}}
    for name,info in C.LAYOUT.items():
        room=dict(cells=[10,6],
            keeper=dict(xy=ue(info['keeper']),yaw=180),visitor=dict(xy=ue(info['visitor']),yaw=0),
            blocks=[dict(name=b['name'],center=ue(b)+[0],half=[b['depth']/2,b['width']/2],height=b['height']) for b in info['blocks']])
        if 'stands' in info:
            room['stands']=[dict(order=s['order'],item=s['item'],title=s['title'],top=ue(s)+[s['z']],clear=s['clear'][::-1]) for s in info['stands']]
        out['rooms'][name]=room
    (OUT/'Layout'/'Civic.json').write_text(json.dumps(out,indent=2,ensure_ascii=False),encoding='utf8')

def camera_like_game():
    """Room camera of place_rooms.py: 35 degrees down, 1530 cm away, 55 degree horizontal field."""
    data=bpy.data.cameras.new('Room view'); cam=bpy.data.objects.new('Room view',data)
    bpy.context.scene.collection.objects.link(cam)
    a=radians(35); cam.location=(0,-cos(a)*1530,69+sin(a)*1530)
    cam.rotation_euler=(pi/2-a,0,0); data.angle=radians(55); data.clip_end=20000
    bpy.context.scene.camera=cam

KEEPER={'Museum':'Beodeul','Boutique':'Bogeul','Office':'Syami'}

def people(shape):
    """Preview only: the keeper at the recorded spot and a visitor for scale. Never exported."""
    import keepers as K
    key=next(v for k,v in KEEPER.items() if k in shape.name)
    room=shape.name.startswith('SM_Room')
    cast=[(key,dict(K.CAST)[key],(0,243,0) if room else (150,-330,0),0)]
    cast.append(('Pip',K.player,(-72,78,0) if room else (-150,-350,0),180 if room else 24))
    for name,func,at,turn in cast:
        ch=K.Character(name); func(ch)
        for part,_ in ch.parts:
            o=part.object(bpy.context.scene.collection)
            o.location=at; o.rotation_euler[2]=radians(turn)

def shoot(maker,file,samples,size):
    reset()
    shape=maker(); room=shape.name.startswith('SM_Room')
    shape.object(bpy.context.scene.collection)
    people(shape)
    ground=Shape('Ground')
    ground.box((0,0,-54 if room else -8),(6000,6000,12),'2a4a4c' if room else '9ccb78')
    ground.object(bpy.context.scene.collection)
    studio((0,0,120 if room else 185),1000 if room else 1010,(.2,-1,.3),size,samples)
    if room: camera_like_game()
    render(file)

def main():
    args=sys.argv[sys.argv.index('--')+1:]
    if args[0]=='export':
        reset()
        for i,make in enumerate(C.FRONTS): export(make(),'Object/Building',((i-1)*760,900,0))
        for i,make in enumerate(C.ROOMS): export(make(),'Object/Building/Interiors',((i-1)*1180,-100,0))
        layout()
        bpy.context.view_layer.update()
        bpy.ops.object.select_all(action='DESELECT')
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'Civic.blend'),compress=True)
        (OUT/'Civic.json').write_text(json.dumps(MANIFEST,indent=2),encoding='utf8')
        for o in bpy.data.objects:
            pts=[v.co for v in o.data.vertices]
            print('SIZE',o.name,[(round(min(p[i] for p in pts),1),round(max(p[i] for p in pts),1)) for i in range(3)],MANIFEST[o.name]['triangles'])
    else:
        folder=Path(args[1]); fast='fast' in args
        for name in args[2:]:
            if name=='fast': continue
            make=getattr(C,name)
            title=''.join(w.title() for w in name.split('_'))
            shoot(make,folder/(title+'.png'),10 if fast else 32,(960,540) if fast else (1600,900))

main()
