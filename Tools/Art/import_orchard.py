"""UE Editor Python commandlet. Import exported FBXs, painted icons and original PCM audio."""
from pathlib import Path
import json
import unreal as u

base = '/Game/SubProject/'
source = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
data = source / 'ArtSource'
fbx = source / 'Intermediate/Orchard/Meshes'
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary
editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)

canopy={'SM_OrchardTree','SM_PearTree','SM_PeachTree','SM_OrangeTree','SM_CherryTree','SM_PersimmonTree','SM_Blossom','SM_Fir','SM_Acorn','SM_Cottage','SM_Cafe','SM_Lamp','SM_Post'}
canopy.update({'SM_HallFront','SM_NariHouse','SM_BomiHouse','SM_LumiHouse','SM_TotoHouse','SM_Stall','SM_CafeStand',
               'SM_MuseumFront','SM_BoutiqueFront','SM_OfficeFront'})

def paint(name='M_Orchard'):
    path = base+'Core/Art'
    if assets.does_asset_exist(path+'/'+name):
        return assets.load_asset(path+'/'+name)
    else:
        m = tools.create_asset(name,path,u.Material,u.MaterialFactoryNew())
    def node(kind,x,y,**values):
        n=lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y)
        for k,v in values.items():
            n.set_editor_property(k,v)
        return n
    def op(kind,a,b,x,y):
        n=node(kind,x,y)
        assert lib.connect_material_expressions(a,'',n,'A')
        assert lib.connect_material_expressions(b,'',n,'B')
        return n
    color = node('VertexColor',-960,-260)
    if name=='M_OrchardSky':
        m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
        m.set_editor_property('two_sided',True)
        assert lib.connect_material_property(color,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
        lib.recompile_material(m)
        assert assets.save_loaded_asset(m,False)
        return m
    assert lib.connect_material_property(color,'',u.MaterialProperty.MP_BASE_COLOR)
    lift = op('Multiply',color,node('Constant',-970,-42,r=.34 if name=='M_Interior' else .22),-420,-125)
    assert lib.connect_material_property(lift,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert lib.connect_material_property(node('Constant',-350,-390,r=.79),'',u.MaterialProperty.MP_ROUGHNESS)
    if name=='M_Interior':
        lib.recompile_material(m)
        assert assets.save_loaded_asset(m,False)
        return m
    # Fixed view looks along +X. All world and character materials use the same horizon.
    delta=op('Subtract',node('WorldPosition',-2400,430),node('CameraPositionWS',-2400,710),-2100,430)
    if name=='M_OrchardCanopy':
        # A 3D cone between the camera and the avatar. A small soft rim protects
        # the silhouette without moving colliders, roofs or any interaction point.
        m.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
        m.set_editor_property('dither_opacity_mask',True)
        i=u.CustomInput()
        i.set_editor_property('input_name','Ray')
        mask=node('Custom',-1280,1140,inputs=[i],output_type=u.CustomMaterialOutputType.CMOT_FLOAT1,
                  description='Player visibility / fixed boom',
                  code="""float depth = dot(Ray,float3(.8707,0,-.4919));
float2 offset = float2(Ray.y, dot(Ray,float3(.4919,0,.8707)));
float r = length(offset*float2(1.2,1))/max(depth,1.);
float disk = 1-smoothstep(.067,.119,r);
float front = 1-smoothstep(1140.,1200.,depth);
return 1-disk*front;""")
        assert lib.connect_material_expressions(delta,'',mask,'Ray')
        assert lib.connect_material_property(mask,'',u.MaterialProperty.MP_OPACITY_MASK)
    ahead=op('DotProduct',delta,node('Constant3Vector',-2100,710,constant=u.LinearColor(1,0,0,1)),-1850,430)
    d=op('Subtract',ahead,node('Constant',-1850,710,r=1400),-1600,430)
    d=op('Max',d,node('Constant',-1600,710,r=0),-1380,430)
    d=op('Multiply',d,d,-1160,430)
    fall=op('Multiply',d,node('Constant3Vector',-1120,710,constant=u.LinearColor(0,0,-.000105,1)),-730,430)
    assert lib.connect_material_property(fall,'',u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    lib.recompile_material(m)
    assert assets.save_loaded_asset(m,False)
    return m

def fbx_settings():
    opts = u.FbxImportUI()
    opts.set_editor_property('automated_import_should_detect_type',False)
    opts.set_editor_property('mesh_type_to_import',u.FBXImportType.FBXIT_STATIC_MESH)
    opts.set_editor_property('import_as_skeletal',False)
    opts.set_editor_property('import_mesh',True)
    opts.set_editor_property('import_materials',False)
    opts.set_editor_property('import_textures',False)
    opt = opts.get_editor_property('static_mesh_import_data')
    for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,
                    convert_scene=False,convert_scene_unit=False,build_nanite=False,
                    vertex_color_import_option=u.VertexColorImportOption.REPLACE,
                    normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
        opt.set_editor_property(k,v)
    return opts

def task(file, folder):
    t = u.AssetImportTask()
    t.set_editor_property('automated',True)
    t.set_editor_property('filename',str(file))
    t.set_editor_property('destination_path',base+folder)
    t.set_editor_property('destination_name',file.stem)
    t.set_editor_property('replace_existing',True)
    t.set_editor_property('replace_existing_settings',True)
    if file.suffix=='.fbx':
        t.set_editor_property('factory',u.FbxFactory())
        t.set_editor_property('options',fbx_settings())
    return t

def run():
    flags = u.SystemLibrary.get_command_line()
    m=paint()
    # Path batches need an ISM shader in the cooked game as well as the editor.
    if not m.get_editor_property('used_with_instanced_static_meshes'):
        m.set_editor_property('used_with_instanced_static_meshes',True)
        lib.recompile_material(m)
        assert assets.save_loaded_asset(m,False)
        u.log('Orchard enabled instanced paving')
    if '-PavingUsageOnly' in flags: return
    occluding=paint('M_OrchardCanopy')
    sky=paint('M_OrchardSky')
    interior=paint('M_Interior')
    def material(name):
        if name in canopy: return occluding
        if name in ('SM_Sky','SM_IslandSky','SM_RoomStudio'): return sky
        if name.startswith('SM_Room'): return interior
        return m
    tasks=[]
    for manifest in data.glob('*.json'):
        if '-ArtGroup=' in flags and '-ArtGroup='+manifest.stem not in flags: continue
        for name,spec in json.loads(manifest.read_text(encoding='utf8')).items():
            if '-Repaint' in flags:
                if name not in canopy and name!='SM_Sky': continue
                o=assets.load_asset(base+spec['folder']+'/'+name)
                assert o,name
                o.set_material(0,material(name))
                assert assets.save_loaded_asset(o,False)
                continue
            tasks.append(task(fbx/(name+'.fbx'),spec['folder']))
    if '-Repaint' in flags:
        u.log('Orchard occlusion and sky materials assigned')
        return
    if '-MeshesOnly' not in flags and ('-ArtGroup=' not in flags or '-ArtGroup=Items' in flags):
        tasks.extend(task(f,'Player/UI/Icons') for f in (data/'Icons').glob('*.png'))
        tasks.extend(task(f,'Core/Audio') for f in (data/'Audio').glob('*.wav'))
    if '-MeshesOnly' not in flags and '-ArtGroup=Decoration' in flags:
        tasks.extend(task(data/'Icons'/('T_'+n+'.png'),'Player/UI/Icons')
                     for n in ('Picket','Chair','Lamp','Bench','Sign','PathEarth','PathStone','PathDeck'))
    if '-MeshesOnly' not in flags and '-ArtGroup=Furniture' in flags:
        tasks.extend(task(data/'Icons'/('T_'+n+'.png'),'Player/UI/Icons') for n in ('Bed','Desk','Sofa'))
    if '-MeshesOnly' not in flags and '-ArtGroup=Market' in flags:
        tasks.extend(task(data/'Icons'/('T_'+n+'.png'),'Player/UI/Icons') for n in
                     ('Branch','Stone','Flower','Shell','Plank','Cloth','Workbench','Table','Planter','Shelf','Campfire','Stool'))
        tasks.extend(task(data/'Audio'/('S_'+n+'.wav'),'Core/Audio') for n in ('Coin','Craft'))
    if '-MeshesOnly' not in flags and '-ArtGroup=Cafe' in flags:
        tasks.extend(task(f,'Player/UI/Icons') for k in ('Drink','Cafe') for f in (data/'Icons').glob('T_%s*.png'%k))
        tasks.extend(task(data/'Audio'/('S_'+n+'.wav'),'Core/Audio') for n in ('Pour','Serve'))
    if '-MeshesOnly' not in flags and '-ArtGroup=Startup' in flags:
        tasks.extend(task(f,'Player/UI/Icons') for f in (data/'Icons').glob('T_Bread*.png'))
    if '-MeshesOnly' not in flags and '-ArtGroup=Catalog' in flags:
        catalog=json.loads((data/'Catalog.json').read_text(encoding='utf8'))
        tasks.extend(task(data/'Icons'/('T_'+name[3:]+'.png'),'Player/UI/Icons') for name in catalog)
    if '-MeshesOnly' not in flags and any('-ArtGroup='+g in flags for g in ('Museum','Exhibits','Fruits','Fish','Fossils')):
        group=flags.split('-ArtGroup=')[-1].split()[0].strip('"')
        museum=json.loads((data/(group+'.json')).read_text(encoding='utf8'))
        tasks.extend(task(data/'Icons'/('T_'+name[3:]+'.png'),'Player/UI/Icons') for name in museum
                     if (data/'Icons'/('T_'+name[3:]+'.png')).exists())
    if '-ArtGroup=Fossils' in flags: tasks.append(task(data/'Icons/T_Fossil.png','Player/UI/Icons'))
    if '-ArtGroup=Phone' in flags:
        tasks.extend(task(f,'Player/UI/Icons') for f in (data/'Icons').glob('T_Phone*.png'))
    if '-ArtOnly=' in flags:
        selected=flags.split('-ArtOnly=')[-1].split()[0].split(',')
        tasks=[t for t in tasks if t.get_editor_property('destination_name') in selected]
        assert len(tasks)==len(selected)
    tools.import_asset_tasks(tasks)
    for t in tasks:
        result=t.get_objects()
        assert result,t.get_editor_property('filename')
        o=result[0]
        if isinstance(o,u.StaticMesh):
            o.set_material(0,material(o.get_name()))
            if (o.get_name() in ('SM_Pond','SM_OrchardTree') or '-ArtGroup=Fruits' in flags and o.get_name().endswith('Tree')) and editor.get_simple_collision_count(o)==0:
                assert editor.add_simple_collisions(o,u.ScriptCollisionShapeType.NDOP26)>=0
            bounds=o.get_bounds()
            u.log('Mesh %s bounds %s'%(o.get_name(),bounds.box_extent))
        if isinstance(o,u.Texture2D):
            o.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
            o.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
            o.set_editor_property('never_stream',True)
        assert assets.save_loaded_asset(o,False),o.get_name()
    u.log('Orchard imported %d assets'%len(tasks))

run()
