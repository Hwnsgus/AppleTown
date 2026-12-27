import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import collectibles

for shape in collectibles.build(icons=True):
    reset()
    rod = shape.name=='SM_Rod'
    apple = shape.name=='SM_Apple'
    obj=shape.object(bpy.context.scene.collection)
    if rod:
        # A light line and float keep the long tool readable at 50 pixels.
        obj.rotation_euler=Euler((.05,.68,.74))
    offset=(.13,-1,.25 if apple else .14)
    center=obj.rotation_euler.to_quaternion()@Vector((0 if rod or apple else 4,0,51 if rod else 3 if apple else 1))
    studio(center,157 if rod else 48 if apple else 46,offset,(256,256),12,True)
    render(OUT/'Icons'/('T_'+shape.name[3:]+'.png'))
