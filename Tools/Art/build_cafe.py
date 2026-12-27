"""Export the cafe and its drinks, and render their icons. Run with Blender in background mode."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import cafe

reset()
for i,make in enumerate(cafe.DRINKS): export(make(),'Business/Cafe',((i-3)*40,-260,0))
export(cafe.cafe(),'Object/Building',(0,60,0))
save('Cafe')
for make in cafe.DRINKS+cafe.PARTS:
    model=make()
    reset()
    model.object(bpy.context.scene.collection)
    tall=max(v[2] for v in model.vertices)
    wide=max(abs(v[0]) for v in model.vertices)*2
    studio((0,0,tall*.5),max(tall*1.22,wide*1.16,29),(.2,-1,.62),(256,256),16,True)
    render(OUT/'Icons'/('T_'+model.name[3:]+'.png'))
reset()
cafe.cafe().object(bpy.context.scene.collection)
studio((0,0,150),640,(.18,-1,.46),(1100,800),16)
render(Path(sys.argv[-1]))
