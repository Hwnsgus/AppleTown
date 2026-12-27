"""Create the walkable orchard map from the project meshes. Run in the UE editor Python environment."""
from pathlib import Path
import json
import random
import unreal as u

data=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'ArtSource'
base='/Game/SubProject/'
dest=base+'Town/Orchard/L_Orchard'
assets=u.EditorAssetLibrary
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
editor=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
V=u.Vector
rng=random.Random(894)
tag="OrchardLayout"
layout=[]
spec=json.loads((data/'Layout/Spaces.json').read_text(encoding='utf8'))
island=spec['island']
unit=spec['tile_cm']

def record(name,group,x,y,z=0,yaw=0,scale=1.):
    layout.append(dict(name=name,group=group,xyz=[x,y,z],yaw=yaw,scale=scale))
if assets.does_asset_exist(dest) and '-RebuildOrchardMap' not in u.SystemLibrary.get_command_line():
    raise RuntimeError('Existing map preserved. Use a new destination or opt in to a full layout rebuild.')

models={}
for group in ['Garden','Buildings','Landscape','Facades']:
    manifest=json.loads((data/(group+'.json')).read_text(encoding='utf8'))
    for name,mesh_spec in manifest.items():
        m=assets.load_asset(base+mesh_spec['folder']+'/'+name)
        assert m, name
        models[name[3:]]=m
for name in ['OrchardTree','Pond']:
    m=models[name]
    if editor and editor.get_simple_collision_count(m)==0:
        assert editor.add_simple_collisions(m,u.ScriptCollisionShapeType.NDOP26)>=0
        assert assets.save_loaded_asset(m,False)
world=u.EditorLoadingAndSavingUtils.new_blank_map(False)
assert world
def actor(cls,name,x=0,y=0,z=0,yaw=0,folder='Orchard'):
    a=actors.spawn_actor_from_class(cls,V(x,y,z),u.Rotator(0,0,yaw))
    assert a,name
    a.set_actor_label(name,False)
    a.set_folder_path(folder)
    a.set_editor_property('tags',[tag])
    return a

def place(name,x=0,y=0,yaw=0,s=1,solid=None,folder='Garden',cls=u.TownScenery):
    record('SM_'+name,folder,x,y,0,yaw,s)
    if solid:
        a=actor(cls,name,x,y,0,yaw,folder)
        a.set_editor_property('half_size',V(*solid))
        comp=a.get_editor_property('model')
    else:
        a=actor(u.StaticMeshActor,name,x,y,0,yaw,folder)
        comp=a.get_component_by_class(u.StaticMeshComponent)
        comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    comp.set_static_mesh(models[name])
    if not solid:
        comp.set_collision_profile_name('NoCollision')
        a.set_actor_enable_collision(False)
    comp.set_editor_property('bounds_scale',2.1 if folder=='Landscape' else 1.55)
    if folder=='Landscape':
        comp.set_editor_property('cast_shadow',False)
    a.set_actor_scale3d(V(s,s,s))
    return a

