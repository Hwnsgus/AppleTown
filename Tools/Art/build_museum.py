"""Build the museum extension. Only new files: Museum.blend/.json, Layout/MuseumHalls.json and SM_*.fbx.
blender ... --python build_museum.py -- export | --look DIR name... [fast]"""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import museum_halls as M
try: import museum_props as P
except ImportError: P=None

def ue(p): return [round(p['y'],2),round(p['x'],2)]
def layout(file=None):
    """Same fields as Civic.json, plus doors and the fossil centerpiece."""
    out={'note':'Centimetres. Rooms sit at the origin with yaw 180. X points at the back wall, Y is screen right. inward_yaw faces into the room.','rooms':{}}
    for name,i in M.HALLS.items():
        q=dict(cells=i['cells'],blocks=[dict(name=b['name'],center=ue(b)+[0],half=[b['depth']/2,b['width']/2],height=b['height']) for b in i['blocks']],stands=[],
            doors=[dict(to=d['to'],center=ue(d),inward_yaw=d['yaw'],width=d['width']) for d in i['doors']])
        for s in i['stands']:
            e=dict(order=s['order'],top=ue(s)+[s['z']],clear=s['clear'][::-1])
            # Fruit and fish now have halls of their own; those hub stands are free.
            if 'item' in s and not (name=='SM_RoomMuseumHub' and s['item'] in ('Apple','Minnow','Carp','Koi')): e['item']=s['item']
            q['stands'].append(e)
        for k in ('keeper','visitor'):
            if k in i: q[k]=dict(xy=ue(i[k]),yaw=180 if k=='keeper' else 0)
        if 'centerpiece' in i: q['centerpiece']=i['centerpiece']
        out['rooms'][name]=q
    (file or OUT/'Layout'/'MuseumHalls.json').write_text(json.dumps(out,indent=2,ensure_ascii=False),encoding='utf8')

SHOW=dict(fruit_hall=[('plush_apple',-330,300,10),('apple_basket',330,300,0),('apple_cart',-900,420,0),('apple_basket',900,420,0),('apple_cart',700,-960,0),('plush_apple',-700,-960,0),('plush_apple',420,-330,0)],
    fish_hall=[('plush_whale',-650,330,0),('fish_bowl',560,330,0),('plush_koi',650,-330,0),('fish_bowl',-430,-350,0),('plush_whale',600,-800,0),('plush_koi',-600,-800,0),('fish_bowl',-1000,450,0)],
    fossil_hall=[('plush_rex',-330,-420,0),('horn_skull',860,350,0),('plush_longneck',430,-420,0),('horn_skull',-860,350,0),('plush_rex',600,-800,0),('plush_longneck',-600,-800,0)])
