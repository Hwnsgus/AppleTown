"""Museum, boutique and town office. Fronts follow SM_HallFront, rooms follow the 10x6 SM_RoomHall.
Studio axes: +Y is the back wall, -Y faces the street and the room camera."""
from meshkit import *
from houses import arch, door, window as pane, porthole, gable
from residents import flower

pair=(-1,1)
W,D,H=500,300,305          # Clear half width, clear half depth and wall height of SM_RoomHall.
oak='a95d35'; rim='d18a50'; cream='ffedc8'; gold='f3b63c'; milk='fff3d6'; ink='4a3038'
STANDS=[('Apple','사과'),('Minnow','피라미'),('Carp','붕어'),('Koi','비단잉어'),
        ('Branch','나뭇가지'),('Stone','돌멩이'),('Flower','들꽃'),('Shell','조가비')]
LAYOUT={}

def block(room,name,x,y,w,d,h,**extra):
    """Record the floor footprint that the level turns into a collision box."""
    LAYOUT.setdefault(room,{}).setdefault('blocks',[]).append(dict(name=name,x=x,y=y,width=w,depth=d,height=h,**extra))

# ---------------------------------------------------------------- shared emblems
def spiral(b,p,r,c,dark,depth=5):
    """An ammonite facing -Y."""
    x,y,z=p
    path=[];rad=[];cols=[]
    for i in range(64):
        t=i/63; a=-2.8+t*tau*2.35; q=r*(.1+.72*t**1.15)
        path.append((x+q*cos(a),y-depth*(1-t)*.5,z+q*sin(a)))
        rad.append(r*(.05+.2*t)); cols.append(mix(dark,c,.35+.65*(i%5!=0)))
    b.tube(path,rad,cols,10)
    q=path[-1]; b.ball(q,(r*.3,depth*.9+2,r*.2),tint(c,1.12),(0,-math.degrees(-2.8+tau*2.35),0),n=16,k=9)

def dressform(b,p,k,c,trim_c,sleeve=True):
    """A small flat dress, used on signs, rails and in the show windows."""
    s=Shape('dress')
    s.rings([(0,15,5),(1.5,16,5.6),(14,10.6,4.6),(23,6.6,3.8),(33,8.6,4),(38,7,3.4),(40,4,2.4)],
            [trim_c,c,c,tint(c,.9),c,c,trim_c],18)
    s.hoop((0,0,23),(6.9,4.1),1,trim_c,n=18,k=6)
    if sleeve:
        for i in pair: s.ball((i*9.6,0,34),(4.6,3.6,4.4),tint(c,1.06),(0,i*-28,0),n=11,k=7)
    b.place(s,p,(0,0,0),(k,k,k))

def shirt(b,p,k,c,trim_c,turn=0):
    s=Shape('shirt')
    s.ball((0,0,18),(9,3.8,15),c,n=14,k=9,power=.6)
    for i in pair: s.pill((i*7,0,29),(i*12,0,18),3.6,tint(c,1.05),n=10,k=7)
    s.ball((0,-1.2,31.4),(4.6,3,2.4),trim_c,n=12,k=6)
    for j in range(3): s.ball((0,-4,10+j*7),(.9,.6,.9),trim_c,n=7,k=5)
    b.place(s,p,(0,0,turn),(k,k,k))

def hat(b,p,r,c,band):
    x,y,z=p
    b.rings([(0,r,r*.92),(1.6,r*1.04,r*.96),(3.2,r*.62,r*.58),(r*.5,r*.56,r*.52),(r*.68,r*.36,r*.34),(r*.72,r*.1,r*.1)],
            [tint(c,.8),c,c,c,tint(c,1.06),c],22,p)
    b.hoop((x,y,z+r*.2),(r*.6,r*.56),r*.075,band,n=22,k=6)

def ribbon(b,p,w,c,knot):
    x,y,z=p
    for s in pair:
        b.ball((x+s*w*.5,y,z),(w*.5,w*.16,w*.34),c,(0,s*-14,0),n=14,k=9,power=.8)
        b.ball((x+s*w*.56,y-w*.1,z),(w*.24,w*.1,w*.13),tint(c,.76),(0,s*-14,0),n=10,k=6)
        b.leaf((x,y,z),(x+s*w*.45,y-1,z-w*.72),w*.15,tint(c,.9),.1,(0,-1,0))
    b.ball((x,y-w*.09,z),(w*.15,w*.15,w*.19),knot,n=12,k=8)

def dial(b,p,r,rimc,face='fffaf0',hands=(10,10)):
    x,y,z=p
    b.rod((x,y,z),(x,y-6,z),r,rimc,32)
    b.rod((x,y-6,z),(x,y-7.4,z),r*.85,face,32)
    for i in range(12):
        a=tau*i/12
        b.ball((x+r*.7*sin(a),y-7.6,z+r*.7*cos(a)),r*(.066 if i%3==0 else .038),rimc,n=8,k=5)
    for turn,l,w in ((hands[0]/12+hands[1]/720,.42,.09),(hands[1]/60,.62,.06)):
        a=tau*turn
        b.rod((x,y-8.4,z),(x+r*l*sin(a),y-8.4,z+r*l*cos(a)),r*w,ink,8)
    b.ball((x,y-8.8,z),r*.1,gold,n=10,k=6)

def plant(b,x,y,h=96,pot='cf6a4a',leafy='4f9d58',s=1.):
    b.rings([(0,15*s,15*s),(3,17*s,17*s),(24*s,21*s,21*s),(28*s,23*s,23*s),(31*s,22*s,22*s),(31*s,18*s,18*s)],
            [tint(pot,.7),pot,pot,tint(pot,1.15),tint(pot,1.15),'5a3b32'],22,(x,y,0))
    for i in range(15):
        a=i*2.4; u=.25+.75*(i%5)/4
        out=36*s*u; top=31*s+(h-31*s)*(1.02-.34*u*u)
        mid=(x+out*.45*cos(a),y+out*.45*sin(a),31*s+(top-31*s)*.72)
        c=(leafy,'6cb765','3f8650')[i%3]
        b.tube([(x+3*cos(a),y+3*sin(a),29*s),mid],1.5*s,'3f8650',6)
        b.leaf(mid,(x+out*1.15*cos(a),y+out*1.15*sin(a),top),10*s,c,.3,(cos(a),sin(a),.6),6)

