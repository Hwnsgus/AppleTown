"""Animated shots for the development diary video. Reads ArtSource only; writes frames to the given folder.
blender --background --factory-startup --python shots.py -- OUT NAME[,NAME] [--test]"""
import sys,time,math
from pathlib import Path
R=Path('D:/Unreal Project/SubProject'); sys.path.insert(0,str(R/'Tools/Art')); sys.dont_write_bytecode=True
import bpy,json
from mathutils import Vector,Euler
from math import radians,sin,cos,pi
a=sys.argv[sys.argv.index('--')+1:]
OUT=Path(a[0]); NAMES=a[1].split(','); TEST='--test' in a
SRC=R/'ArtSource'
def ease(t): t=max(0,min(1,t)); return t*t*(3-2*t)
def back(t):
    t=max(0,min(1,t)); c=1.9
    return 1+(c+1)*(t-1)**3+c*(t-1)**2
def lerp(a,b,t): return Vector(a).lerp(Vector(b),t)
def gpu():
    p=bpy.context.preferences.addons['cycles'].preferences
    p.compute_device_type='OPTIX'; p.get_devices()
    for d in p.devices: d.use=d.type=='OPTIX'
def setup(samples=28):
    gpu(); s=bpy.context.scene; r=s.render
    r.engine='CYCLES'; s.cycles.device='GPU'; s.cycles.samples=samples; s.cycles.use_denoising=True; s.cycles.denoiser='OPTIX'
    s.cycles.max_bounces=4; s.cycles.diffuse_bounces=2; r.use_persistent_data=True
    r.resolution_x,r.resolution_y=1080,1360; r.resolution_percentage=40 if TEST else 100
    r.image_settings.file_format='JPEG'; r.image_settings.quality=95; r.film_transparent=False
    s.view_settings.view_transform='AgX'; s.view_settings.look='AgX - Medium High Contrast'
def cam(lens=50,shift=-.12):
    d=bpy.data.cameras.new('Shot'); c=bpy.data.objects.new('Shot',d); bpy.context.scene.collection.objects.link(c)
    d.lens=lens; d.shift_y=shift; d.clip_start=5; d.clip_end=60000; bpy.context.scene.camera=c; return c
def aim(c,pos,at): c.location=pos; c.rotation_euler=(Vector(at)-Vector(pos)).to_track_quat('-Z','Y').to_euler()
def load(*files):
    for f in files:
        with bpy.data.libraries.load(str(SRC/(f+'.blend')),link=False) as (s,d): d.meshes=[m for m in s.meshes if m.startswith('SM_')]
    # every file brings its own copy of the same paint, share one
    first=bpy.data.materials.get('OrchardPaint')
def obj(mesh,loc=(0,0,0),yaw=0,parent=None):
    o=bpy.data.objects.new(mesh or 'Root',bpy.data.meshes['SM_'+mesh] if mesh else None); bpy.context.scene.collection.objects.link(o)
    o.location=loc; o.rotation_euler.z=radians(yaw); o.parent=parent; return o
class Actor:
    def __init__(s,name,loc,yaw=0,spec=None):
        s.name=name; s.loc=Vector(loc); s.root=obj(None,loc,yaw); s.j={}; s.yaw=yaw
        for m,v in spec.items():
            if m.startswith('SM_'+name+'_'): s.j[m.split('_')[-1]]=obj(m[3:],v['pivot'],0,s.root)
        s.adopt()
    def adopt(s):
        h=s.j['Head']
        for k in ('Eyes',):
            e=s.j[k]
            if e.parent!=h: e.location-=h.location; e.parent=h
        s.rest={k:o.rotation_euler.copy() for k,o in s.j.items()}
    def pose(s,t,grow=1.,wave=0.,hop=0.,phase=0.):
        w=t*2*pi*.9+phase
        g=max(.001,grow); s.root.scale=(g*(1+.10*hop*0),g,g)
        s.root.location=s.loc+Vector((0,0,hop*38))
        j=s.j
        def set(k,x=0,y=0,z=0):
            if k in j: r=s.rest[k]; j[k].rotation_euler=(r.x+x,r.y+y,r.z+z)
        set('Head',.03*sin(w),.055*sin(w*.5),.05*sin(w*.5+1))
        set('ArmL',0,.12+.07*sin(w)+ .5*hop,0)
        set('ArmR',0,-.12-.07*sin(w)-.5*hop - wave*(2.1+.35*sin(t*2*pi*2.2)),0)
        set('Tail',0,0,.25*sin(w))
        set('WingL',0,0,.45*sin(t*2*pi*3)); set('WingR',0,0,-.45*sin(t*2*pi*3))
        blink=1 if (t+phase)%2.3>.11 else .12
        j['Eyes'].scale.z=blink
def stage(floor,spancam=900,world=(.83,.93,1)):
    from studio import reset,studio
    reset()
