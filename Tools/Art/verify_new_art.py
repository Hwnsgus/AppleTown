"""Read-only check of the exported FBXs of one manifest: blender --background ... --python verify_new_art.py -- Keepers"""
import bpy,json,sys
from pathlib import Path
root=Path(__file__).resolve().parents[2]
for group in sys.argv[sys.argv.index('--')+1:]:
    spec=json.loads((root/'ArtSource'/(group+'.json')).read_text(encoding='utf8'))
    bpy.ops.wm.open_mainfile(filepath=str(root/'ArtSource'/(group+'.blend')))
    src={o.name:[[f(v.co[i] for v in o.data.vertices) for f in (min,max)] for i in range(3)] for o in bpy.data.objects if o.type=='MESH'}
    assert set(src)==set(spec)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    total=0
    for name,info in spec.items():
        before=set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=str(root/'Intermediate/Orchard/Meshes'/(name+'.fbx')))
        o,=set(bpy.data.objects)-before
        bpy.context.view_layer.update()
        o.data.calc_loop_triangles()
        assert len(o.data.loop_triangles)==info['triangles'],name
        assert o.data.color_attributes,name
        size=sorted(o.dimensions); want=sorted(b-a for a,b in src[name])
        k=size[2]/want[2]
        assert all(abs(s/k-w)<.05 for s,w in zip(size,want)),(name,size,want)
        total+=info['triangles']
        print('OK',name,info['folder'],info['pivot'],'tris',info['triangles'],'unit',round(k,4))
    print('Verified',group,len(spec),'meshes',total,'triangles')
