"""Import Data/NPC/Dialogue.csv and give each placed resident its data asset.

Run it again after editing the CSV or the table below. Meshes and looks are never touched.
"""
from pathlib import Path
import unreal as u

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
base='/Game/SubProject/NPC/'
assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
P=u.TownPersonality

# Resident ID, name, personality. The ID is also the address of the front door and is written to saves.
RESIDENTS=[
    ('Bomi','보미',P.LAZY),
    ('Toto','토토',P.DILIGENT),
    ('Miso','미소',P.CHATTY),
    ('Nari','나리',P.GRUMPY),
    ('Lumi','루미',P.SHY)]

factory=u.CSVImportFactory()
settings=factory.get_editor_property('automated_import_settings')
settings.set_editor_property('import_type',u.CSVImportType.ECSV_DATA_TABLE)
settings.set_editor_property('import_row_struct',u.TownLine.static_struct())
factory.set_editor_property('automated_import_settings',settings)
task=u.AssetImportTask()
for key,value in dict(filename=str(root/'Data/NPC/Dialogue.csv'),destination_path=base+'Dialogue',
                      destination_name='DT_Dialogue',automated=True,replace_existing=True,save=True,factory=factory).items():
    task.set_editor_property(key,value)
tools.import_asset_tasks([task])
table=assets.load_asset(base+'Dialogue/DT_Dialogue')
assert table,'dialogue import failed'
rows=len(u.DataTableFunctionLibrary.get_data_table_row_names(table))
source=sum(1 for line in open(root/'Data/NPC/Dialogue.csv',encoding='utf-8-sig') if line.strip())-1
assert rows==source,(rows,source)

data={}
for key,name,personality in RESIDENTS:
    path=base+'Residents/DA_Resident_'+key
    asset=assets.load_asset(path) if assets.does_asset_exist(path) else None
    if not asset:
        maker=u.DataAssetFactory()
        maker.set_editor_property('data_asset_class',u.TownResidentData)
        asset=tools.create_asset('DA_Resident_'+key,base+'Residents',u.TownResidentData,maker)
    assert asset,key
    for field,value in dict(id=key,display_name=name,personality=personality,address=key).items():
        asset.set_editor_property(field,value)
    assert assets.save_loaded_asset(asset,False),key
    data[key]=asset

levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert levels.load_level('/Game/SubProject/Town/Orchard/L_Orchard')
placed={a.get_actor_label():a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
        if isinstance(a,u.TownNPCCharacter)}
for key,asset in data.items():
    actor=placed[key]
    actor.modify()
    actor.set_editor_property('resident',asset)
assert levels.save_current_level()
u.log('Residents ready: %d lines, %d neighbours'%(rows,len(data)))