def floor(color):
    me=bpy.data.meshes.new('Floor'); s=9000
    # a sweep: flat ground curving up into a wall, so there is no horizon line
    import bmesh
    bm=bmesh.new(); prof=[(-s,0),(700,0)]+[(700+900*sin(x*pi/40),900-900*cos(x*pi/40)) for x in range(1,21)]+[(1600,9000)]
    rows=[[bm.verts.new((x,y,z)) for x in (-s,s)] for y,z in prof]
    for p,q in zip(rows,rows[1:]): bm.faces.new((p[0],p[1],q[1],q[0]))
    for f in bm.faces: f.smooth=True
    bm.to_mesh(me); m=bpy.data.materials.new('Floor'); m.use_nodes=True
    from meshkit import lin
    b=m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value=(*lin(color),1); b.inputs['Roughness'].default_value=.9
    me.materials.append(m); o=bpy.data.objects.new('Floor',me); bpy.context.scene.collection.objects.link(o)
def studio_scene(color,span,center):
    from studio import reset,studio
    reset(); studio(center,span,(.05,-1,.3),(1080,1360),28); setup(); floor(color)
RES=json.loads((SRC/'Residents.json').read_text(encoding='utf8')); KEEP=json.loads((SRC/'Keepers.json').read_text(encoding='utf8'))
CAST=['Pip','Miso','Nari','Toto','Bomi','Lumi']

def village():
    bpy.ops.wm.open_mainfile(filepath=str(SRC/'OrchardVillage.blend')); setup(24)
    actors={}
    for n in CAST:
        c=bpy.data.collections[n]; A=Actor.__new__(Actor); A.name=n
        A.root=next(o for o in c.objects if o.type=='EMPTY'); A.loc=A.root.location.copy(); A.j={}
        for o in c.objects:
            if o.type=='MESH': A.j[o.data.name.split('_')[-1].split('.')[0]]=o
        A.adopt(); actors[n]=A
    return actors
def flight():
    A=village(); c=cam(40,-.10)
    def f(t,u):
        e=ease(u); pos=lerp((0,-1700,8200),(70,-640,250),1-(1-e)**1.7); at=lerp((0,150,0),(0,0,95),e); aim(c,pos,at)
        for i,x in enumerate(A.values()): x.pose(t,phase=i*1.1,wave=ease((u-.72)/.12) if x.name=='Pip' else 0)
    return 144,f
def pip():
    A=village(); c=cam(50,-.10)
    def f(t,u):
        an=radians(-16+30*u); aim(c,(sin(an)*560,-cos(an)*560,190-20*u),(0,0,92))
        for i,x in enumerate(A.values()): x.pose(t,phase=i*1.1,wave=1 if x.name=='Pip' else 0)
    return 90,f
def orbit():
    A=village(); c=cam(35,-.08)
    def f(t,u):
        an=radians(-35+50*ease(u)); aim(c,(sin(an)*2300,-cos(an)*2300,1250),(0,330,60))
        for i,x in enumerate(A.values()): x.pose(t,phase=i*1.1,hop=max(0,sin(t*2*pi*1.2+i))*.5)
    return 108,f
def lineup(names,spec,spots,color,total,far,high,look):
    def go():
        studio_scene(color,520,(0,0,90)); load('Residents' if spec is RES else 'Keepers')
        A=[Actor(n,p,y,spec) for n,(p,y) in zip(names,spots)]; c=cam(50,-.07)
        def f(t,u):
            aim(c,(0,lerp((0,-far-90,0),(0,-far,0),ease(u)).y,high),(0,look,85))
            for i,x in enumerate(A):
                q=(t-.1-i*.3)/.45; x.pose(t,grow=back(q),phase=i*1.3,hop=max(0,sin(pi*max(0,min(1,(q-.55)/.9)))))
        return total,f
    return go
residents=lineup(CAST[1:]+['Pip'],RES,[((-150,250,0),8),((0,270,0),0),((150,250,0),-8),((-150,-20,0),8),((150,-20,0),-8),((0,-60,0),0)],'bfe39f',108,1150,640,110)
keepers=lineup(['Duri','Beodeul','Bogeul','Syami'],KEEP,[((-62,-90,0),4),((-185,40,0),10),((62,-90,0),-4),((185,40,0),-10)],'ffd98f',108,1130,360,0)
def clay():
    studio_scene('f3e3c0',300,(0,0,90)); load('Residents')
    A=Actor('Pip',(0,0,0),0,RES); c=cam(60,-.07)
    m=bpy.data.materials.new('Clay'); m.use_nodes=True; b=m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value=(.62,.60,.56,1); b.inputs['Roughness'].default_value=.75
    paint={o:o.data.materials[0] for o in A.j.values()}
    order=['LegL','LegR','Body','ArmL','ArmR','Head','Eyes']
    def f(t,u):
        A.pose(t,phase=0); aim(c,(0,-590,170),(0,0,84)); A.root.rotation_euler.z=radians(-40+400*ease(u))
        for i,k in enumerate(order):
            q=back((t-.05-i*.16)/.3); A.j[k].scale=(max(q,.001),)*3 if k!='Eyes' else (max(q,.001),max(q,.001),max(q,.001))
        for o,p in paint.items(): o.data.materials[0]=p if t>1.9 else m
    return 126,f
