"""Museum hub with three passages and the fruit, fish and fossil halls.
Studio axes: +Y is the back wall, -Y faces the room camera, +X is screen right. One cell is 100 cm.
SM_RoomMuseumHub keeps the floor, desk and stands of SM_RoomMuseum. Halls are 24x24 cells inside."""
from civic import *
import civic
from garden import leafy

SIDE_DOOR=dict(at=45,w=150,h=196)       # Hub side walls, between the two rows of stands.
BACK_DOOR=dict(at=267,w=170,h=206)      # Hub back wall, right of the desk.
HALL_DOOR=dict(at=0,w=200,h=236)
R=1200
TALL=330
HALLS={}

# ---------------------------------------------------------------- emblems, all facing -Y
def apple_sign(b,p,r):
    x,y,z=p
    b.ball((x-r*.26,y,z-r*.06),(r*.5,r*.2,r*.56),'ec4b3f',n=20,k=12)
    b.ball((x+r*.26,y,z-r*.06),(r*.5,r*.2,r*.56),'ec4b3f',n=20,k=12)
    b.tube([(x,y,z+r*.36),(x+r*.05,y,z+r*.6),(x+r*.16,y,z+r*.76)],r*.055,'6b4028',8)
    b.leaf((x+r*.06,y-1,z+r*.55),(x+r*.52,y-2,z+r*.74),r*.17,'78b93e',.3,(0,-1,0))
    b.ball((x-r*.44,y-r*.19,z+r*.18),(r*.09,r*.03,r*.17),'ffd9c4',(0,-20,0),n=9,k=6)

def fish_sign(b,p,r):
    x,y,z=p
    b.ball((x-r*.1,y,z),(r*.62,r*.2,r*.36),'ffa057',n=22,k=12)
    for s in pair: b.pill((x+r*.42,y,z),(x+r*.78,y,z+s*r*.3),r*.13,'ff8443',r*.06)
    b.pill((x-r*.12,y,z+r*.3),(x+r*.14,y,z+r*.45),r*.1,'ff8443',r*.05)
    b.ball((x-r*.42,y-r*.17,z+r*.07),(r*.1,r*.05,r*.1),'fffbe6',n=12,k=7)
    b.ball((x-r*.44,y-r*.215,z+r*.07),(r*.06,r*.03,r*.065),ink,n=10,k=6)
    for i in range(3): b.hoop((x-r*.1+i*r*.17,y-r*.17+i*r*.02,z),(r*.1,r*.19),r*.02,'ffd9a0',(90,0,0),12,5)
    for i in range(3): b.ball((x-r*(.72+.08*i),y,z+r*(.3+.17*i)),r*(.07-.012*i),'dff8ff',n=10,k=6)

def bone_sign(b,p,r): spiral(b,p,r*.8,'f6cf8c','b9793f',5)
SIGN=dict(Fruit=apple_sign,Fish=fish_sign,Fossil=bone_sign)
HUE=dict(Fruit=('5f9a55','8fc56f'),Fish=('2f7f9d','62c0cf'),Fossil=('9a6b42','d9a866'),Museum=('34507d','5b82a8'))

def medal(b,p,r,theme):
    x,y,z=p; dark,_=HUE[theme]
    b.rod((x,y+5,z),(x,y-4,z),r,dark,36); b.hoop((x,y-4,z),(r*.95,r*.95),r*.07,gold,(90,0,0),36,7)
    if theme=='Museum': dial_free(b,(x,y-6,z),r*.7)
    else: SIGN[theme](b,(x,y-7,z),r*.78)

def dial_free(b,p,r):
    """A small temple for the way back to the hub."""
    x,y,z=p
    b.box((x,y,z-r*.62),(r*1.7,5,r*.2),milk,bevel=1)
    for i in range(4): b.box((x+(i-1.5)*r*.44,y,z-r*.12),(r*.2,5,r*.82),milk,bevel=1)
    b.box((x,y,z+r*.36),(r*1.7,5,r*.14),milk,bevel=1)
    gable(b,y,5,r*.95,z+r*.44,z+r*.95,milk)

def arrow_mat(b,x,y,theme):
    """One cell mat. The arrow points along +Y, out of the room."""
    dark,light=HUE[theme]
    b.box((x,y,.9),(98,98,1.8),gold,bevel=.6); b.box((x,y,1.3),(90,90,2),dark,bevel=.6)
    pts=[(0,34),(31,2),(13,2),(13,-32),(-13,-32),(-13,2),(-31,2)]
    b.mesh([(x+u,y+v,2.7) for u,v in pts],[(0,6,1),(5,4,3,2)],milk,False)

