"""Add the market stall to an existing L_Orchard once. Nothing else in the map is moved."""
from pathlib import Path
import json
import unreal as u

dest='/Game/SubProject/Town/Orchard/L_Orchard'
layout=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'ArtSource/Layout/Orchard.json'
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level(dest)
found=[a for a in actors.get_all_level_actors() if isinstance(a,u.TownStall)]
if found:
    u.log('Stall already stands at %s'%found[0].get_actor_location())
else:
    # Three by two cells, north of the square and facing the player. Also written in place_orchard.py.
    x,y=500,50
    stall=actors.spawn_actor_from_class(u.TownStall,u.Vector(x,y,0),u.Rotator(0,0,180))
    assert stall
    stall.set_actor_label('Market stall',False)
    stall.set_folder_path('Village/Buildings')
    stall.set_editor_property('tags',['OrchardLayout'])
    assert stall.get_editor_property('model').static_mesh
    assert levels.save_current_level()
    records=json.loads(layout.read_text(encoding='utf8'))
    records.append(dict(name='SM_Stall',group='Village/Buildings',xyz=[x,y,0],yaw=180,scale=1.))
    layout.write_text(json.dumps(records,indent=1),encoding='utf8')
    u.log('Stall placed')
