"""Regenerate the 34 new collection meshes, model sheets, and inventory icons."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import catalog_home as home
import catalog_lights as lights
import catalog_kitchen as kitchen
import catalog_bath as bath
import catalog_hobby as hobby

# Each key names one Blender object, one FBX and one transparent icon. Tile bounds
# are checked again in UE with the item footprints and the imported mesh bounds.
SETS=[
    ('Seaside', [home.deckchair,home.shell_seat,home.moon_bed,home.picnic,home.nightstand]),
    ('Workshop', [home.dresser,home.wardrobe,home.cubby,home.sewing]),
    ('Lighting', [lights.tulip_light,lights.floor_light,lights.star_lantern,lights.rocket]),
    ('Kitchen', [kitchen.oven,kitchen.fridge,kitchen.coffee_cart,kitchen.bakery_case,kitchen.tea_shelf,kitchen.gelato]),
    ('Bath', [bath.washstand,bath.bathtub,bath.washer,bath.laundry,bath.mirror,bath.hamper]),
    ('Hobby', [hobby.keyboard,hobby.gramophone,hobby.telescope,hobby.easel,hobby.surfboard,hobby.barbell]),
    ('Garden', [lights.fountain,lights.birdhouse,lights.citrus])]
WIDE={'MoonBed','Picnic','Wardrobe','Cubby','Sewing','CoffeeCart','BakeryCase','Gelato',
      'Bathtub','Laundry','Keyboard','Barbell','Fountain'}
DEEP={'MoonBed','Deckchair','Fountain'}

def prepare(group,model,i,row,count):
    name=model.name[3:]
    assert model.name not in MANIFEST
    # Place every origin on the finished floor, including splayed feet.
    vs=list(map(Vector,model.vertices))
    low=min(v.z for v in vs)
    assert abs(low)<3,(name,low)
    for v in vs: v.z-=low
    model.vertices=vs
    w,h=(2 if name in WIDE else 1),(2 if name in DEEP else 1)
    assert all(abs(v.x)<=50*w and abs(v.y)<=50*h for v in vs),(
        name, max(abs(v.x) for v in vs),max(abs(v.y) for v in vs))
    assert max(v.z for v in vs)<209,name
    obj=export(model,'Object/Furniture',((i-(count-1)*.5)*216,(3-row)*222,0))
    entry=MANIFEST[model.name]
    entry.update(tiles=[w,h],set=group)
    group_collection=bpy.data.collections.get(group)
    if not group_collection:
        group_collection=bpy.data.collections.new(group)
        bpy.data.collections['Object/Furniture'].children.link(group_collection)
    group_collection.objects.link(obj)
    bpy.data.collections['Object/Furniture'].objects.unlink(obj)
    print(name, entry['triangles'], 'triangles')

def icon(model):
    reset()
    model.object(bpy.context.scene.collection)
    # Fit projected vertices instead of a bounding cube. Keeps long, short and
    # rounded silhouettes at a consistent scale without trimming side details.
    offset=Vector((.48,-1,.49))
    if model.name in ('SM_FloorLight','SM_Bathtub','SM_Deckchair','SM_Picnic','SM_MoonBed','SM_Fountain'):
        offset.z=.79
    look=(-offset).to_track_quat('-Z','Y')
    pts=[look.inverted()@v for v in model.vertices]
    lo=Vector([min(v[j] for v in pts) for j in range(3)])
    hi=Vector([max(v[j] for v in pts) for j in range(3)])
    size=hi-lo
    studio(look@((hi+lo)*.5),max(size.x,size.y)*1.13,offset,(256,256),20,True)
    render(OUT/'Icons'/('T_'+model.name[3:]+'.png'))

def sheet(models):
    reset()
    # A real 3D studio, not a collage of the icons.
    for i,model in enumerate(models):
        row,col=divmod(i,7)
        count=min(7,len(models)-row*7)
        o=model.object(bpy.context.scene.collection)
        o.location=((col-(count-1)*.5)*231,(2-row)*285,(4-row)*40)
        o.rotation_euler.z=radians(19)
        scale=149/max(o.dimensions)
        o.scale=(scale,scale,scale)
        plinth=Shape('Pedestal')
        plinth.rings([(-22,107,91),(-9,107,91),(-6,104,88),(0,101,85)],
                     ['3B7773','81B9A7','EBD2A2','FFF2D5'],48)
        plinth.object(bpy.context.scene.collection).location=o.location
    base=Shape('Backdrop')
    base.box((0,0,-43),(5000,5000,20),'417875')
    base.object(bpy.context.scene.collection)
    studio((0,0,141),1670,(0,-1,.65),(1960,1260),18)
    render(ROOT/'Docs/Gallery/CatalogStudio.png')

def main():
    assert bpy.app.background, 'Run in an isolated background Blender instance'
    reset()
    models=[]
    for row,(group,builders) in enumerate(SETS):
        for i,build in enumerate(builders):
            model=build()
            prepare(group,model,i,row,len(builders))
            models.append(model)
    assert len(models)==34
    save('Catalog')
    if '--meshes-only' in sys.argv: return
    for model in models:
        icon(model)
    sheet(models)
    print('Exported',len(models),'original catalog models and their icons')

if __name__=='__main__': main()