def room():
    from studio import reset
    studio_scene('24504c',900,(0,0,60)); load('Rooms','Furniture','Decoration','Buildings','Residents','Market')
    obj('RoomHome'); c=cam(50,-.09)
    items=[('Bed',(-255,220,0),0),('Desk',(-60,275,0),0),('Chair',(-60,205,0),180),('Shelf',(130,300,0),0),('Lamp',(-300,60,0),0),('Sofa',(215,60,0),-90),('Table',(100,60,0),0),('Planter',(275,265,0),0)]
    O=[obj(n,p,y) for n,p,y in items]; A=Actor('Pip',(-40,-110,0),0,RES)
    def f(t,u):
        an=radians(-14+22*u); aim(c,(sin(an)*1430,-cos(an)*1430,1010),(0,0,60)); A.pose(t,hop=max(0,sin(t*2*pi*1.65))*.35)
        for i,(o,(n,p,y)) in enumerate(zip(O,items)):
            q=(t-.12-i*.3)/.36; e=1-(1-max(0,min(1,q)))**3; o.scale=(max(.001,min(1,q*2.2)),)*3 if q>0 else (.001,)*3
            o.location=Vector(p)+Vector((0,0,260*(1-e))); sq=.12*sin(pi*max(0,min(1,(q-1)/.5))); 
            if q>1: o.scale=(1+sq*.6,1+sq*.6,1-sq)
    return 108,f
def fronts():
    studio_scene('bfe0a8',1500,(0,0,200)); load('Civic','Garden','Keepers')
    c=cam(50,-.06); B=[obj('MuseumFront',(-390,330,0),6),obj('OfficeFront',(390,330,0),-6),obj('BoutiqueFront',(0,-330,0),0)]
    T=[obj('Fir',(-690,-60,0)),obj('Fir',(700,-40,0)),obj('Blossom',(-520,-480,0)),obj('OrchardTree',(530,-480,0)),obj('Blossom',(0,520,0))]
    K=[Actor('Beodeul',(-420,-150,0),6,KEEP),Actor('Syami',(420,-150,0),-6,KEEP),Actor('Bogeul',(-120,-660,0),0,KEEP),Actor('Duri',(110,-660,0),0,KEEP)]
    def f(t,u):
        aim(c,(lerp((-260,0,0),(260,0,0),ease(u)).x,-2800,1400),(0,-60,190))
        for i,o in enumerate(T): q=back((t-.05-i*.08)/.4); o.scale=(max(.001,q),)*3
        for i,o in enumerate(B): q=(t-.25-i*.45); s=back(q/.5); o.scale=(max(.001,min(1,q*5)+.0) if q>0 else .001,)*2+(max(.001,s),)
        for i,x in enumerate(K): q=(t-1.7-i*.13)/.4; x.pose(t,grow=back(q),phase=i,hop=max(0,sin(pi*max(0,min(1,(q-.5))))))
    return 114,f
def catalog():
    studio_scene('9fcabb',1000,(0,0,60)); load('Catalog'); names=[m.name[3:] for m in bpy.data.meshes if m.name.startswith('SM_')]
    order=['Bathtub','MoonBed','Fountain','Wardrobe','Gramophone','ShellSeat','Oven','Fridge','CoffeeCart','Mirror','Telescope','Easel','Sewing','Rocket','StarLantern','Citrus','Gelato','BakeryCase','Keyboard','Laundry','TeaShelf','Cubby','Deckchair','Dresser','Barbell','Surfboard','Washer','Picnic','Birdhouse','TulipLight','Hamper','Nightstand','FloorLight','Washstand']
    O=[]; c=cam(50,-.05)
    for i,n in enumerate(order):
        r,k=divmod(i,5); O.append((obj(n,((k-2)*205+(r%2)*0,420-r*205,0),0),r+k*.7))
    def f(t,u):
        aim(c,(0,lerp((0,-1500,0),(0,-1760,0),ease(u)).y,1650),(0,lerp((0,140,0),(0,-120,0),ease(u)).y,0))
        for o,d in O:
            q=(t-.1-d*.19)/.42; o.scale=(max(.001,back(q)),)*3; o.location.z=120*(1-ease(q)); o.rotation_euler.z=radians(-70*(1-ease(q))+10*sin(t*2+d))
    return 108,f
for n in NAMES:
    total,f=globals()[n](); s=bpy.context.scene; d=OUT/n; d.mkdir(parents=True,exist_ok=True); t0=time.time()
    for i in ([int(total*.3),int(total*.65),total-1] if TEST else range(total)):
        p=d/('%04d.jpg'%i)
        if p.exists() and not TEST: continue
        f(i/30,i/(total-1)); s.render.filepath=str(p); bpy.ops.render.render(write_still=True)
    print('SHOT',n,total,round(time.time()-t0,1),flush=True)
