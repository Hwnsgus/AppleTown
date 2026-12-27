"""Build the three separately editable, streamable room maps from Spaces.json."""
from pathlib import Path
import json
import math
import unreal as u

data=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'ArtSource'
spec=json.loads((data/'Layout/Spaces.json').read_text(encoding='utf8'))
base='/Game/SubProject/Object/Building/Interiors/'
ops=u.EditorLoadingAndSavingUtils
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assets=u.EditorAssetLibrary
V=u.Vector
unit=spec['tile_cm']

def actor(cls,name,x=0,y=0,z=0,yaw=0,folder='Shell'):
    ob=actors.spawn_actor_from_class(cls,V(x,y,z),u.Rotator(0,0,yaw))
    assert ob,name
    ob.set_actor_label(name,False)
    ob.set_folder_path(folder)
    return ob

def mesh(name):
    m=assets.load_asset(base+'SM_Room'+name)
    assert m,name
    return m

def static(name):
    a=actor(u.StaticMeshActor,name,yaw=180)
    c=a.get_component_by_class(u.StaticMeshComponent)
    c.set_static_mesh(mesh(name))
    c.set_collision_profile_name('NoCollision')
    a.set_actor_enable_collision(False)
    if name=='Studio':
        c.set_editor_property('cast_shadow',False)
    return a

def camera(name,size):
    # Leave space under the front step for the prompt. Width is measured along world Y.
    pitch={'Home':37,'Resident':38,'Hall':35}[name]
    length={'Home':1270,'Resident':1540,'Hall':1530}[name]*unit/100
    z={'Home':49,'Resident':36,'Hall':69}[name]
    a=actor(u.TownRoomCamera,'Room view',-math.cos(math.radians(pitch))*length,0,
            z+math.sin(math.radians(pitch))*length,folder='View')
    a.set_actor_rotation(u.Rotator(0,-pitch,0),False)
    c=a.get_component_by_class(u.CameraComponent)
    c.set_aspect_ratio(16/9)
    c.set_field_of_view({'Home':60,'Resident':61,'Hall':55}[name])
    c.set_editor_property('constrain_aspect_ratio',False)
    settings=c.get_editor_property('post_process_settings')
    for key,val in [('auto_exposure_method',u.AutoExposureMethod.AEM_MANUAL),
                    ('auto_exposure_apply_physical_camera_exposure',False),('auto_exposure_bias',-.52),
                    ('vignette_intensity',.24),('bloom_intensity',.06),('motion_blur_amount',0.)]:
        settings.set_editor_property('override_'+key,True)
        settings.set_editor_property(key,val)
    c.set_editor_property('post_process_settings',settings)
    # Local bounce lighting also makes it possible to work directly in the level.
    a=actor(u.PointLight,'Window bounce',-120,-80,421,folder='View')
    light=a.get_component_by_class(u.PointLightComponent)
    light.set_mobility(u.ComponentMobility.MOVABLE)
    light.set_editor_property('light_color',u.Color(255,235,204,255))
    light.set_editor_property('source_radius',146.)
    light.set_editor_property('cast_shadows',False)
    light.set_attenuation_radius(1100.)
    light.set_intensity(18.)

def build(name,size):
    dest=base+'L_'+name
    world=ops.new_blank_map(False)
    assert world
    floor=actor(u.TownGrid,name+' floor %dx%d'%tuple(size))
    floor.configure(u.IntPoint(*size),u.IntPoint(*size),0,unit)
    static(name)
    static('Studio')
    s=-size[1]*unit*.5
    exit_door=actor(u.TownDoor,'Village exit',s,0,0,0,'Access')
    exit_door.set_editor_property('exit',True)
    exit_door.get_editor_property('model').set_static_mesh(mesh('Exit'))
    point=exit_door.get_editor_property('point')
    # Keep the interaction ray clear of the collision plane on the exact room edge.
    point.set_relative_location(V(18,0,90),False,False)
    point.set_editor_property('display_name','마을로 나가는 문')
    point.set_editor_property('prompt','마을로 나가기')
    actor(u.PlayerStart,'Preview start',s+173,0,98,180,'Access')
    camera(name,size)
    actors.select_nothing()
    assert ops.save_map(world,dest)
    u.log('Room saved %s %dx%d'%(dest,*size))

if '-RebuildRoomMaps' not in u.SystemLibrary.get_command_line():
    for name in spec['rooms']:
        if assets.does_asset_exist(base+'L_'+name):
            raise RuntimeError('Existing room preserved. Pass -RebuildRoomMaps only to reset the shells.')
for name,size in spec['rooms'].items():
    build(name,size)
