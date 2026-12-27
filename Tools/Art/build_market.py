"""Export craft materials, handmade furniture and the stall. Run with Blender in background mode."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import market

# Icon framing: centre height, span and camera offset.
VIEW={'Branch':(-3,74,(.2,-1,.8)),'Stone':(-2,50,(.2,-1,.42)),'Flower':(5,58,(.1,-1,.22)),'Shell':(0,48,(.12,-1,.28)),
      'Plank':(-6,66,(.45,-1,.7)),'Cloth':(-2,58,(.35,-1,.55)),
      'Workbench':(52,214,(.45,-1,.55)),'Table':(48,126,(.3,-1,.5)),'Planter':(38,128,(.4,-1,.55)),
      'Shelf':(72,218,(.45,-1,.36)),'Campfire':(30,116,(.3,-1,.5)),'Stool':(24,92,(.3,-1,.52))}
reset()
for i,make in enumerate(market.MATERIALS):
    export(make(),'Object/Collectible',((i-2.5)*80,-220,12))
for i,make in enumerate(market.FURNITURE):
    export(make(),'Object/Furniture',((i-2.5)*215,0,0))
export(market.stall(),'Object/Building',(0,330,0))
save('Market')
for make in market.MATERIALS+market.FURNITURE:
    if '--workbench-only' in sys.argv and make!=market.workbench: continue
    model=make()
    name=model.name[3:]
    z,span,offset=VIEW[name]
    reset()
    model.object(bpy.context.scene.collection)
    studio((0,0,z),span,offset,(256,256),16,True)
    render(OUT/'Icons'/('T_'+name+'.png'))