# ---------------------------------------------------------------- fronts
def hip(b,colors,oakc,edgec,ridge=True):
    b.box((0,0,256),(650,427,25),oakc,bevel=9)
    b.box((0,0,272),(661,431,19),edgec,bevel=8)
    for j in range(6):
        b.box((0,0,285+19*j),(661-48*j,442-48*j,29),colors[j%len(colors)] if len(colors)<6 else colors[j],bevel=14)
    if ridge:
        for s in pair:
            for t in pair: b.rod((s*321,t*212,297),(s*204,t*95,392),8,tint(colors[0],.8),10)

def shell(name,wall,stone,frame,sidewin=True):
    b=Shape(name)
    b.box((0,0,133),(585,348,267),wall,bevel=11)
    b.box((0,0,25),(589,358,49),stone,bevel=8)
    b.box((0,0,50),(592,361,11),tint(stone,1.25),bevel=4)
    for s in pair:
        for t in pair: b.box((282*s,169*t,138),(24,28,274),frame,bevel=5)
        side=Shape('side')
        pane(side,0,0,135,171,117,False)
        b.place(side,(s*294,0,0),(0,0,s*90))
    return b

def museum_front():
    stone='e9dcc0'; slate=['38597f','3f658d','47719b','4e7ba6','5686b1','5f90ba']
    b=shell('SM_MuseumFront','f7ebcf','a39a8c','d9c7a4')
    hip(b,slate,'c9b48c',milk)
    for s in pair: pane(b,s*177,-176,140,112,132,False)
    door(b,0,-178,12,'34507d',True)
    # Portico: a low platform, four fluted columns, a beam and a pediment with an ammonite.
    for s in pair: b.box((s*185,-213,5.4),(196,74,10.8),'c5b395',bevel=3)
    for x in (-268,-96,96,268):
        b.box((x,-222,16),(42,42,13),stone,bevel=4)
        b.rings([(22,18,18),(27,18,18),(31,14.6,14.6),(120,15,15),(206,13,13),(211,17,17),(217,18,18)],
                ['d8c9a8',stone,'fff6df','fffaea','fff6df',stone,stone],20,(x,-222,0),
                detail=lambda u,a,j:(u.x*(1-.05*(int(round(a/tau*20))%2)),u.y*(1-.05*(int(round(a/tau*20))%2)),u.z))
        b.box((x,-222,222),(43,42,12),stone,bevel=3)
    b.box((0,-214,238),(600,66,24),'fff1d2',bevel=5)
    b.box((0,-216,252),(616,76,9),gold,bevel=3)
    gable(b,-214,58,262,257,372,'fff1d2')
    slope=math.degrees(math.atan2(115,262)); run=sqrt(115**2+262**2)
    for s in pair:
        b.box((s*134,-214,319),(run+20,72,17),slate[1],(0,s*slope,0),5)
        b.box((s*134,-221,329),(run+16,70,7),slate[4],(0,s*slope,0),3)
        for j in range(4): b.leaf((s*(52+j*27),-244,272),(s*(82+j*27),-245,(292,288,283,277)[j]),6.5,('8fb59a','a9c7a6')[j%2],.2,(0,-1,0))
        b.tube([(s*50,-244,269),(s*100,-244,271),(s*160,-244,268)],1.6,'7da489',7)
    b.rod((0,-251,374),(0,-177,374),9.5,slate[0],14)
    b.rod((0,-243,303),(0,-248,303),37,'34507d',34)
    b.hoop((0,-248,303),36,3.4,gold,(90,0,0),n=36)
    spiral(b,(0,-250,303),30,'ffd98a','c98a3a',4)
    # A glazed drum and dome light the exhibition hall.
    b.rings([(384,96,72),(394,98,74),(397,90,66),(424,90,66),(427,97,73),(432,97,73)],[milk,milk,'8fd6d8','8fd6d8',milk,milk],36)
    for i in range(16):
        a=tau*i/16; b.rod((91*cos(a),67*sin(a),396),(91*cos(a),67*sin(a),427),3.2,milk,8)
    b.rings([(431,91,68),(440,84,62),(449,67,50),(456,42,31),(459.5,12,10)],[slate[1],slate[2],slate[3],slate[4],slate[5]],36)
    b.ball((0,0,462),6.6,gold,n=14,k=9)
    return b

