"""Plain Python check of ArtSource/Layout/Civic.json: footprints, clearances and walkable routes."""
import json
from pathlib import Path
data=json.loads((Path(__file__).resolve().parents[2]/'ArtSource/Layout/Civic.json').read_text(encoding='utf8'))
R=36; S=10     # Capsule radius with a small margin, and the sampling step.
for name,room in data['rooms'].items():
    B=[(b['name'],*b['center'][:2],*b['half']) for b in room['blocks']]
    for n,x,y,hx,hy in B: assert abs(x)+hx<=305 and abs(y)+hy<=505,(name,n)
    for i,a in enumerate(B):
        for b in B[i+1:]: assert abs(a[1]-b[1])>=a[3]+b[3] or abs(a[2]-b[2])>=a[4]+b[4],(name,a,b)
    def free(x,y):
        if abs(x)>300-R or abs(y)>500-R: return False
        return all((max(abs(x-bx)-hx,0)**2+max(abs(y-by)-hy,0)**2)**.5>=R for _,bx,by,hx,hy in B)
    seen={(-26,0)}; todo=[(-26,0)]; assert free(-260,0)
    while todo:
        i,j=todo.pop()
        for q in ((i+1,j),(i-1,j),(i,j+1),(i,j-1)):
            if q not in seen and free(q[0]*S,q[1]*S): seen.add(q); todo.append(q)
    near=lambda x,y,d:any((i*S-x)**2+(j*S-y)**2<=d*d for i,j in seen)
    assert near(*room['visitor']['xy'],12),name
    kx,ky=room['keeper']['xy']; assert free(kx,ky),(name,'keeper')
    for s in room.get('stands',[]):
        assert near(s['top'][0]-36-R-6,s['top'][1],14),(name,s['item'])
    print('OK',name,len(B),'blocks, reachable cells',len(seen),'keeper reachable from floor',near(kx,ky,12))
