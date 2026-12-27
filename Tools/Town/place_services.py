"""Add the village manager, the museum, the boutique and the town office to an existing island.

Reads Facilities.json and Civic.json in ArtSource/Layout. Whatever already exists is left alone, so hand edits survive.
-RefreshServices puts only the actors this script placed (tag TownService) back to the file's positions.
"""
from pathlib import Path
import json
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
spec=json.loads((root/'ArtSource/Layout/Facilities.json').read_text(encoding='utf8'))
civic=json.loads((root/'ArtSource/Layout/Civic.json').read_text(encoding='utf8'))['rooms']
items={'Apple':'Fruit','Minnow':'Fish','Carp':'Fish','Koi':'Fish','Branch':'Material','Stone':'Material','Flower':'Material','Shell':'Material'}
base='/Game/SubProject/'
rooms=base+'Object/Building/Interiors/'
refresh='-RefreshServices' in u.SystemLibrary.get_command_line()
assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
V=u.Vector
TAG='TownService'

def mesh(path,fallback):
    if assets.does_asset_exist(path): return assets.load_asset(path)
    u.log_warning('Placeholder for '+path)
    return assets.load_asset(fallback)

def profile(key,name):
    folder,asset=base+'NPC/Service','DA_Profile_'+key
    path=folder+'/'+asset
    if assets.does_asset_exist(path): data=assets.load_asset(path)
    else:
        maker=u.DataAssetFactory()
        maker.set_editor_property('data_asset_class',u.TownResidentData)
        data=tools.create_asset(asset,folder,u.TownResidentData,maker)
        data.set_editor_property('id',key)
        data.set_editor_property('display_name',name)
        data.set_editor_property('personality',u.TownPersonality.ANY)
    look=base+'NPC/Character/%s/DA_%s'%(key,key)
    if assets.does_asset_exist(look): data.set_editor_property('look',assets.load_asset(look))
    assert assets.save_loaded_asset(data,False)
    return data

def blueprint(key,info):
    folder,name=base+'NPC/Service','BP_'+key
    path=folder+'/'+name
    if not assets.does_asset_exist(path):
        maker=u.BlueprintFactory()
        maker.set_editor_property('parent_class',u.TownServiceNPC)
        bp=tools.create_asset(name,folder,u.Blueprint,maker)
        default=u.get_default_object(bp.generated_class())
        data=profile(key,info['name'])
        default.set_editor_property('profile',data)
        default.set_editor_property('services',[getattr(u.TownService,j) for j in info['jobs']])
        look=data.get_editor_property('look')
        if look: default.set_editor_property('look',look)
        u.BlueprintEditorLibrary.compile_blueprint(bp)
        assert assets.save_loaded_asset(bp,False)
    else: profile(key,info['name'])
    return assets.load_blueprint_class(path)

def spawn(cls,label,at,yaw=0,folder='Service'):
    a=actors.spawn_actor_from_class(cls,V(*at),u.Rotator(0,0,yaw))
    assert a,label
    a.set_actor_label(label,False)
    a.set_folder_path(folder)
    a.set_editor_property('tags',[TAG])
    return a

def placed():
    return [a for a in actors.get_all_level_actors() if TAG in [str(t) for t in a.get_editor_property('tags')]]

def clear():
    """True when this level still needs its actors."""
    old=placed()
    if old and not refresh: return False
    for a in old: actors.destroy_actor(a)
    return True

people={key:blueprint(key,info) for key,info in spec['keepers'].items()}

for key,place in spec['places'].items():
    path=rooms+'L_'+key
    if not assets.does_asset_exist(path):
        assert assets.duplicate_asset(rooms+'L_Hall',path)
        assert assets.save_asset(path,False)
    assert levels.load_level(path)
    if not clear():
        u.log('Kept '+path)
        continue
    shell=mesh(rooms+place['room'],rooms+'SM_RoomHall')
    for a in actors.get_all_level_actors():
        if isinstance(a,u.StaticMeshActor) and a.get_actor_label() in ('Hall',key):
            a.static_mesh_component.set_static_mesh(shell)
            a.set_actor_label(key,False)
        if isinstance(a,u.TownGrid): a.set_actor_label(key+' floor',False)
    plan=civic[place['room']]
    spawn(people[place['keeper']],place['keeper'],[*plan['keeper']['xy'],91],plan['keeper']['yaw'])
    for block in plan['blocks']:
        a=spawn(u.TownScenery,'Solid '+block['name'],block['center'],0,'Solids')
        a.set_editor_property('half_size',V(*block['half'],block['height']*.5))
    for stand in plan.get('stands',[]):
        a=spawn(u.TownExhibit,'Exhibit '+stand['item'],stand['top'],180,'Exhibits')
        a.set_editor_property('item',items[stand['item']]+'.'+stand['item'])
    assert levels.save_current_level()

assert levels.load_level(base+'Town/Orchard/L_Orchard')
if clear():
    size=V(181,295,168)
    for key,place in spec['places'].items():
        x,y=place['center']
        front=mesh(base+'Object/Building/'+place['front'],base+'Object/Building/SM_HallFront')
        a=spawn(u.TownDoor,key+' - '+place['title'],[x,y,0],180,'Village/Buildings')
        a.get_editor_property('model').set_static_mesh(front)
        a.set_editor_property('half_size',size)
        a.set_editor_property('address',key)
        a.set_editor_property('interior',assets.load_asset(rooms+'L_'+key))
        door=a.get_editor_property('point')
        door.set_relative_location(V(size.x+19,0,90),False,False)
        door.set_editor_property('display_name',place['title'])
        door.set_editor_property('prompt',place['title']+' 들어가기')
        assert (a.landing()-V(x-size.x-129,y,90)).length()<1.
    who=spec['manager']
    spawn(people[who['key']],who['key'],[*who['at'],91],who['yaw'],'Village/People')
    assert levels.save_current_level()
u.log('Services ready')