def boutique_front():
    rose='d9587c'; plum=['7c4f8a','875898','9262a4','9d6daf','a878ba','b384c4']; frame='8d4168'
    b=shell('SM_BoutiqueFront','ffe6dc','b58a92',frame)
    for s in pair: b.box((73*s,-178,132),(17,13,256),frame,bevel=3)
    hip(b,plum,frame,milk)
    door(b,0,-178,12,rose,True)
    for s in pair:
        # Deep show windows with a small dress and accessories in relief.
        x=s*177
        b.box((x,-178,136),(166,14,156),frame,bevel=5)
        b.box((x,-185,136),(152,9,142),milk,bevel=3)
        b.box((x,-189,136),(140,5,130),'9fdce2',bevel=2)
        b.box((x,-193,82),(140,12,20),'f7c1c9',bevel=3)
        b.rod((x-22*s,-196,90),(x-22*s,-196,112),2.2,gold,8)
        dressform(b,(x-22*s,-196,102),1.9,rose if s<0 else '5fb6b0',gold)
        b.rod((x+36*s,-196,90),(x+36*s,-196,132),2.4,gold,8)
        hat(b,(x+36*s,-197,132),17,gold if s<0 else 'f39ab0',frame)
        b.box((x+34*s,-199,98),(20,9,15),'5fb6b0' if s<0 else rose,bevel=3)
        b.hoop((x+34*s,-199,107),(6,6),1.2,gold,(90,0,0),16,6)
        for dx in (-1,1): b.box((x+dx*50,-193,168),(4,1.6,34),'ecfff6',(0,26,0),.6)
        b.box((x,-190,60),(176,30,10),frame,bevel=3)
        for j in range(7):
            u=x+(j-3)*24.4; c=milk if j%2 else 'f07f9b'
            b.box((u,-200,232),(24.8,78,9),c,(16,0,0),3)
            b.ball((u,-236,217),(12.2,5,12),c,n=14,k=8)
        # Clipped rose trees stand beside the door.
        b.rings([(0,10,10),(3,11,11),(20,14,14),(23,14.5,14.5)],[frame,milk,milk,gold],18,(s*92,-212,0))
        b.rod((s*92,-212,22),(s*92,-212,52),2.6,'8c5434',8)
        b.ball((s*92,-212,64),(17,17,17),'5da765',n=16,k=10)
        for j in range(8):
            a=j*2.4; z=1-2*(j+.5)/8; q=sqrt(1-z*z)
            b.ball((s*92+16*q*cos(a),-212+16*q*sin(a),64+16*z),4,('f58aa3',milk)[j%2],n=9,k=6)
    b.box((0,-197,225),(155,67,13),frame,bevel=4)
    b.rod((0,-104,326),(0,-223,326),47,frame,34)
    b.rod((0,-223,326),(0,-228,326),41,milk,34)
    b.hoop((0,-228,326),42,3.6,gold,(90,0,0),n=36)
    dressform(b,(0,-230,302),1.18,rose,gold)
    ribbon(b,(0,-222,378),38,'f58aa3',gold)
    # Ridge box with flowers.
    b.box((0,0,402),(330,123,42),milk,bevel=7)
    b.box((0,0,425),(352,146,15),frame,bevel=6)
    for j in range(15):
        x=(j-7)*22
        b.ball((x,-40+(j%2)*12,440),(15,17,11),('5da765','4c935a')[j%2],n=11,k=7)
        flower(b,(x,-56+(j%2)*9,447),10.5,('f58aa3',milk,'ffd66b')[j%3],gold,.2*j,-38)
    return b

def office_front():
    brick='b9654a'; green=['2f7360','357e69','3b8a73','42967d','49a187','51ab90']; frame='6d4636'
    b=shell('SM_OfficeFront','eef0d8',brick,frame)
    rng=random.Random(12)
    for j in range(2):
        for i in range(14):
            x=-279+i*42+(j*21)
            if abs(x)<80 or abs(x)>284: continue
            b.box((x,-180,13+j*19),(39,4,16),tint(brick,rng.uniform(.9,1.2)),bevel=1.5)
    hip(b,green,frame,milk)
    door(b,0,-178,12,'2f7360',True)
    for s in pair:
        x=s*177
        b.box((73*s,-178,132),(17,13,256),frame,bevel=3)
        pane(b,x,-176,146,92,118,True)
        for t in pair:
            b.box((x+t*70,-180,146),(33,8,124),green[3],bevel=2)
            for j in range(7): b.box((x+t*70,-185,97+j*16.4),(26,3,7),green[5],(22,0,0),1)
        # Wall lamps and flags are kept above the players.
        b.rod((s*92,-183,190),(s*92,-203,196),2.4,ink,8)
        b.rings([(176,5,5),(180,8,8),(195,10,10),(198,12,12),(205,3,3)],[gold,'ffedaa','ffedaa',ink,ink],14,(s*92,-206,0))
        b.rod((s*252,-180,214),(s*262,-243,246),2.5,gold,9)
        b.rod((s*243,-240,241),(s*281,-240,241),2,gold,8)
        b.box((s*262,-240,221),(33,3,38),('e4584c','2f86a8')[s>0],bevel=1)
        b.ball((s*262,-242.4,222),(8,1.4,8),milk,n=16,k=8)
    # Entrance canopy and post box.
    b.box((0,-205,224),(166,84,12),green[1],(9,0,0),4)
    b.box((0,-246,216),(168,7,16),milk,bevel=2)
    for i in range(3): b.ball(((i-1)*30,-250,216),3.4,(gold,'e4584c',gold)[i],n=12,k=6)
    b.box((-93,-191,96),(27,24,42),'e4584c',bevel=5)
    b.box((-93,-204,106),(17,3,4),ink,bevel=1)
    b.box((-93,-204,92),(15,2,10),milk,bevel=1)
    # Square clock tower on the centre line, forward enough to clear the lower roof tiles.
    y=-112
    b.box((0,y,360),(116,112,134),'eef0d8',bevel=7)
    for s in pair:
        for t in pair: b.box((s*55,y+t*53,360),(14,14,138),frame,bevel=3)
    b.box((0,y,425),(134,130,12),milk,bevel=4)
    dial(b,(0,y-56,375),40,frame)
    for s in pair:
        side=Shape('side'); dial(side,(0,0,0),34,frame)
        b.place(side,(s*58,y,380),(0,0,s*90))
    for j in range(4): b.box((0,y,434+j*7.4),(144-34*j,140-33*j,12),green[j+1],bevel=5)
    b.ball((0,y,462),6.4,gold,n=14,k=9)
    return b

# ---------------------------------------------------------------- rooms
def outlook(b,x,y,z,w,h,accent):
    arch(b,x,y,z-10,w+24,h+21,9,oak)
    arch(b,x,y-5,z-5,w+12,h+11,7,cream)
    start=len(b.colors)
    arch(b,x,y-10,z,w,h,3,'a3e4f1')
    for i in range(start,len(b.colors)): b.colors[i]=mix('fff6c2','74ceed',(b.vertices[i][2]-z)/h)
    for dx,dz,r,c in [(-.17,.13,.27,'b5da95'),(.17,.095,.32,'80c69a')]:
        b.ball((x+w*dx,y-12,z+dz*h),(r*w,1.3,h*.102),c,n=18,k=8)
    b.box((x,y-14,z+h*.084),(w,3,h*.169),'8dc796')
    b.box((x,y-18,z+h*.5),(6,6,h+4),cream,bevel=1.5)
    for t in (.36,.69): b.box((x,y-18,z+h*t),(w+1,6,5),cream,bevel=1)
    b.box((x,y-14,z-9),(w+33,34,10),oak,bevel=3)
    b.box((x,y-16,z-4),(w+36,37,6),rim,bevel=2)

