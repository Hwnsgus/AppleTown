import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import garden
import collectibles

reset()
layout=[(-313,0,0),(0,0,0),(312,0,0),(-360,-94,0),(-270,-105,0),(310,-91,0),(26,-100,0),(162,-90,0)]
for i, obj in enumerate(garden.build()):
    export(obj,'Object/Garden',layout[i])
save('Garden')
for x,y,z in [(-73,-118,190),(14,-138,218),(92,-103,179)]:
    apple=collectibles.apple()
    o=apple.object(bpy.context.scene.collection)
    o.location=(x-313,y,z)
floor=Shape('lawn')
floor.box((0,0,-8),(5600,5600,15),'b1ce72')
floor.object(bpy.context.scene.collection)
studio((0,0,183),960,(.12,-1,.34),(1440,680),12)
render(ROOT/'Docs/Gallery/Garden.png')
