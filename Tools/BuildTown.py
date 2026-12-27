"""Build the disposable prototype level and its curved terrain material in UE Editor."""
import unreal as u
import random

root = '/Game/SubProject/Town/Prototype'
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
V = u.Vector
random.seed(8)

def make(name, cls, factory):
    if assets.does_asset_exist(root+'/'+name):
        return assets.load_asset(root+'/'+name)
    return tools.create_asset(name, root, cls, factory)

m = make('M_Horizon', u.Material, u.MaterialFactoryNew())
lib.delete_all_material_expressions(m)

def node(kind, x, y, **fields):
    n = lib.create_material_expression(m, getattr(u,'MaterialExpression'+kind), x, y)
    for key, val in fields.items():
        n.set_editor_property(key, val)
    return n

def op(kind, a, b, x):
    n = node(kind, x, 0)
    assert lib.connect_material_expressions(a,'',n,'A')
    assert lib.connect_material_expressions(b,'',n,'B')
    return n

# World X is the fixed camera's horizontal forward vector. Keep the near field level.
delta = op('Subtract',node('WorldPosition',-2400,0),node('CameraPositionWS',-2400,240),-2100)
forward = op('DotProduct',delta,node('Constant3Vector',-2100,240,constant=u.LinearColor(1,0,0,1)),-1850)
d = op('Subtract',forward,node('Constant',-1850,240,r=1400),-1600)
d = op('Max',d,node('Constant',-1600,240,r=0),-1350)
square = op('Multiply',d,d,-1100)
offset = op('Multiply',square,node('Constant3Vector',-1100,240,constant=u.LinearColor(0,0,-0.000105,1)),-850)
color = node('VectorParameter',-600,-300,parameter_name='Tint',default_value=u.LinearColor(.25,.6,.35,1))
assert lib.connect_material_property(offset,'',u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
assert lib.connect_material_property(color,'',u.MaterialProperty.MP_BASE_COLOR)
lib.recompile_material(m)
assets.save_loaded_asset(m)

def tint(name, r,g,b):
    mi = make('MI_'+name,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(mi,m)
    lib.set_material_instance_vector_parameter_value(mi,'Tint',u.LinearColor(r,g,b,1))
    assets.save_loaded_asset(mi)
    return mi

grass = tint('Grass',.32,.68,.27)
leaf = tint('Leaf',.055,.36,.17)
bark = tint('Bark',.34,.16,.08)
water = tint('Water',.04,.52,.77)
path = tint('Sand',.87,.66,.34)
fruit = tint('Fruit',.92,.14,.06)
if assets.does_asset_exist(root+'/L_Town'):
    raise RuntimeError('Existing level preserved. Use a new prototype path.')
assert level.new_level(root+'/L_Town')
meshes = {k:assets.load_asset('/Engine/BasicShapes/'+k) for k in ['Cube','Sphere','Cylinder']}

def spawn(cls,x,y,z):
    return actors.spawn_actor_from_class(cls,V(x,y,z))

def attach_crown(child, tree):
    mesh = child.get_component_by_class(u.StaticMeshComponent)
    mesh.set_mobility(u.ComponentMobility.MOVABLE)
    keep = u.AttachmentRule.KEEP_WORLD
    child.attach_to_actor(tree,'None',keep,keep,keep,False)

def shape(kind, pos, scale, mat, solid=False, prop=False):
    obj = spawn(u.TownProp if prop else u.StaticMeshActor,*pos)
    model = obj.get_component_by_class(u.StaticMeshComponent)
    model.set_static_mesh(meshes[kind])
    model.set_material(0,mat)
    obj.set_actor_scale3d(V(*scale))
    model.set_editor_property('bounds_scale',3.0)
    if not solid:
        model.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return obj

def action(obj,kind,name,prompt):
    p = obj.get_component_by_class(u.TownInteractionPoint)
    p.set_editor_property('action',kind)
    p.set_editor_property('display_name',name)
    p.set_editor_property('prompt',prompt)

spawn(u.PlayerStart,0,0,100)
spawn(u.TownNPCCharacter,170,-125,95)
sun = spawn(u.DirectionalLight,0,0,1200)
sun.set_actor_rotation(u.Rotator(0,-53,-32),False)
spawn(u.SkyAtmosphere,0,0,0)
spawn(u.SkyLight,0,0,500)
for x in range(-3000,5401,200):
    shape('Cube',(x,0,-30),(2,82,.6),grass,True)
    shape('Cube',(x,0,1),(2,1.45,.02),path)
for x,y in [(220,205),(-310,-300),(550,-340),(700,235)]+[(x,side*random.randint(440,1850)) for x in range(-2000,4100,240) for side in [-1,1]]:
    tree = shape('Cylinder',(x,y,85),(.72,.72,1.7),bark,True,True)
    action(tree,u.TownAction.TREE,'사과나무','나무 흔들기')
    attach_crown(shape('Sphere',(x,y,224),(2.3,2.3,2.65),leaf), tree)
    for dy in [-55,40]:
        attach_crown(shape('Sphere',(x-98,y+dy,225),(.27,.27,.27),fruit), tree)
pond = shape('Cylinder',(-125,410,3),(3.6,3.6,.05),water,True,True)
action(pond,u.TownAction.FISH,'연못','낚시 준비')
pond.get_component_by_class(u.TownInteractionPoint).set_relative_location(V(0,-48,0),False,False)
level.save_current_level()
u.log('Town ready')
