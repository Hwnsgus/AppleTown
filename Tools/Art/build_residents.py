import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import residents as R

def build():
    reset()
    options=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    options = [o for o in options if not o.startswith('--')]
    full = not options
    cast = [('Pip',R.player),('Miso',R.cat),('Nari',R.rabbit),('Toto',R.robot),('Bomi',R.bee),('Lumi',R.butterfly)]
    if options: cast=[(n,f) for n,f in cast if n in options]
    for i,(name,func) in enumerate(cast):
        ch=R.Character(name)
        func(ch)
        offset=((i-(len(cast)-1)*.5)*202,0,0)
        ch.make(offset,full)
    if full: save('Residents')
    floor=Shape('Paper')
    floor.box((0,0,-8),(5400,5400,15),'e5ddbc')
    floor.object(bpy.context.scene.collection)
    n=len(cast)
    studio((0,0,98),max(222,n*207),(0.012,-1,.19),(max(478,n*346),464),24)
    render(ROOT/'Docs/Gallery'/('Residents.png' if full else 'Look.png'))

build()
