"""Museum layout check: footprints inside the room, no overlaps, and every door, stand front and desk reachable on foot."""
import json,sys
from pathlib import Path
from collections import deque
R=Path(__file__).resolve().parents[2]/'ArtSource'
d=json.loads((Path(sys.argv[1]) if len(sys.argv)>1 else R/'Layout'/'MuseumHalls.json').read_text(encoding='utf8'))['rooms']
known={k[3:] for f in ('Items','Market','Museum','Fruits','Fish','Fossils') for k in json.loads((R/(f+'.json')).read_text(encoding='utf8'))}
BODY=36; G=10
for name,r in d.items():
    hx,hy=[c*50 for c in r['cells'][::-1]]; b=r['blocks']
    for i,p in enumerate(b):
        assert abs(p['center'][0])+p['half'][0]<=hx and abs(p['center'][1])+p['half'][1]<=hy,(name,p['name'],'outside')
        for q in b[:i]: assert any(abs(p['center'][k]-q['center'][k])>=p['half'][k]+q['half'][k] for k in (0,1)),(name,p['name'],q['name'])
    free=lambda x,y:abs(x)<=hx-BODY and abs(y)<=hy-BODY and all(max(abs(x-p['center'][0])-p['half'][0],0)**2+max(abs(y-p['center'][1])-p['half'][1],0)**2>=BODY**2 for p in b)
    from math import cos,sin,radians
    inside=[(c['to'],c['center'][0]+60*cos(radians(c['inward_yaw'])),c['center'][1]+60*sin(radians(c['inward_yaw']))) for c in r['doors']]
    snap=lambda v:round(v/G)*G
    start=(snap(inside[0][1]),snap(inside[0][2])); assert free(*start),(name,'door blocked'); seen={start}; todo=deque([start])
    while todo:
        x,y=todo.popleft()
        for n in ((x+G,y),(x-G,y),(x,y+G),(x,y-G)):
            if n not in seen and free(*n): seen.add(n); todo.append(n)
    near=lambda x,y,m:any((x-a)**2+(y-c)**2<=m*m for a,c in seen)
    for to,x,y in inside: assert near(x,y,12),(name,to,'unreachable')
    for s in r['stands']:
        assert near(s['top'][0]-85,s['top'][1],15),(name,s['order'],'front unreachable'); assert s.get('item','Apple') in known,s
    if 'visitor' in r: assert near(*r['visitor']['xy'],12)
    if 'centerpiece' in r: assert r['centerpiece']['mesh'][3:] in known
    pts=[(p['center'][0],p['center'][1]) for p in b]
    print('OK',name,'blocks',len(b),'stands',len(r['stands']),'items',sum('item' in s for s in r['stands']),'doors',[c['to'] for c in r['doors']],'walkable',round(len(seen)*G*G/(4*hx*hy)*100),'%')