# ---------------------------------------------------------------- walls with openings
def passage(b,theme,at,w,h,wall):
    """A framed arch built in a local frame: opening centred on x=at of the plane y=wall, seen from -Y."""
    dark,light=HUE[theme]
    y=wall; deep=130
    b.box((at,y+deep*.5,-6),(w+6,deep,12),'8c7a63',bevel=2)
    b.box((at,y+deep*.5,.6),(w-34,deep,1.6),dark,bevel=.6)
    for s in pair:
        b.box((at+s*(w*.5-22),y+deep*.5,1.2),(4,deep,1.8),gold,bevel=.5)
        b.box((at+s*(w*.5+2),y+deep*.5,h*.5),(4,deep,h),mix(light,'fff4cf',.45),bevel=1)
        b.box((at+s*(w*.5+10),y+deep*.5+4,h*.5),(13,deep+8,h+10),'7a4a35',bevel=2)
    b.box((at,y+deep*.5+4,h+7),(w+42,deep+16,13),oak,bevel=4)
    b.box((at,y+deep+5,h*.5),(w+24,8,h+8),'7a4a35',bevel=2)
    arrow_mat(b,at,y-14-52,theme)
    q=.62; pts=[(0,34),(31,2),(13,2),(13,-32),(-13,-32),(-13,2),(-31,2)]
    b.mesh([(at+u*q*1.2,y+48+v*q*1.2,2.2) for u,v in pts],[(0,6,1),(5,4,3,2)],milk,False)
    # The far end glows in the colour of the next room.
    start=len(b.colors); arch(b,at,y+deep-2,0,w+4,h+2,4,light)
    for i in range(start,len(b.colors)): b.colors[i]=mix('fff4cf',light,min(1,abs(b.vertices[i][2]-h*.42)/h*1.5))

def surround(b,theme,at,w,h,wall):
    dark,light=HUE[theme]; y=wall
    r=w*.5
    for s in pair:
        b.box((at+s*(r+10),y-7,(h-r*.35)*.5),(22,24,h-r*.35),oak,bevel=4)
        b.box((at+s*(r+10),y-10,20),(32,32,40),dark,bevel=4)
        b.box((at+s*(r+10),y-9,h-r*.35),(32,30,13),rim,bevel=3)
    n=13; k=[]
    for i in range(n+1):
        a=pi*i/n; k.append((at+(r+10)*cos(a),y-7,h-r*.35+(r*.35+16)*sin(a)))
    b.tube(k,12,oak,10)
    b.tube([(x,y-19,z) for x,_,z in k],3.4,gold,8)

def spandrel(b,at,w,h,top,y,depth,c):
    """Fill between a segmental arch and the wall above it."""
    r=w*.5; n=16; pts=[(at-r+w*i/n,h-r*.35+(r*.35+6)*sqrt(max(0,1-((i-n/2)/(n/2))**2))) for i in range(n+1)]
    for (x0,z0),(x1,z1) in zip(pts,pts[1:]):
        vs=[(x,y+t*depth*.5,z) for t in pair for x,z in ((x0,z0),(x1,z1),(x1,top),(x0,top))]
        b.mesh(vs,[(0,1,2,3),(7,6,5,4),(0,4,5,1)],c,False)

def cut(a,b_,door):
    """Spans of [a,b_] left over beside a door."""
    if not door: return [(a,b_)]
    lo,hi=door['at']-door['w']*.5,door['at']+door['w']*.5
    return [(p,q) for p,q in ((a,lo),(hi,b_)) if q-p>2]

def wall_run(b,span,h,plaster,paint,trim,door=None,theme=None,posts=(),thick=26):
    """One tall wall in a local frame: the inner face is y=0 and the wall runs along x."""
    a,c=span
    for p,q in cut(a,c,door):
        m,l=(p+q)*.5,q-p
        b.box((m,13,h*.5-4),(l,thick,h+9),plaster,bevel=2)
        b.box((m,1,33),(l,6,66),paint,bevel=1.5)
        n=max(1,round(l/44))
        for i in range(n): b.box((p+(i+.5)*l/n,-3,32),(l/n-1.6,3.5,58),tint(paint,1.07 if i%3 else .99),bevel=1)
        b.box((m,-3,67),(l,10,9),rim,bevel=2); b.box((m,-3,7),(l,10,14),trim,bevel=2)
    if door:
        spandrel(b,door['at'],door['w'],door['h'],h,13,thick,plaster)
        surround(b,theme,door['at'],door['w'],door['h'],0); passage(b,theme,door['at'],door['w'],door['h'],14)
    m,l=(a+c)*.5,c-a
    b.box((m,4,h-12),(l,28,17),oak,bevel=3); b.box((m,11,h+3),(l+14,40,17),rim,bevel=5)
    for x in posts:
        b.box((x,0,h*.5),(24,26,h),oak,bevel=4); b.box((x,-6,h-30),(36,29,22),rim,bevel=3); b.box((x,-6,41),(37,29,82),trim,bevel=4)

def low_run(b,span,paint,trim):
    a,c=span; m,l=(a+c)*.5,c-a
    if l<4: return
    b.box((m,12,31),(l,24,71),paint,bevel=4); b.box((m,-3,6),(l,9,13),trim,bevel=2); b.box((m,10,67),(l,31,10),rim,bevel=3)
    n=max(1,round(l/44))
    for i in range(n): b.box((a+(i+.5)*l/n,-1,34),(4,4,56),tint(paint,.78),bevel=1)

def corner(b,x,y,h,trim):
    b.box((x,y,h*.5),(34,34,h+9),oak,bevel=4); b.box((x,y,h-24),(40,40,10),rim,bevel=3); b.box((x,y,38),(38,38,76),trim,bevel=4)

