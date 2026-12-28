"""Give some of the island's fruit trees another fruit, and the fruit hall its new exhibits.

No tree is added or moved, so furniture and paths in a save never collide with one. A tree that already
grows something other than apples, or whose model was changed by hand, is left alone.
Reads fruit_at in ArtSource/Fruits.json: three branch positions in the tree's own axes.
"""
from pathlib import Path
import json
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
art=json.loads((root/'ArtSource/Fruits.json').read_text(encoding='utf8'))
halls=json.loads((root/'ArtSource/Layout/MuseumHalls.json').read_text(encoding='utf8'))['rooms']
base='/Game/SubProject/'
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
# One of each close to the village and one on the coast. The square keeps its apples.
kinds=dict(BeeLane='Pear',NorthBay='Pear',Spring='Peach',WestBeach='Peach',Boardwalk='Orange',EastBeach='Orange',
           Picnic='Cherry',EastBay='Cherry',Grove='Persimmon',SouthBay='Persimmon')

assert levels.load_level(base+'Town/Orchard/L_Orchard')
seen,changed=set(),0
for a in actors.get_all_level_actors():
    if not isinstance(a,u.TownAppleTree): continue
    name=str(a.get_editor_property('tree_id'))
    if name not in kinds: continue
    seen.add(name)
    model=a.get_editor_property('model')
    if str(a.get_editor_property('kind'))!='Fruit.Apple' or model.static_mesh.get_name()!='SM_OrchardTree':
        u.log('Kept '+name)
        continue
    kind=kinds[name]
    mesh=u.load_asset(base+'Object/Collectible/SM_'+kind+'Tree')
    fruit=u.load_asset(base+'Object/Collectible/SM_'+kind)
    assert mesh and fruit,kind
    a.set_editor_property('kind','Fruit.'+kind)
    model.set_static_mesh(mesh)
    parts=a.get_editor_property('fruit')
    spots=art['SM_'+kind+'Tree'].get('fruit_at')
    assert len(parts)==3 and (spots is None or len(spots)==3),kind
    for i,part in enumerate(parts):
        part.set_static_mesh(fruit)
        if spots: part.set_relative_location(u.Vector(*spots[i]),False,False)
    changed+=1
assert seen==set(kinds),set(kinds)-seen
if changed: assert levels.save_current_level()

assert levels.load_level(base+'Object/Building/Interiors/L_MuseumFruit')
stands=[s for s in halls['SM_RoomFruit']['stands'] if s.get('item')]
filled=0
for a in actors.get_all_level_actors():
    if not isinstance(a,u.TownExhibit) or str(a.get_editor_property('item'))!='None': continue
    at=a.get_actor_location()
    for s in stands:
        if abs(at.x-s['top'][0])<5 and abs(at.y-s['top'][1])<5:
            a.set_editor_property('item','Fruit.'+s['item'])
            a.set_actor_label('Exhibit %02d %s'%(s['order'],s['item']),False)
            filled+=1
if filled: assert levels.save_current_level()
u.log('Fruits ready: %d trees, %d exhibits'%(changed,filled))
