"""Open the museum's side rooms: passages in L_Museum and the levels L_MuseumFruit, L_MuseumFish and L_MuseumFossil.

Reads MuseumHalls.json in ArtSource/Layout. Whatever already exists is left alone, so hand edits survive.
-RefreshMuseum puts only the actors this script placed (tag MuseumWing) back to the file's positions.
"""
from pathlib import Path
import json
import math
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
halls=json.loads((root/'ArtSource/Layout/MuseumHalls.json').read_text(encoding='utf8'))['rooms']
base='/Game/SubProject/'
rooms=base+'Object/Building/Interiors/'
refresh='-RefreshMuseum' in u.SystemLibrary.get_command_line()
assets=u.EditorAssetLibrary
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
V=u.Vector
TAG='MuseumWing'
places={
    'Hub':   dict(mesh='SM_RoomMuseumHub',address='Museum',title='박물관',back='중앙 전시실로 돌아가기'),
    'Fruit': dict(mesh='SM_RoomFruit',address='MuseumFruit',title='과일관',back='과일관으로 가기'),
    'Fish':  dict(mesh='SM_RoomFish',address='MuseumFish',title='물고기관',back='물고기관으로 가기'),
    'Fossil':dict(mesh='SM_RoomFossil',address='MuseumFossil',title='화석관',back='화석관으로 가기'),
}
items={**{k:'Fruit.'+k for k in ('Apple','Pear','Peach','Orange','Cherry','Persimmon')},**{k[3:]:'Fish.'+k[3:] for k in json.loads((root/'ArtSource/Fish.json').read_text(encoding='utf8'))}}

def item(art):
    """Art names of fossils start with their section."""
    if not art: return 'None'
    return items[art] if art in items else 'Fossil.'+art[len('Fossil'):]

def spawn(cls,label,at,yaw=0,folder='Museum'):
    a=actors.spawn_actor_from_class(cls,V(*at),u.Rotator(0,0,yaw))
    assert a,label
    a.set_actor_label(label,False)
    a.set_folder_path(folder)
    a.set_editor_property('tags',[TAG])
    return a

def clear():
    """True when this level still needs its actors."""
    old=[a for a in actors.get_all_level_actors() if TAG in [str(t) for t in a.get_editor_property('tags')]]
    if old and not refresh: return False
    for a in old: actors.destroy_actor(a)
    return True

def passages(plan):
    for door in plan['doors']:
        to=places[door['to']]
        a=spawn(u.TownDoor,'To '+door['to'],[*door['center'],0],door['inward_yaw'],'Access')
        a.set_editor_property('passage',True)
        a.set_editor_property('address',to['address'])
        a.set_editor_property('interior',assets.load_asset(rooms+'L_'+to['address']))
        a.get_editor_property('model').set_static_mesh(None)
        point=a.get_editor_property('point')
        # Keep the interaction ray clear of the collision plane on the exact room edge.
        point.set_relative_location(V(18,0,90),False,False)
        point.set_editor_property('display_name',to['title'])
        point.set_editor_property('prompt',to['back'])
        point.set_editor_property('reach_limit',125.)

def shell(name):
    path=rooms+name
    assert assets.does_asset_exist(path),path
    return assets.load_asset(path)

def scenery(plan):
    for block in plan.get('blocks',[]):
        a=spawn(u.TownScenery,'Solid '+block['name'],block['center'],0,'Solids')
        a.set_editor_property('half_size',V(*block['half'],block['height']*.5))

def frame(plan):
    """A shell copied from the empty hall becomes a large room with a view that follows the visitor."""
    size=plan['cells']
    pitch,length,z=40,1500,60
    for a in actors.get_all_level_actors():
        label=a.get_actor_label()
        if isinstance(a,u.TownGrid):
            a.configure(u.IntPoint(*size),u.IntPoint(*size),0,100.)
            a.set_actor_label('Museum floor %dx%d'%tuple(size),False)
        elif isinstance(a,u.TownDoor): actors.destroy_actor(a)
        elif isinstance(a,u.TownRoomCamera):
            a.set_actor_location_and_rotation(V(-math.cos(math.radians(pitch))*length,0,z+math.sin(math.radians(pitch))*length),
                u.Rotator(0,-pitch,0),False,False)
            a.set_editor_property('follow',True)
            a.set_editor_property('travel',u.Vector2D(720,620))
        elif isinstance(a,u.PointLight):
            a.set_actor_location(V(-150,-100,900),False,False)
            light=a.get_component_by_class(u.PointLightComponent)
            light.set_attenuation_radius(2600.)
            light.set_intensity(46.)
        elif isinstance(a,u.PlayerStart):
            door=plan['doors'][0]
            yaw=math.radians(door['inward_yaw'])
            a.set_actor_location(V(door['center'][0]+math.cos(yaw)*173,door['center'][1]+math.sin(yaw)*173,98),False,False)
        elif label=='Studio': a.set_actor_scale3d(V(3,3,3))

def model(mesh,labels,name):
    for a in actors.get_all_level_actors():
        if isinstance(a,u.StaticMeshActor) and a.get_actor_label() in labels:
            a.static_mesh_component.set_static_mesh(mesh)
            a.set_actor_label(name,False)
            return
    raise RuntimeError('No shell in this level')

# All levels exist before any passage points at them.
fresh=set()
for key,place in places.items():
    path=rooms+'L_'+place['address']
    if assets.does_asset_exist(path): continue
    assert assets.duplicate_asset(rooms+'L_Hall',path)
    assert assets.save_asset(path,False)
    fresh.add(key)

for key,place in places.items():
    plan=halls[place['mesh']]
    assert levels.load_level(rooms+'L_'+place['address'])
    if not clear():
        u.log('Kept '+place['address'])
        continue
    if key=='Hub':
        model(shell(place['mesh']),('Museum',),'Museum')
    else:
        if key in fresh: frame(plan)
        if key in fresh: model(shell(place['mesh']),('Hall',),place['address'])
        scenery(plan)
        for stand in plan['stands']:
            name=stand.get('item')
            a=spawn(u.TownExhibit,'Exhibit %02d %s'%(stand['order'],name or 'later'),stand['top'],180,'Exhibits')
            a.set_editor_property('item',item(name))
            a.set_editor_property('half_size',min(34.,min(stand['clear'])*.5))
        big=plan.get('centerpiece')
        if big and big.get('mesh'):
            a=spawn(u.TownExhibit,'Centerpiece',big['at'],180+big.get('yaw',0),'Exhibits')
            a.set_editor_property('section',key)
            a.set_editor_property('display',shell(big['mesh']))
            a.set_editor_property('title','긴목공룡의 뼈')
            a.set_editor_property('story','마을에서 찾은 화석이 모두 모인 날, 드디어 일어섰어요!')
            # The base is wider than an arm's reach, so its story is read at the front edge.
            half=next(b['half'][0] for b in plan['blocks'] if abs(b['center'][0]-big['at'][0])<1 and abs(b['center'][1]-big['at'][1])<1)
            point=a.get_editor_property('point')
            point.set_relative_location(V(half+10,0,15),False,False)
            point.set_editor_property('reach_limit',0.)
    passages(plan)
    assert levels.save_current_level()

assert levels.load_level(base+'Town/Orchard/L_Orchard')
wings=[p['address'] for k,p in places.items() if k!='Hub']
for a in actors.get_all_level_actors():
    if not isinstance(a,u.TownDoor) or str(a.get_editor_property('address'))!='Museum': continue
    if [str(w) for w in a.get_editor_property('wings')]!=wings:
        a.set_editor_property('wings',wings)
        assert levels.save_current_level()
u.log('Museum ready')