def shellroom(name,w,d,h,plaster,paint,trim,floor,tall,back=None,left=None,right=None,themes=(None,None,None),posts=(),sideposts=(),tile=50):
    """Floor and walls. `tall` is the y where the full height side walls start."""
    b=Shape(name); rng=random.Random(5)
    b.box((0,0,-28),(2*w+57,2*d+55,39),'643a31',bevel=12); b.box((0,0,-12),(2*w+64,2*d+60,17),oak,bevel=7)
    b.box((0,0,-5),(2*w,2*d,8),tint(floor(0,0,0,0),.72),bevel=2)
    nx,ny=int(2*w/tile),int(2*d/tile)
    for i in range(nx):
        for j in range(ny):
            x,y=-w+tile*(i+.5),-d+tile*(j+.5)
            b.box((x,y,-3.5),(tile-.8,tile-.8,7),tint(floor(x,y,i,j),rng.uniform(.97,1.03)),bevel=1)
    for s in pair:
        l=w-83; p=s*(w+83)*.5
        b.box((p,-d-11,-3),(l,22,18),rim,bevel=4); b.box((p,-d-20,-13),(l,8,15),oak,bevel=2)
    side=Shape('back'); wall_run(side,(-w-24,w+24),h,plaster,paint,trim,back,themes[0],posts); b.place(side,(0,d,0))
    # A side wall seen from inside: local x runs from the back to the front on the right, the reverse on the left.
    for s,door,theme in ((-1,left,themes[1]),(1,right,themes[2])):
        local=dict(door,at=-s*door['at']) if door else None
        side=Shape('side')
        wall_run(side,(-d,-tall) if s>0 else (tall,d),h,plaster,paint,trim,local,theme,[-s*p for p in sideposts])
        low_run(side,(-tall,d) if s>0 else (-d,tall),paint,trim)
        b.place(side,(s*w,0,0),(0,0,-90*s))
        corner(b,s*(w+9),d,h,trim); corner(b,s*(w+9),tall,h,trim)
        b.box((s*(w+10),-d,36),(36,37,84),trim,bevel=5); b.box((s*(w+10),-d,78),(40,41,13),rim,bevel=4)
        if door:     # A hanging sign turned towards the camera.
            at=door['at']; z=door['h']+30
            b.rod((s*w,at,z+34),(s*(w-62),at,z+34),3,ink,9); b.ball((s*(w-64),at,z+34),5,gold,n=10,k=6)
            for t in (18,50): b.rod((s*(w-t),at,z+34),(s*(w-t),at,z+20),1.2,gold,6)
            medal(b,(s*(w-34),at,z-6),30,theme)
    if back: medal(b,(back['at'],d-14,back['h']+34),34,themes[0])
    return b

# ---------------------------------------------------------------- hub
def hub():
    r='SM_RoomMuseumHub'
    tiles=['e6d5b2','f6ecd4']
    b=shellroom(r,W,D,H,'fbf0d8','5b82a8','34507d',lambda x,y,i,j:tiles[(i+j)%2],-62,
        BACK_DOOR,SIDE_DOOR,SIDE_DOOR,('Fossil','Fruit','Fish'),(-375,-160,160,375))
    outlook(b,-438,D-2,97,92,H-138,'34507d'); outlook(b,438,D-2,97,92,H-138,'34507d')
    # Everything on the floor and over the desk is taken unchanged from the existing room.
    keep=civic.base_room; rods=civic.LAYOUT.pop('SM_RoomMuseum',None)
    try:
        civic.base_room=lambda *a,**k:Shape('empty'); old=civic.museum_room()
    finally: civic.base_room=keep
    info=civic.LAYOUT.pop('SM_RoomMuseum')
    if rods: civic.LAYOUT['SM_RoomMuseum']=rods
    # Leave out the leaf relief: it hung where the fossil passage opens.
    drop={i for i,v in enumerate(old.vertices) if v[1]>D-24 and 168<v[0]<366 and v[2]>90}
    faces=[(k,f) for k,f in enumerate(old.faces) if not drop.intersection(f)]
    used=sorted({i for _,f in faces for i in f}); m={i:n for n,i in enumerate(used)}
    rest=Shape('rest'); rest.vertices=[old.vertices[i] for i in used]; rest.colors=[old.colors[i] for i in used]
    rest.faces=[tuple(m[i] for i in f) for _,f in faces]; rest.flats={n for n,(k,_) in enumerate(faces) if k in old.flats}
    b.place(rest)
    info['doors']=[dict(to='Fruit',x=-W,y=SIDE_DOOR['at'],width=SIDE_DOOR['w'],height=SIDE_DOOR['h'],yaw=90),
        dict(to='Fish',x=W,y=SIDE_DOOR['at'],width=SIDE_DOOR['w'],height=SIDE_DOOR['h'],yaw=-90),
        dict(to='Fossil',x=BACK_DOOR['at'],y=D,width=BACK_DOOR['w'],height=BACK_DOOR['h'],yaw=180)]
    HALLS[r]=dict(info,cells=[10,6])
    return b

