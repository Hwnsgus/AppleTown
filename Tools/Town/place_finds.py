"""Fill the free stands of the fish and fossil halls and add the ones missing from MuseumHalls.json.

Existing actors stay where they are. A stand that already names another find is left alone.
"""
from pathlib import Path
import json
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
halls=json.loads((root/'ArtSource/Layout/MuseumHalls.json').read_text(encoding='utf8'))['rooms']
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
rooms='/Game/SubProject/Object/Building/Interiors/'
V=u.Vector

def spawn(cls,label,at,yaw,folder):
    a=actors.spawn_actor_from_class(cls,V(*at),u.Rotator(0,0,yaw))
    assert a,label
    a.set_actor_label(label,False)
    a.set_folder_path(folder)
    a.set_editor_property('tags',['MuseumWing'])
    return a

for key in ('Fish','Fossil'):
    plan=halls['SM_Room'+key]
    assert levels.load_level(rooms+'L_Museum'+key)
    here=lambda cls:[(a,a.get_actor_location()) for a in actors.get_all_level_actors() if isinstance(a,cls)]
    near=lambda found,at:next((a for a,p in found if abs(p.x-at[0])<5 and abs(p.y-at[1])<5),None)
    stands,solids=here(u.TownExhibit),here(u.TownScenery)
    filled=added=0
    for block in plan['blocks']:
        if near(solids,block['center']): continue
        a=spawn(u.TownScenery,'Solid '+block['name'],block['center'],0,'Solids')
        a.set_editor_property('half_size',V(*block['half'],block['height']*.5))
        added+=1
    for s in plan['stands']:
        art=s.get('item')
        name='None' if not art else 'Fish.'+art if key=='Fish' else 'Fossil.'+art[len('Fossil'):]
        label='Exhibit %02d %s'%(s['order'],art or 'later')
        a=near(stands,s['top'])
        if not a:
            a=spawn(u.TownExhibit,label,s['top'],180,'Exhibits')
            a.set_editor_property('half_size',min(34.,min(s['clear'])*.5))
            added+=1
        elif str(a.get_editor_property('item'))!='None' or not art: continue
        a.set_editor_property('item',name)
        a.set_actor_label(label,False)
        filled+=1
    if filled or added: assert levels.save_current_level()
    u.log('Finds ready in %s: %d stands filled, %d actors added'%(key,filled,added))