def base_room(name,plaster,paint,trim,floor,windows,tiles=False,seed=5):
    """Same clear floor, wall faces, cut-away and overall bounds as SM_RoomHall."""
    w,d,h=W,D,H
    b=Shape(name); rng=random.Random(seed)
    b.box((0,0,-28),(2*w+57,2*d+55,39),'643a31',bevel=12)
    b.box((0,0,-12),(2*w+64,2*d+60,17),oak,bevel=7)
    b.box((0,0,-5),(2*w,2*d,8),tint(floor[0],.72),bevel=2)
    if tiles:
        for i in range(20):
            for j in range(12):
                b.box((-w+25+i*50,-d+25+j*50,-3.5),(49.2,49.2,7),tint(floor[(i+j)%2],rng.uniform(.97,1.03)),bevel=1)
    else:
        rows=15; depth=2*d/rows
        for j in range(rows):
            x=-w
            while x<w-1:
                length=rng.uniform(156,262) if x!=-w else (84,164,232,130)[j%4]
                if x+length>w-72: length=w-x
                b.box((x+length/2,-d+(j+.5)*depth,-3.55),(length-.7,depth-.55,7.1),rng.choice(floor),bevel=1.2)
                x+=length
    for s in pair:
        p=s*(w+83)*.5
        b.box((p,-d-11,-3),(w-83,22,18),rim,bevel=4)
        b.box((p,-d-20,-13),(w-83,8,15),oak,bevel=2)
    b.box((0,d+13,h*.5-4),(2*w+50,26,h+9),plaster,bevel=5)
    b.box((0,d+1,33),(2*w,6,66),paint,bevel=1.5)
    n=23
    for i in range(n): b.box((-w+(i+.5)*2*w/n,d-3,32),(2*w/n-1.6,3.5,58),tint(paint,1.07 if i%3 else .99),bevel=1)
    b.box((0,d-3,67),(2*w,10,9),rim,bevel=2)
    b.box((0,d-3,7),(2*w,10,14),trim,bevel=2)
    b.box((0,d+4,h-12),(2*w,28,17),oak,bevel=3)
    b.box((0,d+11,h+3),(2*w+68,40,17),rim,bevel=5)
    for s in pair:
        b.box((s*(w+12),0,31),(24,2*d+15,71),paint,bevel=4)
        b.box((s*(w-3),0,6),(9,2*d,13),trim,bevel=2)
        b.box((s*(w+10),0,67),(31,2*d+15,10),rim,bevel=3)
        for j in range(14): b.box((s*(w-1),-d+22+j*44,34),(4,4,56),tint(paint,.78),bevel=1)
        b.box((s*(w+12),d*.54,(h+66)*.5),(24,d*.925,h-66),plaster,bevel=5)
        b.box((s*(w+9),d*.54,h-9),(28,d*.94,21),oak,bevel=3)
        b.box((s*(w+12),d*.54,h+3),(39,d*.96,16),rim,bevel=5)
        for t in (d,d*.08):
            b.box((s*(w+9),t,h*.5),(32,32,h+9),oak,bevel=4)
            b.box((s*(w+9),t,h-24),(38,38,10),rim,bevel=3)
            b.box((s*(w+9),t,38),(36,36,76),trim,bevel=4)
        b.box((s*(w+10),-d,36),(36,37,84),trim,bevel=5)
        b.box((s*(w+10),-d,78),(40,41,13),rim,bevel=4)
        for v in (160,375):
            b.box((s*v,d,151),(23,26,303),oak,bevel=4)
            b.box((s*v,d-6,275),(35,29,22),rim,bevel=3)
            b.box((s*v,d-6,41),(36,29,82),trim,bevel=4)
    for x in windows: outlook(b,x,d-2,97,92,h-138,trim)
    return b

def rug(b,p,rx,ry,c,edgec):
    x,y=p
    b.rings([(0,rx,ry),(1.2,rx,ry)],edgec,48,(x,y,0),power=.7)
    b.rings([(1,rx-7,ry-7),(1.9,rx-7,ry-7)],c,48,(x,y,0),power=.7)
    b.rings([(1.8,rx-15,ry-15),(2.3,rx-15,ry-15)],tint(c,1.12),48,(x,y,0),power=.7)

def desk(b,room,c,panel,top_c,w=230):
    """Reception desk. The keeper stands behind it at y=243 and visitors at (-72, 78), so the keeper stays visible."""
    y=160
    b.box((0,y+2,38),(w-14,54,70),c,bevel=4)
    b.box((0,y+2,5),(w-8,58,10),tint(c,.62),bevel=2)
    n=round((w-20)/34)
    for i in range(n): b.box(((i-(n-1)/2)*(w-22)/n,y-27,41),((w-22)/n-3,4,56),panel,bevel=1.6)
    b.box((0,y,77),(w,70,9),top_c,bevel=4)
    b.box((0,y-34,77),(w-4,4,11),tint(top_c,.62),bevel=1.5)
    block(room,'Desk',0,y,w,70,82)
    LAYOUT[room].update(keeper=dict(x=0,y=243,faces='-Y'),visitor=dict(x=-72,y=78,faces='+Y'))
    return y

def bell(b,x,y,z):
    b.rod((x,y,z),(x,y,z+2),8,ink,18)
    b.ball((x,y,z+3),(6.8,6.8,5.8),gold,n=18,k=10)
    b.ball((x,y,z+9.6),1.8,'fff0b0',n=10,k=6)

def bench(b,room,name,x,y,w,c,frame,back=True):
    for s in pair:
        for t in pair: b.box((x+s*(w*.5-12),y+t*15,14),(8,8,28),frame,bevel=2)
    b.box((x,y,30),(w,46,8),frame,bevel=3)
    n=max(1,round(w/62))
    for i in range(n):
        b.box((x+(i-(n-1)/2)*w/n,y-1,38),(w/n-4,42,12),c,bevel=5)
        if back: b.box((x+(i-(n-1)/2)*w/n,y+20,60),(w/n-4,10,34),tint(c,1.08),(-8,0,0),4)
    block(room,name,x,y,w,50,78 if back else 44)

