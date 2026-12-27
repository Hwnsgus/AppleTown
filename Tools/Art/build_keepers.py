"""Build the facility keepers. New files only: Keepers.blend, Keepers.json and SM_<Name>_<Part>.fbx.
Usage: blender --background --factory-startup --python-exit-code 1 --python build_keepers.py -- [--look DIR] [Names]"""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import keepers as K

def store(filename,distance,angle,focus):
    """meshkit.save keeps a closed list of view presets, so new sets store their own."""
    bpy.context.view_layer.update()
    for a in bpy.context.screen.areas if bpy.context.screen else []:
        if a.type!='VIEW_3D': continue
        s=a.spaces.active
        s.shading.type='SOLID'; s.shading.color_type='VERTEX'
        s.shading.show_cavity=True; s.shading.cavity_type='BOTH'
        s.overlay.show_overlays=False
        s.clip_start=.5; s.clip_end=36000
        s.region_3d.view_distance=distance
        s.region_3d.view_rotation=Euler((radians(angle),0,0)).to_quaternion()
        s.region_3d.view_location=(0,0,focus)
    bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/(filename+'.blend')),compress=True)
    (OUT/(filename+'.json')).write_text(json.dumps(MANIFEST,indent=2),encoding='utf8')

def main():
    args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    look=Path(args[args.index('--look')+1]) if '--look' in args else None
    names=[a for a in args if a in dict(K.CAST)]
    cast=[c for c in K.CAST if not names or c[0] in names]
    reset()
    made={}
    for i,(name,func) in enumerate(cast):
        ch=K.Character(name)
        func(ch)
        made[name]=ch.make(((i-(len(cast)-1)*.5)*180,0,0),look is None)
    if look is None: store('Keepers',900,77,95)
    bpy.context.view_layer.update()
    for objects in made.values():
        pts=[o.matrix_world@v.co for o in objects for v in o.data.vertices]
        print('SIZE',objects[0].name,[(round(min(p[i] for p in pts)-0,1),round(max(p[i] for p in pts),1)) for i in range(3)])
    floor=Shape('Paper')
    floor.box((0,0,-8),(5400,5400,15),'e5ddbc')
    floor.object(bpy.context.scene.collection)
    n=len(cast)
    gallery=look or ROOT/'Docs/Gallery'
    span=max(215,n*186)
    size=(max(560,n*440),520)
    cam=studio((0,0,96),span,(.012,-1,.19),size,24 if look else 48)
    tag='_'.join(names) or 'Keepers'
    render(gallery/(tag+'.png'))
    # Same light from behind: turn every character about its own feet.
    if look or not names:
        for i,objects in enumerate(made.values()):
            c=Vector(((i-(n-1)*.5)*180,0,0))
            for o in objects:
                o.matrix_world=Matrix.Translation(c)@Matrix.Rotation(radians(152),4,'Z')@Matrix.Translation(-c)@o.matrix_world
        render(gallery/(tag+'Back.png'))

main()
