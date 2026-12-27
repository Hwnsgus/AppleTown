"""Assemble the exact Blender pivots in each character appearance data asset.

Residents by default. Pass -LookGroup=Keepers for the people with a job in the village.
"""
import unreal as u
from pathlib import Path
import json
data=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'ArtSource'
group='Keepers' if '-LookGroup=Keepers' in u.SystemLibrary.get_command_line() else 'Residents'
manifest=json.loads((data/(group+'.json')).read_text(encoding='utf8'))
assets=u.EditorAssetLibrary
factory=u.DataAssetFactory()
factory.set_editor_property('data_asset_class',u.TownLook)
tools=u.AssetToolsHelpers.get_asset_tools()
for model in sorted(set(item['folder'] for item in manifest.values())):
    folder='/Game/SubProject/'+model
    name=model.split('/')[-1]
    filename='DA_'+name
    path=folder+'/'+filename
    look=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(filename,folder,u.TownLook,factory)
    parts=[]
    for mesh,info in manifest.items():
        if info['folder']!=model:continue
        x,y,z=info['pivot']
        part=u.TownPart()
        part.set_editor_property('mesh',assets.load_asset(folder+'/'+mesh))
        part.set_editor_property('joint',mesh.split('_')[-1])
        part.set_editor_property('pivot',u.Vector(-y,-x,z))
        parts.append(part)
    look.set_editor_property('parts',parts)
    look.set_editor_property('flying',name in ['Bomi','Lumi'])
    look.set_editor_property('scale',{'Pip':1.,'Miso':.97,'Nari':.93,'Toto':.96,'Bomi':.81,'Lumi':.82,
                                      'Duri':.96,'Beodeul':1.,'Bogeul':.97,'Syami':.97}[name])
    assert assets.save_loaded_asset(look,False)
    u.log('Orchard look '+path+' '+str(len(parts)))