def museum_room():
    r='SM_RoomMuseum'; navy='3b5f88'
    b=base_room(r,'fbf0d8','5b82a8','34507d',['e6d5b2','f6ecd4'],[-438,438],True)
    # A soft runner leads to the desk without implying a barrier.
    b.box((0,-86,.9),(150,400,1.8),navy,bevel=.6)
    for s in pair: b.box((s*66,-86,1.4),(5,392,1.8),gold,bevel=.5)
    y=desk(b,r,navy,'f6e6c2','d99a56',220)
    bell(b,-74,y-8,81.5)
    # Donation ledger, lens and a small globe.
    for s in pair: b.box((s*12.6-4,y-6,84),(25,33,4),'fffaf0',(0,s*-5,0),1)
    b.box((-4,y-6,82),(55,37,2),'a4553f',bevel=.6)
    for s in pair:
        for j in range(4): b.box((s*12.6-4,y+2-j*6,86.4+.4*(s*0)),(17,1.2,.7),'b7a78f',(0,s*-5,0),.1)
    b.rod((72,y+4,82),(72,y+4,86),10,oak,18)
    b.hoop((72,y+4,102),(15,15),1.3,gold,(90,0,20),24,7)
    b.ball((72,y+4,102),13,'63b5cf',n=22,k=14)
    for dx,dz,q in ((-4,5,6),(5,-2,5),(-1,-8,4)): b.ball((72+dx,y-6.6+abs(dz)*.35,102+dz),(q,2.6,q*.8),'7fc06b',n=12,k=7)
    # Two wall reliefs: a fish skeleton and leaf impressions. The great ammonite is over the desk.
    for x in (-267,267):
        b.box((x,D-4,176),(188,10,158),oak,bevel=5)
        b.box((x,D-9,176),(172,8,142),'d9c49c' if x<0 else 'cfd3b0',bevel=3)
        for s in pair:
            for t in pair: b.ball((x+s*78,D-14,176+t*63),2.8,gold,n=9,k=6)
    bone='fff7e2'; y0=D-15
    b.tube([(-331,y0,170),(-300,y0,177),(-262,y0,179),(-224,y0,172)],[2,3,3.6,4],bone,9)
    for j in range(9):
        x=-318+j*10.4; g=11+18*sin(pi*(j+1.3)/10.5); m=176+3*sin(j*.35)
        for s in pair: b.tube([(x,y0,m),(x-4,y0-1,m+s*g*.6),(x-11,y0,m+s*g)],[2,1.7,1],bone,7)
    b.ball((-209,y0+1,172),(22,5,19),bone,n=20,k=11,power=.85)
    b.ball((-205,y0-4,178),(5.4,2,5.4),'8b6b4f',n=12,k=7)
    b.tube([(-190,y0-3,166),(-199,y0-4,163),(-208,y0-4,164)],1.2,'8b6b4f',7)
    for s in pair: b.leaf((-329,y0,170),(-352+4*s,y0-1,170+s*27),9,bone,.15,(0,-1,0))
    for x,z,q,t in ((222,164,52,-.25),(272,150,60,.1),(318,170,48,.32)):
        tip=(x+q*sin(t)*1.2,y0,z+q)
        b.rod((x,y0,z-34),tip,1.8,'5e7d58',7)
        for j in range(6):
            k=j/5.; px=x+(tip[0]-x)*k; pz=z-24+(q+18)*k
            for s in pair: b.leaf((px,y0,pz),(px+s*(22-11*k),y0-1,pz+15),5.4,('6f9466','82a873')[j%2],.18,(0,-1,0))
    b.rod((0,D-2,196),(0,D-13,196),73,'34507d',48)
    b.hoop((0,D-13,196),71,4.6,gold,(90,0,0),n=52,k=8)
    spiral(b,(0,D-18,196),62,'f6cf8c','b9793f',9)
    # Eight empty stands in catalogue order. The code puts donated items on the cushions.
    spots=[(x,yy) for yy in (150,-60) for x in (-400,-245,245,400)]
    hues=['d8574c','4fa6c9','4f7fb5','ef8a4e','7d9a58','8f8a9a','e98aa8','eac07a']
    for i,((x,yy),(key,title),c) in enumerate(zip(spots,STANDS,hues)):
        b.box((x,yy,4),(84,72,8),'c5b395',bevel=3)
        b.box((x,yy,36),(68,56,60),'fff6e2',bevel=4)
        b.box((x,yy-28.6,37),(50,2.6,42),'e9dcc0',bevel=1)
        b.ball((x,yy-30.4,40),(11,1.8,11),c,n=20,k=8)
        b.hoop((x,yy-31,40),(11.6,11.6),1.2,gold,(90,0,0),22,6)
        b.box((x,yy,69),(80,68,8),oak,bevel=3)
        b.box((x,yy-34.6,69),(30,2.4,6),gold,bevel=.7)
        b.box((x,yy,75),(68,56,6),c,bevel=2.8)
        for s in pair:
            for t in pair: b.ball((x+s*36,yy+t*30,75),3,gold,n=10,k=6)
        block(r,'Stand_'+key,x,yy,84,72,78)
        LAYOUT[r].setdefault('stands',[]).append(dict(order=i+1,item=key,title=title,x=x,y=yy,z=78,clear=[62,50]))
    bench(b,r,'Bench',-390,-215,130,'c65b56',oak,False)
    plant(b,440,-215,104,'34507d')
    block(r,'Plant',440,-215,46,46,100)
    return b