def light():
    sun=actor(u.DirectionalLight,'Apricot sun',0,0,1000,folder='Sky')
    c=sun.get_component_by_class(u.DirectionalLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_intensity(4.15)
    c.set_editor_property('forward_shading_priority',2)
    c.set_editor_property('atmosphere_sun_light',True)
    c.set_editor_property('light_source_angle',4.0)
    c.set_editor_property('light_color',u.Color(255,242,219,255))
    sun.set_actor_rotation(u.Rotator(0,-53,31),False)
    fill=actor(u.DirectionalLight,'Diffuse window',0,0,770,folder='Sky')
    bounced=fill.get_component_by_class(u.DirectionalLightComponent)
    bounced.set_mobility(u.ComponentMobility.MOVABLE)
    bounced.set_editor_property('atmosphere_sun_light',False)
    bounced.set_editor_property('cast_shadows',False)
    bounced.set_editor_property('light_color',u.Color(222,247,255,255))
    bounced.set_intensity(1.54)
    bounced.set_editor_property('forward_shading_priority',0)
    fill.set_actor_rotation(u.Rotator(0,-24,-48),False)
    actor(u.SkyAtmosphere,'Atmosphere',folder='Sky')
    sky=actor(u.SkyLight,'Skylight',0,0,460,folder='Sky').get_component_by_class(u.SkyLightComponent)
    sky.set_mobility(u.ComponentMobility.MOVABLE)
    sky.set_editor_property('real_time_capture',True)
    sky.set_intensity(1.2)
    pp=actor(u.PostProcessVolume,'Soft daylight',folder='Sky')
    pp.set_editor_property('unbound',True)
    settings=pp.get_editor_property('settings')
    for key,val in [('auto_exposure_method',u.AutoExposureMethod.AEM_MANUAL),
                    ('auto_exposure_apply_physical_camera_exposure',False),('auto_exposure_bias',-.53),('motion_blur_amount',0.),('vignette_intensity',.16),
                    ('bloom_intensity',.09),('ambient_occlusion_intensity',.82)]:
        settings.set_editor_property('override_'+key,True)
        settings.set_editor_property(key,val)
    pp.set_editor_property('settings',settings)

u.log('Orchard setting up daylight')
light()
actor(u.PlayerStart,'Village square',0,0,98,180,'Residents')
record('Pip','Residents',0,0,3,180)
grid=actor(u.TownGrid,'Island %dx%d'%tuple(island['total']),folder='Landscape')
grid.configure(u.IntPoint(*island['total']),u.IntPoint(*island['editable']),island['beach'],unit)
for name in ['Island','Coast','IslandSky','SeaBackdrop']:
    place(name,folder='Landscape')

record('SM_Pond','Fishing',-130,535)
pond=actor(u.TownPond,'Lily pond',-130,535,folder='Fishing')
pond.get_editor_property('model').set_static_mesh(models['Pond'])
trees=[]
def apple(tree_id,x,y,yaw=0):
    trees.append((x,y))
    record('SM_OrchardTree','Fruit trees',x,y,0,yaw)
    a=actor(u.TownAppleTree,tree_id,x,y,0,yaw,'Fruit trees')
    a.get_editor_property('model').set_static_mesh(models['OrchardTree'])
    a.set_editor_property('tree_id',tree_id)

for args in [('Square',145,-340,0),('Boardwalk',90,949,-7),('Spring',-672,-620,9),
             ('Picnic',-958,426,-18),('BeeLane',625,-1350,16),('Grove',903,1223,-11),
             ('Sunset',-435,-1232,18),('Pine',-1242,1024,-9),('Wild',-1318,-877,7),
             ('EastBeach',-1850,3250,17),('WestBeach',1550,-3250,-7),('NorthBay',2650,-1550,-15),
             ('EastBay',2650,2450,9),('SouthBay',-2550,550,16),('WestBay',-1950,-3150,10)]:
    apple(*args)

def resident(key,name,greeting,x,y,yaw):
    a=actor(u.TownNPCCharacter,key,x,y,89,yaw,'Residents')
    look=assets.load_asset(base+'NPC/Character/'+key+'/DA_'+key)
    assert look,key
    record(key,'Residents',x,y,2,yaw,look.get_editor_property('scale'))
    a.set_editor_property('look',look)
    # Personality, name and home. Created by Tools/NPC/setup_residents.py.
    a.set_editor_property('resident',assets.load_asset(base+'NPC/Residents/DA_Resident_'+key))
    talk=a.get_component_by_class(u.TownInteractionPoint)
    talk.set_editor_property('display_name',name)
    talk.set_editor_property('dialogue',greeting)

resident('Miso','미소','왼쪽 사과나무가 빨갛게 익었어. 흔들어 볼래?',122,-105,156)
resident('Nari','나리','나한테는 분홍 지붕이 딱이지? 우리 집도 한번 구경해!',235,-831,152)
resident('Toto','토토','삐빅! 오늘의 배달은 따끈한 사과 편지예요.',404,337,198)
resident('Bomi','보미','바닷바람이 살랑살랑 불어. 오늘은 어디서 낮잠을 잘까?',-155,-414,152)
resident('Lumi','루미','가방에서 낚싯대를 꺼내 봐. 연못에 뭐가 보여!',104,302,198)
u.log('Orchard placed residents')
# The lot's north-west cell is specified relative to the island centre.
# Plot size is independent of model overhangs and of the address's indoor area.
buildings=[]
occupied=set()
templates={}
for key,lot in spec['buildings'].items():
    title,model,room=lot['title'],lot['model'],lot['room']
    w,h=lot['plot']
    col,row=[n//2+offset for n,offset in zip(island['total'],lot['offset'])]
    first=u.IntPoint(col,row)
    last=u.IntPoint(col+w-1,row+h-1)
    assert grid.is_in_editable_bounds(first,u.IntPoint(w,h)),key
    taken={(col+i,row+j) for i in range(w) for j in range(h)}
    assert not occupied.intersection(taken),key
    occupied.update(taken)
    center=(grid.cell_center(first)+grid.cell_center(last))*.5
    x,y=center.x,center.y
    buildings.append((x,y))
    size=(181,295,168) if model=='HallFront' else (184,193,154) if model in (
        'BomiHouse','LumiHouse','Acorn') else (167,213,153)
    assert 2*size[0]<=unit*h and 2*size[1]<=unit*w,key
    if room not in templates:
        path=base+'Object/Building/Interiors/L_'+room
        templates[room]=u.load_object(None,path+'.L_'+room)
        assert templates[room],path
    building=place(model,x,y,180,1,size,'Village/Buildings',u.TownDoor)
    building.set_actor_label(key+' - '+title,False)
    building.set_editor_property('address',key)
    building.set_editor_property('interior',templates[room])
    door=building.get_editor_property('point')
    door.set_relative_location(V(size[0]+19,0,90),False,False)
    door.set_editor_property('display_name',title)
    door.set_editor_property('prompt',title+' 들어가기')
    layout[-1].update(address=key,room=room,start=[col,row],plot=[w,h])
    assert (building.landing()-V(x-size[0]-129,y,90)).length()<1.
u.log('Orchard connected seven doors')

# Three by two cells between the player's home and the empty shop.
stall=actor(u.TownStall,'Market stall',500,50,0,180,'Village/Buildings')
record('SM_Stall','Village/Buildings',500,50,0,180)
buildings.append((500,50))

# Five by three cells west of the player's home.
actor(u.TownCafe,'Mongle cafe',250,-1150,0,180,'Village/Buildings')
record('SM_CafeStand','Village/Buildings',250,-1150,0,180)
buildings.append((250,-1150))

def tree(name,x,y,scale=1):
    trees.append((x,y))
    place(name,x,y,rng.randrange(-48,49),scale,(29,29,91),'Garden/Canopy')

# No paths, street furniture, hedges or flower displays. Keep large uninterrupted lawns.
for x,y in [(655,-1185),(405,1318),(-381,1195),(-368,-918),(-1236,144),
            (1280,1317),(1540,-761),(-1410,-1321)]:
    tree('Blossom',x,y,rng.uniform(.87,1.09))
for x,y in [(178,-1620),(1851,-175),(1458,566),(-937,1446),
            (584,1619),(-1650,-238),(-1760,1130),(-1123,-517)]:
    tree('Fir',x,y,rng.uniform(.93,1.14))
def vacant(x,y):
    if abs(x)<1500 and abs(y)<1600: return False
    if any(abs(x-a)<610 and abs(y-b)<625 for a,b in buildings): return False
    if any((x-a)**2+(y-b)**2<382**2 for a,b in trees): return False
    return True

# Small, irregular groves at the periphery rather than a wall of trees.
for cx,cy in [(2230,-2810),(2240,-1200),(2370,510),(2010,2100),(-2120,-2120),
              (-1950,-520),(-2250,1820),(0,-3100),(370,3190),(-1600,3250),(2410,3260)]:
    for attempt in range(22):
        x,y=cx+rng.randrange(-590,591),cy+rng.randrange(-560,561)
        if abs(x)>island['editable'][1]*unit/2-200 or abs(y)>island['editable'][0]*unit/2-200: continue
        if vacant(x,y):
            tree(rng.choice(['Fir','Fir','Blossom']),x,y,rng.uniform(.84,1.2))
actors.select_nothing()
assert u.EditorLoadingAndSavingUtils.save_map(world,dest)
(data/'Layout').mkdir(exist_ok=True)
(data/'Layout'/'Orchard.json').write_text(json.dumps(layout,indent=1),encoding='utf8')
u.log('Orchard map saved %s actors %d'%(dest,len(actors.get_all_level_actors())))