# ---------------------------------------------------------------- halls
def stand(b,room,i,x,y,c,theme):
    dark,_=HUE[theme]
    if theme=='Fish':     # A shallow basin with painted water and pebbles.
        b.rings([(0,38,38),(6,42,42),(12,30,30),(46,28,28),(56,41,41),(70,45,45),(76,44,44),(76,38,38),(71,37,37)],
            [tint(dark,.8),dark,dark,'e9f3ec','fbf6e4','fbf6e4',gold,'fbf6e4','5cc3d6'],28,(x,y,0))
        for k in range(7):
            a=k*2.4; b.ball((x+27*cos(a),y+27*sin(a),72),(5,4,2.4),('e8d3a8','c9b7a0','f3e6c4')[k%3],n=8,k=5)
        for k in range(3): b.hoop((x+(k-1)*9,y-6+k*7,71.6),(7+2*k,5+k),.7,'a9ebf0',n=16,k=5)
        b.box((x,y-43,64),(30,3,9),gold,bevel=1); top=72
    elif theme=='Fossil': # A stone block with a sand tray.
        b.box((x,y,5),(92,84,10),'7d6650',bevel=3); b.box((x,y,36),(76,68,56),'d8bd92',bevel=6)
        for z in (24,38,51): b.box((x,y,z),(78,70,3),('b98d5f','c79c6b','a97c52')[z%3],bevel=1)
        b.box((x,y,68),(88,80,10),oak,bevel=3); b.box((x,y,73),(76,68,4),'f0d9a6',bevel=1.5)
        for k in range(6): a=k*2.1; b.ball((x+30*cos(a),y+25*sin(a),74.5),(4,3,2),'dcbb80',n=8,k=5)
        b.box((x,y-41,68),(30,3,7),gold,bevel=1); top=75
    else:                 # A greengrocer crate on a painted barrel stand.
        b.rings([(0,33,33),(4,36,36),(30,39,39),(56,36,36),(62,33,33)],[tint(dark,.8),dark,tint(dark,1.12),dark,dark],24,(x,y,0))
        for z in (12,48): b.hoop((x,y,z),(37.6,37.6),2,gold,n=28,k=6)
        b.box((x,y,65),(88,76,6),rim,bevel=2)
        for s in pair:
            b.box((x,y+s*36,73),(88,5,15),'e0a463',bevel=1.5); b.box((x+s*42,y,73),(5,76,15),'cf8f50',bevel=1.5)
        b.box((x,y,70),(78,66,5),'a8cf72',bevel=1)
        for k in range(9): a=k*2.4; b.leaf((x+18*cos(a),y+15*sin(a),73),(x+36*cos(a),y+30*sin(a),75),6,('8fc05c','74ad4d')[k%2],.2)
        b.box((x,y-40,73),(30,3,9),gold,bevel=1); top=74
    b.ball((x,y-45,30),(9,2,9),c,n=16,k=8)
    LAY[room]['blocks'].append(dict(name='Stand%02d'%i,x=x,y=y,width=92,depth=92,height=top))
    LAY[room]['stands'].append(dict(order=i,x=x,y=y,z=top,clear=[60,52],**({'item':ITEMS[theme][i]} if i in ITEMS[theme] else {})))
LAY=HALLS
ITEMS=dict(Fruit={1:'Pear',2:'Peach',3:'Apple',4:'Orange',5:'Cherry',6:'Persimmon'},Fish={3:'Minnow',4:'Carp',2:'Koi',1:'Trout',5:'Salmon',6:'Bass',7:'Mandarin',8:'Pike',9:'Bluegill',10:'Goldfish',11:'Guppy',12:'Loach',13:'Catfish',14:'Eel',15:'Clown',16:'Angel',17:'Tang',18:'Puffer',19:'Bream',20:'Flounder'},Fossil=dict(zip((3,4,2,5,1,6,8,9,7,10,11,12,13,14,15,16),('FossilAmmonite','FossilTrilobite','FossilFish','FossilLeaf','FossilTooth','FossilFootprint','FossilEgg','FossilAmber','FossilSkullRex','FossilSkullBaryonyx','FossilSkullRaptor','FossilSkullTricera','FossilSkullPachy','FossilSkullPara','FossilSkullAnkylo','FossilSkullBrachio'))))

ROW=[(x,650) for x in (-750,-450,-150,150,450,750)]+[(x,-650) for x in (-750,-450,450,750)]
def hall(theme,plaster,paint,trim,floor,extra,left=None,right=None,posts=(-1010,-600,600,1010)):
    r='SM_Room'+theme; HALLS[r]=dict(cells=[24,24],blocks=[],stands=[])
    b=shellroom(r,R,R,TALL,plaster,paint,trim,floor,-160,None,left,right,(None,'Museum','Museum'),posts,(960,520))
    colors=['d8574c','4fa6c9','ef8a4e','7d9a58','e98aa8','eac07a']
    for i,(x,y) in enumerate(ROW+extra): stand(b,r,i+1,x,y,colors[i%6],theme)
    return b
def solid(r,name,x,y,w,d,h): HALLS[r]['blocks'].append(dict(name=name,x=x,y=y,width=w,depth=d,height=h))
def on_right(fn,b,w=R):
    """Decorate a side wall: fn draws on a wall facing -Y and gets copied to the given side."""
    for s in pair:
        t=Shape('wall'); fn(t,s); b.place(t,(s*w,0,0),(0,0,-90*s))

def big_window(b,x,z,w,h):
    outlook(b,x,R-2,z,w,h,'5f9a55')
    for t in (-.25,.25): b.box((x+w*t,R-20,z+h*.42),(4,4,h*.8),cream,bevel=1)