def boutique_room():
    r='SM_RoomBoutique'; rose='e0708e'; plum='7c4f8a'
    b=base_room(r,'fff0e6','eaa0ad','8d4168',['e3b98f','efc9a0','ebc298','f3d2ad'],[-438],seed=9)
    rug(b,(0,-60),150,104,'f6bfc8','fff3e0')
    y=desk(b,r,rose,'ffe9dd','fff3dd',240)
    b.box((78,y+3,90),(36,30,17),'5fb6b0',bevel=4)
    b.box((78,y+11,104),(32,12,17),'7cc9c2',(-14,0,0),3)
    b.box((78,y+4.6,105.6),(24,2.4,9),'eafaf0',(-14,0,0),1)
    for i in range(3):
        for j in range(2): b.ball((69+i*9,y-7+j*7,99.4),(2.6,2.3,1.3),(milk,gold)[(i+j)%2],n=9,k=5)
    bell(b,30,y-10,81.5)
    # Wrapped box, thread spools and shears.
    b.box((-74,y,92),(38,28,20),'b8a2dc',bevel=2)
    b.box((-74,y,92.4),(7,28.8,20.8),milk,bevel=.6); b.box((-74,y,92.4),(38.8,6,20.8),milk,bevel=.6)
    ribbon(b,(-74,y-2,107),16,rose,gold)
    for i,c in enumerate(('5fb6b0',gold,'d9587c')):
        x=-34+i*12; b.rod((x,y-12,81.6),(x,y-12,84),4.6,oak,12); b.rod((x,y-12,84),(x,y-12,92),3.8,c,12); b.rod((x,y-12,92),(x,y-12,94),4.6,oak,12)
    # Boutique crest over the desk.
    b.rod((0,D-2,196),(0,D-11,196),62,'8d4168',44); b.rod((0,D-11,196),(0,D-14,196),54,'fff3e0',44)
    b.hoop((0,D-13,196),59,4,gold,(90,0,0),n=48,k=8)
    b.tube([(0,D-18,229),(5,D-18,235),(0,D-18,240),(-5,D-18,236)],1.6,gold,7)
    b.tube([(-25,D-18,217),(0,D-18,229),(25,D-18,217)],2.2,gold,8)
    dressform(b,(0,D-19,150),1.75,rose,gold)
    # Left bay: folded knitwear, bags and hats on a wall unit.
    x0=-267
    b.box((x0,D-6,112),(196,8,216),'f8d3cd',bevel=2)
    for s in pair: b.box((x0+s*96,D-24,110),(9,44,220),plum,bevel=3)
    for k,z in enumerate((6,58,110,162,216)): b.box((x0,D-24,z),(200 if k in (0,4) else 186,46,8),plum if k in (0,4) else milk,bevel=2)
    cols=('5fb6b0',rose,gold,'b8a2dc','f3956b','8fb9dd')
    for k,z in enumerate((10,62)):
        for i in range(4):
            for j in range(3): b.box((x0-68+i*45.4,D-25,z+6+j*10),(36,32,9.2),tint(cols[(i+j*2+k)%6],1.02),bevel=3.6)
    for i in range(4):
        x=x0-68+i*45.4; c=cols[(i*2+1)%6]
        b.box((x,D-26,128),(32,16,26),c,bevel=5); b.box((x,D-34.6,133),(32,3,13),tint(c,.78),bevel=1.4)
        b.ball((x,D-37,128),2.2,gold,n=9,k=6); b.hoop((x,D-26,140),(9,11),1.5,tint(c,.7),(90,0,0),18,6)
        hat(b,(x,D-27,167),17,(milk,rose,'5fb6b0',gold)[i],(rose,gold,milk,plum)[i])
    block(r,'WallShelf',x0,D-24,204,50,220)
    # Right bay: a wall rail of dresses.
    x0=267
    b.box((x0,D-5,180),(190,8,14),plum,bevel=3)
    for s in pair:
        b.rod((x0+s*84,D-6,180),(x0+s*84,D-32,180),3,gold,9)
        b.box((x0+s*84,D-24,8),(18,40,16),plum,bevel=3)
    b.rod((x0-90,D-32,180),(x0+90,D-32,180),3.2,gold,12)
    for i in range(6):
        x=x0-70+i*28
        b.tube([(x,D-32,176),(x+3,D-32,183),(x-2,D-32,184)],1,gold,6)
        b.tube([(x-11,D-32,166),(x,D-32,175),(x+11,D-32,166)],1.3,oak,6)
        (dressform if i%2==0 else shirt)(b,(x,D-32,82 if i%2==0 else 100),2.05,cols[i],(milk,gold)[i%2])
    b.box((x0,D-24,16),(188,44,14),milk,bevel=3)
    for i in range(5):
        x=x0-68+i*34
        for s in pair: b.ball((x+s*6,D-28,28),(4.8,11,5.4),cols[(i+3)%6],n=12,k=7); b.ball((x+s*6,D-32,30),(3,6,3),milk,n=9,k=6)
    block(r,'WallRail',x0,D-24,200,50,184)
    # Fitting booth in the right corner.
    x0,y0=438,232
    for s in pair: b.box((x0+s*52,y0+6,104),(10,116,208),plum,bevel=3)
    b.box((x0,y0+2,210),(120,128,12),plum,bevel=4); b.box((x0,y0-60,212),(126,8,20),gold,bevel=3)
    b.box((x0,y0+58,104),(96,6,200),'f8d3cd',bevel=1)
    b.box((x0+8,y0+53,112),(44,4,130),gold,bevel=2); b.box((x0+8,y0+50,112),(36,3,120),'c9eef0',bevel=1)
    b.rod((x0-50,y0-52,196),(x0+50,y0-52,196),2.6,gold,9)
    for i in range(7):
        x=x0-46+i*7.6
        b.tube([(x,y0-52,196),(x-1,y0-54,110),(x-.5,y0-52,14)],[5.2,5.8,6.6],('d9587c','e8748f')[i%2],10)
    ribbon(b,(x0,y0-67,214),20,'f58aa3',milk)
    block(r,'FittingBooth',x0,y0+2,122,130,216)
    # Mannequins, a mirror, a round accessory table and a freestanding rail.
    for x,yy,c,t in ((-425,95,'5fb6b0',gold),(-425,-95,'b8a2dc','fff3e0')):
        b.rings([(0,24,22),(4,24,22),(7,18,17),(8,4,4)],[plum,plum,tint(plum,1.3),gold],24,(x,yy,0))
        b.rod((x,yy,6),(x,yy,52),3,gold,10)
        dressform(b,(x,yy,38),2.05,c,t)
        for s in pair: b.ball((x,yy,118),(7,6,8),'f6d9b8',n=14,k=9)
        b.ball((x,yy,128),(6,6,3),oak,n=12,k=7)
        ribbon(b,(x,yy-9.4,106),13,t,rose)
        block(r,'Mannequin',x,yy,50,46,132)
    x,yy=-262,-10
    b.rings([(0,24,22),(4,24,22),(8,7,7),(56,6,6),(62,50,46),(69,52,48),(71,49,45)],[plum,plum,plum,gold,plum,milk,milk],34,(x,yy,0))
    for dx,dy,c,k in ((-24,8,rose,gold),(22,12,'5fb6b0',milk),(0,-20,gold,plum)):
        b.rod((x+dx,yy+dy,70),(x+dx,yy+dy,79),2.4,gold,8); hat(b,(x+dx,yy+dy,79),17,c,k)
    block(r,'HatTable',x,yy,104,96,95)
    x,yy=300,-30
    for s in pair:
        b.rod((x+s*82,yy,4),(x+s*82,yy,146),3.2,gold,10); b.box((x+s*82,yy,4),(10,54,8),plum,bevel=3)
    b.rod((x-88,yy,146),(x+88,yy,146),3.4,gold,12); b.rod((x-82,yy,24),(x+82,yy,24),2.4,gold,9)
    for i in range(7):
        u=x-66+i*22
        b.tube([(u,yy,142),(u+3,yy,149),(u-2,yy,150)],1,oak,6)
        b.tube([(u-9,yy,134),(u,yy,141),(u+9,yy,134)],1.2,oak,6)
        (shirt if i%3 else dressform)(b,(u,yy,68 if i%3 else 54),2.0,cols[(i*2+1)%6],(gold,milk)[i%2])
    block(r,'ClothesRack',x,yy,184,56,152)
    x,yy=418,-190
    b.rings([(0,34,34),(4,35,35),(28,38,38),(36,36,36),(40,26,26)],[plum,rose,rose,'f39ab0','f39ab0'],30,(x,yy,0))
    b.ball((x,yy,39),(4,4,2),gold,n=10,k=6)
    block(r,'Pouffe',x,yy,76,76,42)
    plant(b,-435,-222,98,'8d4168','62ab6c')
    block(r,'Plant',-435,-222,46,46,98)
    return b