def look(name,file,fast,close=False):
    import keepers as K, collectibles as C, market as N
    reset(); s=getattr(M,name)(); big=name!='hub'; scene=bpy.context.scene.collection; s.object(scene)
    def put(m,at,turn=0,lean=0): o=m.object(scene); o.location=at; o.rotation_euler[2]=radians(turn); o.rotation_euler[0]=radians(lean)
    goods=dict(Apple=C.apple,Minnow=lambda:C.fish('Minnow'),Carp=lambda:C.fish('Carp'),Koi=lambda:C.fish('Koi'),Branch=N.branch,Stone=N.stone,Flower=N.flower,Shell=N.shell)
    goods.update({f().name[3:]:f for f in P.FOSSILS})
    if name=='fish_hall':
        import fish as W; goods.update({k:f for k,f in zip(('Minnow','Carp','Koi'),W.FISH)}); more=W.FISH[3:]
    elif name=='fossil_hall':
        import bones as W; more=W.SKULLS
    else: more=[]
    more=iter(more)
    for e in M.HALLS[s.name]['stands']:
        k=e.get('item')
        if not k and big:
            f=next(more,None)
            if f: put(f(),(e['x'],e['y'],e['z']+(13 if name=='fish_hall' else 15.5)),0,-45 if name=='fish_hall' else 0)
        if k and (big or k not in ('Apple','Minnow','Carp','Koi')): put(goods[k](),(e['x'],e['y'],e['z']+13),0,-45 if name=='fish_hall' else 0)
    if big:
        for f,x,y,t in SHOW[name]: put(P.floored(getattr(P,f))(),(x,y,0),t)
    cast=[('Pip',K.player,(-72,78,0) if not big else (-120,-560,0),180)]
    if not big: cast.append(('Beodeul',dict(K.CAST)['Beodeul'],(0,243,0),0))
    for n,f,at,turn in cast:
        ch=K.Character(n); f(ch)
        for part,_ in ch.parts: put(part,at,turn)
    if name=='fossil_hall': put(P.longneck(),(0,0,25))
    g=Shape('Ground'); g.box((0,0,-54),(16000,16000,12),'2a4a4c'); g.object(scene)
    studio((0,0,120),2600 if big else 1000,(.2,-1,.3),(960,640) if fast else (1920,1280),12 if fast else 48)
    data=bpy.data.cameras.new('v'); cam=bpy.data.objects.new('v',data); scene.objects.link(cam)
    a=radians(40 if big else 35); far=(1700 if close else 3650) if big else 1530; ty=-150 if close else 0
    cam.location=(0,ty-cos(a)*far,69+sin(a)*far); cam.rotation_euler=(pi/2-a,0,0); data.angle=radians(55); data.clip_end=30000
    bpy.context.scene.camera=cam; gpu(); render(file)

def gpu():
    p=bpy.context.preferences.addons['cycles'].preferences
    try:
        p.compute_device_type='OPTIX'; p.get_devices()
        for d in p.devices: d.use=d.type=='OPTIX'
        bpy.context.scene.cycles.device='GPU'
    except TypeError: pass

def main():
    a=sys.argv[sys.argv.index('--')+1:]
    if a[0]=='export':
        reset(); x=0
        assert not (OUT/'Museum.blend').exists() or '--again' in a, 'Museum.blend exists; pass --again to rebuild it'
        for f,at in zip(M.ROOMS,((0,0,0),(-2900,-2600,0),(0,-2600,0),(2900,-2600,0))): export(f(),'Object/Building/Interiors',at)
        if '--layout-to' in a: layout(Path(a[a.index('--layout-to')+1]))
        else: layout()
        for i,(f,folder) in enumerate(P.PROPS): export(f(),folder,((i%9-4)*230,900+(i//9)*330,0))
        bpy.context.view_layer.update(); bpy.ops.object.select_all(action='DESELECT')
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'Museum.blend'),compress=True)
        (OUT/'Museum.json').write_text(json.dumps(MANIFEST,indent=2),encoding='utf8')
        for o in bpy.data.objects:
            q=[v.co for v in o.data.vertices]; print('SIZE',o.name,[(round(min(p[i] for p in q),1),round(max(p[i] for p in q),1)) for i in range(3)],MANIFEST[o.name]['triangles'])
    elif a[0]=='icons':
        for f,folder in P.PROPS:
            if folder.endswith('Interiors'): continue
            m=f()
            if a[1:] and m.name[3:] not in a[1:]: continue
            reset(); m.object(bpy.context.scene.collection)
            offset=Vector((.2,-1,.42) if folder.endswith('Collectible') else (.48,-1,.49))
            q=(-offset).to_track_quat('-Z','Y'); pts=[q.inverted()@Vector(v) for v in m.vertices]
            lo=Vector([min(v[j] for v in pts) for j in range(3)]); hi=Vector([max(v[j] for v in pts) for j in range(3)])
            studio(q@((hi+lo)*.5),max((hi-lo).x,(hi-lo).y)*1.13,offset,(256,256),20,True); render(OUT/'Icons'/('T_'+m.name[3:]+'.png'))
    else:
        for n in a[2:]:
            if n in ('fast','close'): continue
            if n=='props': P.sheet(Path(a[1]),'fast' in a,gpu)
            else: look(n,Path(a[1])/(''.join(w.title() for w in n.split('_'))+('Close' if 'close' in a else '')+'.png'),'fast' in a,'close' in a)
main()
