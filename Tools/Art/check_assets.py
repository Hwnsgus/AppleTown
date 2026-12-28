"""Read-only validation for the generated files. Run in a separate background Blender instance."""
from pathlib import Path
import bpy
import json
import wave

root=Path(__file__).resolve().parents[2]
art=root/'ArtSource'
content=root/'Content/SubProject'

def check():
    assert bpy.app.background,'Run in a new background process'
    meshes=0
    for filename in sorted(art.glob('*.blend')):
        bpy.ops.wm.open_mainfile(filepath=str(filename),load_ui=True,use_scripts=False)
        scene=bpy.context.scene
        scene.view_layers[0].update()
        models=[o for o in scene.objects if o.type=='MESH']
        assert models and not bpy.data.libraries
        view=next(a.spaces.active for a in bpy.context.screen.areas if a.type=='VIEW_3D')
        print('Checking',filename.name,'models',len(models),'distance',view.region_3d.view_distance,
              'clip',view.clip_start,view.clip_end,'paint',view.shading.color_type)
        assert view.clip_end>view.region_3d.view_distance*2,filename
        if filename.stem=='OrchardVillage':
            entries=json.loads((art/'Layout/Orchard.json').read_text(encoding='utf8'))
            assert scene.camera and len(models)>=len(entries)
            assert len([i for i in entries if 'address' in i])==7
            assert not {'SM_Fence','SM_Lamp','SM_Lanes','SM_Sign','SM_Post','SM_Bench'}.intersection(i['name'] for i in entries)
            continue
        manifest=json.loads(filename.with_suffix('.json').read_text(encoding='utf8'))
        assert len(models)==len(manifest)
        for o in models:
            mesh=o.data
            spec=manifest[o.name]
            assert mesh.color_attributes.get('Paint') and mesh.uv_layers.active,o.name
            mesh.calc_loop_triangles()
            assert len(mesh.loop_triangles)==spec['triangles'],o.name
            assert min(o.dimensions)>0 or o.name in ('SM_RoomStudio','SM_SeaBackdrop'),o.name
            assert (content/spec['folder']/(o.name+'.uasset')).exists(),o.name
            if filename.stem=='Catalog':
                width,depth=spec['tiles']
                assert all(abs(v.co.x)<=width*50+.01 and abs(v.co.y)<=depth*50+.01 for v in mesh.vertices),o.name
                assert abs(min(v.co.z for v in mesh.vertices))<.1,o.name
                icon=art/'Icons'/('T_'+o.name[3:]+'.png')
                texture=bpy.data.images.load(str(icon))
                assert tuple(texture.size)==(256,256) and texture.channels==4,o.name
                alpha=texture.pixels[3::4]
                assert max(alpha)>.95 and max(alpha[:256]+alpha[-256:]+alpha[::256]+alpha[255::256])<.01,o.name
                bpy.data.images.remove(texture)
            if filename.stem=='Furniture':
                width,depth=(100,200) if o.name=='SM_Bed' else (200,100)
                assert all(abs(v.co.x)<=width/2 and abs(v.co.y)<=depth/2 for v in mesh.vertices),o.name
                assert abs(min(v.co.z for v in mesh.vertices))<.1,o.name
            meshes+=1
    catalog=json.loads((art/'Catalog.json').read_text(encoding='utf8'))
    museum=[n for n in json.loads((art/'Museum.json').read_text(encoding='utf8')) if (art/'Icons'/('T_'+n[3:]+'.png')).exists()]
    assert len(catalog)==34 and len(museum)==17
    counts=[]
    for folder,ext,dest,count in [('Audio','wav','Core/Audio',17),('Icons','png','Player/UI/Icons',49+len(catalog)+len(museum))]:
        files=list((art/folder).glob('*.'+ext))
        assert len(files)>=count,folder
        counts.append(len(files))
        for path in files:
            assert (content/dest/(path.stem+'.uasset')).exists(),path
            if ext=='wav':
                with wave.open(str(path),'rb') as fx:
                    assert fx.getframerate()==44100 and fx.getnchannels()==1 and fx.getsampwidth()==2
                    assert fx.getnframes()>0
    print('Verified',meshes,'mesh assets,',counts[0],'sounds and',counts[1],'icons')

check()