def office_room():
    r='SM_RoomOffice'; green='3d8069'
    b=base_room(r,'f8f4de','8fbfa4','2f6a57',['d6a26c','e2b27c','dcaa74','e8bd8a'],[-438,438],seed=21)
    b.box((0,-86,.9),(170,380,1.8),green,bevel=.6)
    for s in pair: b.box((s*76,-86,1.4),(4,372,1.8),milk,bevel=.5)
    y=desk(b,r,green,'eef0d8','d99a56',300)
    bell(b,-10,y-14,81.5)
    # Two service windows: stamps and papers on the left, a map drawer and pens on the right.
    b.box((-84,y-6,83),(42,32,3),'fffaf0',(0,0,6),.6); b.box((-84,y-6,85),(36,27,2),'fff0c8',(0,0,-5),.5)
    for j in range(3): b.box((-86,y+1-j*6,86.4),(23,1.3,.7),'b7a78f',(0,0,-5),.1)
    b.box((-126,y-4,84.6),(24,19,6),ink,bevel=2); b.box((-126,y-4,88),(19,14,2),'d8574c',bevel=.7)
    b.rings([(82,6,6),(86,6,6),(88,2.7,2.7),(95,2.7,2.7)],['d8574c',oak,oak,oak],14,(-104,y+16,0)); b.ball((-104,y+16,98),(4.4,4.4,4.6),oak,n=12,k=8)
    for i,c in enumerate((gold,'8fb9dd','f3956b')): b.box((58,y+8,85+i*6.6),(48-3*i,32,6),c,(0,0,i*4),1)
    b.rings([(81,7,7),(96,8,8),(96,6,6)],['2f86a8','4fa6c9',ink],16,(112,y-4,0))
    for dx,dy,c in ((-3,1,gold),(2,3,'d8574c'),(3,-3,green)): b.rod((112+dx,y-4+dy,90),(112+dx*2.2,y-4+dy*2,109),1.4,c,7)
    b.box((112,y-27,87),(38,4,13),milk,(-12,0,0),1); b.ball((112,y-29.4,87.6),(4,1,4),'d8574c',n=12,k=6)
    # Clock and apple crest above the desk.
    dial(b,(0,D-2,214),52,'2f6a57')
    b.box((0,D-6,132),(150,9,42),oak,bevel=4); b.box((0,D-11,132),(138,5,31),milk,bevel=2)
    for s in pair: b.ball((s*4.5,D-16,130),(8.4,4,9.4),'e4584c',n=16,k=10); b.leaf((s*20,D-15,122),(s*56,D-15,137),7,'6cb765',.2,(0,-1,0))
    b.leaf((0,D-16,139),(11,D-17,146),4,'5da765',.3,(0,-1,0))
    # Left bay: town records.
    x0=-267
    b.box((x0,D-6,112),(196,8,216),'c98a55',bevel=2)
    for s in pair: b.box((x0+s*96,D-24,110),(9,44,220),oak,bevel=3)
    for k,z in enumerate((6,76,122,168,216)): b.box((x0,D-24,z),(200 if k in (0,4) else 186,46,8),oak if k in (0,4) else rim,bevel=2)
    for i in range(4):
        for j in range(2):
            b.box((x0-69+i*46,D-44,26+j*31),(43,6,28),'eef0d8',bevel=2); b.box((x0-69+i*46,D-48,29+j*31),(17,2,7),gold,bevel=.7)
    rng=random.Random(8); cols=('3d8069','d8574c',gold,'4f7fb5','eef0d8','f3956b')
    for z in (80,126,172):
        x=x0-86
        while x<x0+72:
            q=rng.uniform(9,14); hh=rng.uniform(29,36); c=rng.choice(cols)
            b.box((x+q/2,D-26,z+hh/2),(q-1,30,hh),c,bevel=1.6); b.box((x+q/2,D-41.4,z+hh*.62),(q*.55,1.4,8),milk,bevel=.4)
            x+=q+(18 if rng.random()<.13 else 0)
    block(r,'Records',x0,D-24,204,52,220)
    # Right bay: village map and notices.
    x0=267
    b.box((x0,D-4,168),(198,10,176),oak,bevel=5); b.box((x0,D-9,168),(182,7,160),'e6c08c',bevel=2)
    b.box((x0,D-13,192),(160,3,98),'8fd3df',bevel=1)
    b.ball((x0,D-14,192),(70,2.6,40),'f6dfa2',n=36,k=12,power=.8); b.ball((x0,D-15,193),(62,2.8,34),'9fd08a',n=36,k=12,power=.8)
    b.ball((x0+20,D-17,184),(13,1.8,8),'63b5cf',n=16,k=8)
    b.tube([(x0-50,D-18,188),(x0-20,D-18,196),(x0+10,D-18,204),(x0+46,D-18,198)],1.8,'fff0c8',7)
    for dx,dz,c in ((-38,203,'288c94'),(-14,210,'de813f'),(18,214,'d95739'),(40,206,'497299'),(-30,180,'dc7979'),(44,184,'8668a9')):
        b.box((x0+dx,D-18,dz),(8,3,6),milk,bevel=.5); b.box((x0+dx,D-18,dz+4.4),(7,3.4,7),c,(0,45,0),.6)
    for i,(dx,c) in enumerate(((-66,'fffaf0'),(-32,'ffe39a'),(4,'f9c4c4'),(38,'cfe9d2'),(70,'fffaf0'))):
        b.box((x0+dx,D-13.4,116+(i%2)*3),(27,1.4,33),c,(0,(i-2)*2,0),.4); b.ball((x0+dx,D-15.4,130+(i%2)*3),2.3,('d8574c','4f7fb5')[i%2],n=9,k=6)
        for j in range(3): b.box((x0+dx,D-14.4,121-j*6+(i%2)*3),(17-j*3,.8,1.4),'a89a86',(0,(i-2)*2,0),.1)
    # A parcel shelf and a flag flank the records and the map.
    b.box((438,D-26,26),(104,40,52),'eef0d8',bevel=3); b.box((438,D-26,54),(110,45,7),oak,bevel=2)
    for s in pair: b.box((438+s*25,D-47,27),(45,4,38),green,bevel=2); b.ball((438+s*8,D-50,28),2.4,gold,n=9,k=6)
    for dx,w,h,c in ((-26,34,24,'d9a05e'),(16,40,17,'e6b478'),(20,24,14,'cf9152')):
        z=57.6 if dx!=20 else 74.8
        b.box((438+dx,D-26,z+h/2),(w,28,h),c,bevel=1.5); b.box((438+dx,D-26,z+h/2),(5,28.6,h+.6),'e4584c',bevel=.4)
    block(r,'ParcelShelf',438,D-26,112,48,92)
    b.rod((-438,D-28,0),(-438,D-28,5),20,ink,24); b.rod((-438,D-28,4),(-438,D-28,206),2.8,gold,10); b.ball((-438,D-28,208),5,gold,n=12,k=8)
    for j in range(6):
        u=-434+j*7.6; low=112+j*7
        b.tube([(u,D-30,198-j*3),(u+1,D-33-(j%2)*4,155),(u-1,D-31-(j%2)*3,low)],[4.6,5.4,5.8],(green,'4a937b')[j%2],9)
        b.ball((u-1,D-31-(j%2)*3,low),(6.1,6.1,4.5),gold,n=9,k=6)
    b.ball((-415,D-42,160),(9,2.6,9),milk,n=16,k=8)
    block(r,'Flag',-438,D-28,44,44,210)
    # Writing table with forms, ticket stand and waiting benches.
    x,yy=-330,20
    for s in pair:
        for t in pair: b.box((x+s*78,yy+t*24,35),(9,9,70),oak,bevel=2)
    b.box((x,yy,73),(184,68,8),rim,bevel=3); b.box((x,yy,62),(166,54,12),'eef0d8',bevel=2)
    for i in range(3):
        u=x-56+i*56; b.box((u,yy-8,78),(26,34,2),'fffaf0',(0,0,(i-1)*4),.4); b.box((u,yy-1,79.4),(16,1.4,.7),'a89a86',(0,0,(i-1)*4),.1); b.box((u,yy-8,79.4),(16,1.4,.7),'a89a86',(0,0,(i-1)*4),.1)
        b.rod((u+17,yy-12,78.6),(u+19,yy+4,78.6),1.3,('d8574c','4f7fb5',green)[i],7)
    b.box((x,yy+24,88),(120,10,22),green,bevel=3)
    for i in range(4): b.box((x-42+i*28,yy+22,95),(22,4,24),('ffe39a','fffaf0','cfe9d2','f9c4c4')[i],bevel=.7)
    block(r,'WritingTable',x,yy,184,70,108)
    x,yy=-172,-40
    b.rod((x,yy,0),(x,yy,5),19,ink,24); b.rod((x,yy,4),(x,yy,70),4,gold,12); b.box((x,yy,84),(32,26,34),green,bevel=5)
    b.box((x,yy-13,88),(21,3,13),'fff0c8',bevel=1); b.box((x,yy-15,73),(13,5,4),ink,bevel=1); b.box((x,yy-18,69),(10,1.2,11),'fffaf0',(14,0,0),.2)
    block(r,'TicketStand',x,yy,40,40,102)
    bench(b,r,'BenchBack',330,40,190,'e8a64e',oak)
    bench(b,r,'BenchFront',330,-120,190,'5f9fc0',oak)
    plant(b,-435,-215,106,'cf6a4a')
    block(r,'Plant',-435,-215,46,46,104)
    return b

FRONTS=(museum_front,boutique_front,office_front)
ROOMS=(museum_room,boutique_room,office_room)
