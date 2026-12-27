import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import houses

reset()
placements=[(-610,0,0),(0,0,0),(610,0,0),(674,-288,0),(-763,-248,0),(-469,-246,0),(-295,-220,0),(312,-225,0)]
for i, obj in enumerate(houses.build()):
    export(obj,'Object/Building' if i<3 else 'Object/Furniture',placements[i])
save('Buildings')
floor=Shape('lawn')
floor.box((0,0,-8),(8500,8500,15),'c5cf83')
floor.object(bpy.context.scene.collection)
studio((0,0,197),1910,(.17,-1,.27),(1800,680),16)
render(ROOT/'Docs/Gallery/Buildings.png')