def fruit_hall():
    r='SM_RoomFruit'
    def floor(x,y,i,j):
        q=sqrt(x*x+y*y)
        if abs(y)<100 and x>0 or 330<q<450: return ('eec79a','f6d9ae')[(i+j)%2]
        return ('a9cf80','b7d98c')[(i+j)%2] if (i//2+j//2)%2 else ('b1d487','bfde95')[(i+j)%2]
    b=hall('Fruit','fff3d4','7fb56a','4f8a4b',floor,[(-850,-150),(-850,150)],right=HALL_DOOR)
    for x in (-805,-300,0,300,805): big_window(b,x,96,250,190)
    # Vines and fruit run along the cornice.
    for k in range(64):
        x=-1160+k*36.8; z=306-10*abs(sin(k*.7)); c=('6cb765','4f9d58','8cc765')[k%3]
        b.leaf((x,R-26,z),(x+20*cos(k*1.7),R-32,z-26-8*sin(k)),11,c,.25,(0,-1,0))
        if k%5==2: b.ball((x+6,R-34,z-26),(10,10,11),('ec4b3f','ffb23e','f58aa3')[k//5%3],n=12,k=8)
    # Flower beds under the windows; the middle stays open in front of the stands.
    for x in (-805,-300,300,805):
        w=300; y=R-44
        b.box((x,y,17),(w,62,34),'b9713f',bevel=5); b.box((x,y,34),(w+10,70,7),rim,bevel=3); b.box((x,y,36),(w-14,48,6),'6b4634',bevel=1)
        for k in range(9):
            u=x-w*.5+24+k*(w-48)/8; g=20+4*sin(k*2.3)
            b.ball((u,y,48+g*.4),(20,20,g),('5da765','74b85f','4c935a')[k%3],n=12,k=8)
            b.ball((u+7,y-18,54+g*.4),6.5,('ec4b3f','ffcf4a','f58aa3')[(k+int(x))%3],n=10,k=7)
        solid(r,'Bed',x,y,w+10,70,80)
    # The great apple tree on a round bench.
    t=leafy('t',['4a8b3b','5fa341','7cbb49','a0d05a','c4e177'])
    b.rings([(0,210,210),(20,214,214),(26,205,205),(26,160,160)],['a3673d','b9713f',rim,rim],48)
    for k in range(24): a=tau*k/24; b.box((188*cos(a),188*sin(a),42),(46,46,8),('cf8f50','e0a463')[k%2],(0,0,math.degrees(a)),2)
    for k in range(12): a=tau*(k+.5)/12; b.box((188*cos(a),188*sin(a),32),(30,9,16),oak,(0,0,math.degrees(a)),1.5)
    b.rings([(24,158,158),(34,156,156),(44,100,100),(46,20,20)],['7a5138','7fb65c','8fc56f','8fc56f'],40)
    b.place(t,(0,0,40),(0,0,20),(1.3,1.3,1.1))
    for k in range(14):
        a=k*2.4; v=(k*5)%7/7; q=164-26*v; z=40+168+104*v
        b.ball((q*cos(a),q*sin(a),z),(15,15,16),'ec4038',n=14,k=9); b.rod((q*cos(a),q*sin(a),z+14),(q*cos(a),q*sin(a),z+22),1.4,'6b4028',6)
    solid(r,'Tree',0,0,424,424,300)
    def side(w,s):
        for u in (740,):
            u*=-s
            w.box((u,-6,186),(330,8,206),'e0a463',bevel=3)
            for k in range(-3,4):
                w.box((u+k*48,-12,186),(6,5,196),milk,bevel=1); 
            for k in range(-2,3): w.box((u,-15,186+k*44),(322,5,6),milk,bevel=1)
            for k in range(26):
                a=u-150+(k*61)%300; z=96+(k*43)%180; w.leaf((a,-20,z),(a+18*cos(k),-27,z+20),12,('6cb765','4f9d58','8cc765')[k%3],.3,(0,-1,0))
                if k%4==0:
                    for g in range(6): w.ball((a+(g%3-1)*8,-26,z-8-(g//3)*9),6.5,('8d62b5','a77bd0')[g%2],n=9,k=6)
    on_right(side,b)
    for x,y in ((-1120,-1080),(1120,-1080),(-1120,-560),(1120,-560)):
        plant(b,x,y,130,'cf6a4a','5da765',1.3); solid(r,'Plant',x,y,60,60,130)
    HALLS[r].update(doors=[dict(to='Hub',x=R,y=0,width=200,height=236,yaw=-90)])
    return b

def seaweed(b,x,y,z,h,c,k):
    pts=[(x+7*sin(k+t*.9),y,z+h*t/7) for t in range(8)]
    b.tube(pts,[4,4,4,3.6,3.2,2.6,2,1],c,7)
    for t in range(1,7): s=1 if t%2 else -1; b.leaf(pts[t],(pts[t][0]+s*17,y-2,pts[t][2]+15),5,tint(c,1.15),.2,(0,-1,0))
def coral(b,x,y,z,s,c):
    for k in range(5):
        a=(k-2)*.42; m=(x+s*22*sin(a),y-2,z+s*30*cos(a)); e=(x+s*40*sin(a*1.15),y-3,z+s*(52+6*(k%2)))
        b.tube([(x,y,z),m,e],[s*6,s*5,s*3.6],c,8); b.ball(e,s*5,tint(c,1.25),n=9,k=6)
        b.tube([m,(m[0]+s*12*(1 if k%2 else -1),y-3,m[2]+s*15)],[s*4,s*3],c,7)
def tank(b,x,y,z,w,h,seed,big=True):
    """A painted aquarium window: depth gradient, light shafts, planting and bubbles. Fish are left to the exhibits."""
    rng=random.Random(seed)
    b.box((x,y+4,z+h*.5),(w+40,22,h+40),'24506a',bevel=8); b.box((x,y-6,z+h*.5),(w+18,12,h+18),gold,bevel=4)
    n=14
    for k in range(n):
        t=k/(n-1); b.box((x,y-12,z+h*(k+.5)/n),(w,3,h/n+.2),mix('125a86','8fe3e6',t**.8),bevel=0)
    for k in range(5 if big else 2):
        u=x+(-.4+.2*k)*w if big else x+(k-.5)*w*.4
        b.mesh([(u-14,y-14.2,z+h-1),(u+16,y-14.2,z+h-1),(u+62,y-14.2,z+h*.3),(u+8,y-14.2,z+h*.3)],[(3,2,1,0)],[mix('8fe3e6','ffffff',.55)]*2+['5fb9cd']*2,False)
    b.rings([(0,w*.49,9),(9,w*.49,9),(17,w*.46,7),(20,w*.3,4)],['e8cf9a','f3dfb0','f7e8c2','f7e8c2'],40,(x,y-15,z),power=.6)
    for k in range(int(w/42)):
        u=x-w*.46+rng.random()*w*.92; kind=k%4
        if kind==0: coral(b,u,y-17,z+12,rng.uniform(.8,1.25)*(1 if big else .7),('ff7f86','ffab5e','e47fc0')[k//4%3])
        elif kind in (1,3): seaweed(b,u,y-17,z+12,h*rng.uniform(.3,.55),('2f9d74','4dbb7f','1f8a86')[k%3],k)
        else: b.ball((u,y-17,z+18),(26,8,15),('8aa3ad','6f8b9b')[k//4%2],n=14,k=8)
    for k in range(int(w/38)):
        u=x-w*.46+rng.random()*w*.92; b.ball((u,y-16,z+h*rng.uniform(.4,.93)),rng.uniform(2.5,6),'dcfaff',n=9,k=6)

def fish_hall():
    r='SM_RoomFish'
    def floor(x,y,i,j):
        q=sqrt(x*x+y*y); wave=y+36*sin(x/130)
        if 300<q<380: return ('f7ecd0','efe0bd')[(i+j)%2]
        if abs(y)<100 and x<0: return ('d8efe6','c6e6e0')[(i+j)%2]
        return ('8ccbd4','7fc0cd','9ad5da','74b6c7')[int(wave//100)%4] if (i+j)%2 else ('93d0d8','86c6d1','a1dadd','7bbccb')[int(wave//100)%4]
    b=hall('Fish','d9eef0','3a86a3','1f5f7d',floor,[(850,-150),(850,150)]+[(x,-950) for x in (-750,-450,-150,150,450,750)]+[(-850,-350),(-850,350)],left=HALL_DOOR)
    tank(b,0,R-6,98,1050,190,3); 
    for s in pair: tank(b,s*805,R-6,108,270,170,5+s)
    for x in (-300,0,300): b.box((x,R-22,193),(12,10,204),gold,bevel=3)
    # Centre pond with a lily and stepping rim. Water is painted, so the code may add ripples.
    b.rings([(0,250,250),(8,256,256),(40,248,248),(48,236,236),(48,212,212),(30,208,208)],['8fa6ab','a9bfc0','c9d8d2','eef3e6','eef3e6','9ec3c8'],56)
    for k in range(28): a=tau*k/28; b.ball((231*cos(a),231*sin(a),46),(25,17,12),('d9e2da','b9c9c8','c9d5cc')[k%3],(0,0,math.degrees(a)+90),n=12,k=7,power=.8)
    rows=[(0,208),(.4,165),(.8,110),(1.1,50),(1.2,4)]
    b.rings([(34+z,q,q) for z,q in rows],['7fdbe0','5cc7d8','3fb0cd','2f9ac0','2a90b8'],48)
    for k in range(6): a=k*2.4; q=60+k*20; b.hoop((q*cos(a),q*sin(a),35.7),(24,17),.9,'c3f3f3',n=22,k=5)
    for k,(q,a) in enumerate(((150,.6),(165,1.05),(140,3.5),(168,3.95),(150,5.3))):
        x,y=q*cos(a),q*sin(a); b.rings([(35,24,24),(37,26,26),(38,24,24)],['4c935a','6cb765','86c96f'],20,(x,y,0),detail=lambda u,t,j:(u.x*(.35 if abs(t-.0)<.2 else 1),u.y,u.z))
        if k%2==0:
            for p in range(8): t=tau*p/8; b.leaf((x,y,39),(x+15*cos(t),y+15*sin(t),50),6,('ffd3e0','f58aa3')[p%2],.2)
            b.ball((x,y,44),4.5,gold,n=10,k=6)
    b.ball((-30,20,42),(46,34,26),'93a7ab',n=18,k=10); b.ball((12,34,40),(30,26,18),'a9babb',n=16,k=9)
    coral(b,-46,14,60,.8,'ff9a7c')
    solid(r,'Pond',0,0,512,512,56)
    def side(w,s):
        for u in (340,740):
            u*=-s; w.rod((u,2,190),(u,-10,190),88,'24506a',44); w.hoop((u,-10,190),(83,83),7,gold,(90,0,0),44,9)
            start=len(w.colors); w.rod((u,-10,190),(u,-13,190),79,'ffffff',44)
            for i in range(start,len(w.colors)): w.colors[i]=mix('1a668f','8fe3e6',(w.vertices[i][2]-111)/158)
            w.rings([(0,60,7),(10,66,7),(18,40,5)],['e8cf9a','f3dfb0','f7e8c2'],24,(u,-15,122))
            for k in range(3): seaweed(w,u-36+k*34,-17,134,50+14*(k%2),('2f9d74','4dbb7f','1f8a86')[k],k+u)
            for k in range(7): w.ball((u-50+k*17,-16,192+34*sin(k*1.9)),3+k%3,'dcfaff',n=8,k=5)
            for k in range(8): a=tau*k/8; w.ball((u+85*cos(a),-17,190+85*sin(a)),5,'ffe9a8',n=9,k=6)
    on_right(side,b)
    for x,y in ((-1110,-1080),(1110,-1080),(-1110,-560),(1110,-560)):     # Rope coils on bollards.
        b.rings([(0,30,30),(8,32,32),(14,20,20),(70,18,18),(78,28,28),(88,28,28),(92,20,20)],['1f5f7d','2f7f9d','fbf6e4','fbf6e4','2f7f9d','2f7f9d',gold],24,(x,y,0))
        for k in range(4): b.hoop((x,y,24+k*8),(23,23),4.4,('e0b878','cf9f5e')[k%2],n=24,k=7)
        solid(r,'Bollard',x,y,64,64,92)
    HALLS[r].update(doors=[dict(to='Hub',x=-R,y=0,width=200,height=236,yaw=90)])
    return b

def footprint(b,x,y,turn,s,c):
    q=rot((0,0,turn))
    for a in (-28,0,28):
        d=q@Vector((sin(radians(a)),cos(radians(a)),0)); b.pill(Vector((x,y,.7))+d*8*s,Vector((x,y,.7))+d*30*s,6*s,c,n=8,k=5)
def arrow_front(b):
    m=Shape('mat'); arrow_mat(m,0,0,'Museum'); b.place(m,(0,-R+52,0),(0,0,180))

def fossil_hall():
    r='SM_RoomFossil'
    def floor(x,y,i,j):
        if abs(x)<100 and y<0: return ('c99b67','d5a974')[(i+j)%2]
        if abs(x)<600 and abs(y)<400: return ('b78b5e','bf9466')[(i+j)%2]
        return ('ead3a5','f0ddb5','e4c998')[(i*7+j*5)%3]
    b=hall('Fossil','f4e2bd','a9774a','6d4a35',floor,[(-1050,50),(1050,50)]+[(x,-950) for x in (-750,-450,450,750)]+[(-1050,350),(1050,350),(-1050,-250),(1050,-250)],posts=(-1010,1010))
    # Layers of earth across the back wall, with buried shapes.
    n=60; layers=[('8a5a3c',112,9,.8),('a9714a',150,12,1.3),('c78f5c',192,13,2.1),('dcae76',232,11,3.0),('8fae74',258,8,4.2)]
    w=1900; b.box((0,R-3,193),(w+46,12,216),oak,bevel=6); prev=[92]*(n+1); y=R-12
    for c,z,amp,ph in layers:
        top=[z+amp*sin(ph+i*.23)+amp*.4*sin(i*.61+ph) for i in range(n+1)]
        if c=='8fae74': top=[z+6*sin(i*.31) for i in range(n+1)]
        for i in range(n):
            x0,x1=-w/2+w*i/n,-w/2+w*(i+1)/n
            b.mesh([(x0,y,prev[i]),(x1,y,prev[i+1]),(x1,y,top[i+1]),(x0,y,top[i])],[(0,1,2,3)],[tint(c,.9)]*2+[tint(c,1.06)]*2,False)
        prev=top
    b.mesh([(-w/2,y+1,250),(w/2,y+1,250),(w/2,y+1,292),(-w/2,y+1,292)],[(0,1,2,3)],['cfeae0','cfeae0','a7dbe6','a7dbe6'],False)
    bone='fff3d8'
    spiral(b,(-690,y-2,168),44,'f6cf8c','b9793f',8); spiral(b,(560,y-2,136),32,'e8b98a','9c6a45',6)
    skull(b,(-250,y-6,168),1.1,bone)
    for k in range(9): x=60+k*24; g=30*sin(pi*(k+1)/10); b.tube([(x,y-2,150+g*.3),(x+4,y-4,150+g*.5+g),(x+14,y-3,150+g*.5+g*1.5)],[3,2.4,1.4],bone,7)
    b.tube([(40,y-3,150),(150,y-4,160),(290,y-3,148)],[4,6,3],bone,8)
    for k in range(3): bone_piece(b,(690+k*62,y-5,160+(k%2)*42),26,k*47+20,bone)
    for k in range(14): b.ball((-900+k*137,y-1,110+(k*53)%110),(12,4,8),('6d4a35','c0a07a')[k%2],n=10,k=6)
    for k in range(5):
        x=-820+k*400; b.rod((x,y-2,258),(x,y-2,282),6,'8b5a3a',8)
        for j in range(7): a=-1.35+j*.45; b.leaf((x,y-4,281),(x+30*sin(a),y-6,279+20*cos(a)),6,('5e9a5b','7db46a')[j%2],.25,(0,-1,0))
    # Dig platform. The long-necked skeleton is a separate mesh that stands on it.
    b.box((0,0,9),(960,460,18),'7d5a40',bevel=6); b.box((0,0,18),(980,480,8),rim,bevel=3); b.box((0,0,22),(940,440,6),'f0d9a6',bevel=2)
    for k in range(46): a=k*2.39996; q=sqrt((k+.5)/46); b.ball((440*q*cos(a),200*q*sin(a),24),(16+k%5*3,11+k%4*2,3),('e3c58c','f7e6bd','d8b67c')[k%3],n=9,k=5)
    for s in pair:
        for t in pair:
            b.rings([(18,14,14),(24,9,9),(84,7,7),(90,11,11),(97,6,6)],[gold,oak,oak,gold,gold],16,(s*470,t*222,0))
        for t in pair:
            b.tube([(s*(470-470*u/8*1),t*222,86-20*sin(pi*u/8)) for u in range(9)],3,'c65b56',8)
        b.tube([(s*470,-222+444*u/8,86-16*sin(pi*u/8)) for u in range(9)],3,'c65b56',8)
    for t in pair: b.rings([(18,14,14),(24,9,9),(84,7,7),(90,11,11),(97,6,6)],[gold,oak,oak,gold,gold],16,(0,t*222,0))
    solid(r,'DigPlatform',0,0,980,480,97)
    arrow_front(b)
    for k in range(6): footprint(b,(-34 if k%2 else 34),-1010+k*125,0,1.05,'a87a4c')
    def side(w,s):
        for u in (330,740):
            u*=-s; w.box((u,-3,190),(230,8,184),oak,bevel=5); w.box((u,-8,190),(212,6,166),'e7d2a4' if s>0 else 'd3d6b0',bevel=3)
            if abs(u)>500: spiral(w,(u,-14,190),64,'eec48a','a9703f',9)
            else:
                for k in range(3):
                    x=u+(k-1)*66; w.rod((x,-13,122),(x+8,-13,248),2.2,'5e7d58',7)
                    for j in range(9):
                        for q in pair: w.leaf((x+j*.9,-13,134+j*12.5),(x+j*.9+q*(28-2.5*j),-14,150+j*12.5),6.5,('6f9466','82a873')[j%2],.18,(0,-1,0))
    on_right(side,b)
    for x,y in ((-1110,-1080),(1110,-1080),(-1110,-520),(1110,-520)):
        b.rings([(0,34,34),(26,44,44),(34,40,40),(34,32,32)],['7d5a40','a9774a',rim,'5a3b32'],22,(x,y,0))
        for k in range(16):
            a=k*2.4; q=40+26*((k*3)%5)/5; m=(x+q*.6*cos(a),y+q*.6*sin(a),92+10*(k%3)); e=(x+q*1.35*cos(a),y+q*1.35*sin(a),84+8*(k%4))
            b.leaf((x,y,34),m,8,('4f8f58','6aa860')[k%2],.3); b.leaf(m,e,11,('5e9a5b','7db46a')[k%2],.3)
        solid(r,'Fern',x,y,76,76,110)
    HALLS[r].update(doors=[dict(to='Hub',x=0,y=-R,width=166,height=0,yaw=0)],centerpiece=dict(mesh='SM_FossilLongneck',at=[0,0,25],yaw=0))
    return b

def skull(b,p,s,c):
    """Small theropod skull in side view for wall reliefs, facing left."""
    x,y,z=p
    b.ball((x+18*s,y,z+8*s),(34*s,7,26*s),c,n=20,k=11); b.ball((x-34*s,y,z-2*s),(40*s,6,16*s),c,n=20,k=10)
    b.pill((x+26*s,y,z-20*s),(x-62*s,y,z-29*s),7*s,c,6)
    b.ball((x+12*s,y-6,z+13*s),(10*s,2.6,10*s),'8a5a3c',n=14,k=8); b.ball((x-58*s,y-5,z+4*s),(5*s,2,4*s),'8a5a3c',n=10,k=6)
    for k in range(7):
        b.rings([(0,.5,.5),(9*s,3.6*s,2.4)],'fffaf0',8,(x-(66-k*10)*s,y-4,z-22*s)); 
def bone_piece(b,p,l,turn,c):
    x,y,z=p; a=radians(turn); u,v=cos(a)*l,sin(a)*l
    b.tube([(x-u,y,z-v),(x,y,z),(x+u,y,z+v)],[6,4.6,6],c,9)
    for s in pair:
        for t in pair: b.ball((x+s*u-t*v*.2,y-1,z+s*v+t*u*.2),(8.5,6,8.5),c,n=11,k=7)

ROOMS=[hub,fruit_hall,fish_hall,fossil_hall]
