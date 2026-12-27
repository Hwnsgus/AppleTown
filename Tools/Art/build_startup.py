"""Export the shop counter and the bread, and render the bread icons. Run with Blender in background mode."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import startup

reset()
for i,make in enumerate(startup.BREAD): export(make(),'Business/Startup',((i-2.5)*52,-160,0))
export(startup.counter(),'Object/Building',(0,60,0))
save('Startup')
for make in startup.BREAD:
    model=make()
    reset()
    model.object(bpy.context.scene.collection)
    tall=max(v[2] for v in model.vertices)
    wide=max(abs(v[0]) for v in model.vertices)*2
    studio((0,0,tall*.45),max(tall*1.5,wide*1.16,29),(.25,-1,.8),(256,256),16,True)
    render(OUT/'Icons'/('T_'+model.name[3:]+'.png'))
reset()
startup.counter().object(bpy.context.scene.collection)
studio((0,0,56),330,(.18,-1,.5),(900,600),16)
render(Path(sys.argv[-1]))
