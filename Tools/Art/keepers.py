"""Two-heads-tall keepers of the village facilities. Joints and pivots match residents.py."""
from residents import *

def dab(shape,x,z,rx,rz,c,power=1.,start=0,both=True,turn=0,soft=.35):
    """Paint a soft ellipse on the front of a dense head. No geometry is added."""
    for i in range(start,len(shape.vertices)):
        v=shape.vertices[i]
        if v[1]>-4: continue
        for s in (sides if both else (1,)):
            dx=v[0]-s*x; dz=v[2]-z
            a=radians(turn*s)
            u=(dx*cos(a)+dz*sin(a))/rx; w=(dz*cos(a)-dx*sin(a))/rz
            d=(u*u+w*w)**.5
            f=min(1,max(0,(1+soft-d)/(2*soft)))
            if f: shape.colors[i]=mix(shape.colors[i],c,f*power)

def shade(shape,test,c,amount=1.):
    for i,v in enumerate(shape.vertices):
        f=min(1,max(0,test(v)))*amount
        if f: shape.colors[i]=mix(shape.colors[i],c,f)

def puffs(b,p,s,r,count,c,seed=1,keep=None,n=11,k=7):
    """A cluster of curls on an ellipsoid. Reads as fluff from the gameplay camera."""
    rng=random.Random(seed)
    for i in range(count):
        z=1-2*(i+.5)/count
        a=i*2.39996+rng.uniform(-.12,.12)
        w=sqrt(1-z*z)
        d=Vector((w*cos(a),w*sin(a),z))
        q=Vector(p)+Vector((d.x*s[0],d.y*s[1],d.z*s[2]))
        if keep and not keep(q): continue
        g=r*rng.uniform(.88,1.14)
        b.ball(q,(g,g,g*.95),tint(c,rng.uniform(.93,1.03)+.05*d.z),n=n,k=k,gradient=.09)

def bent(arm,i,c,cuff,hand):
    """Forearm raised to hold a prop. Same shoulder pivot as the resting sleeve."""
    arm.pill((i*19,0,67),(i*30,-3,52),10.3,c,power=.79)
    arm.pill((i*30,-3,52),(i*27,-15,49),8.8,c)
    arm.rod((i*28,-13,49),(i*27,-18,49.5),9.4,cuff,16)
    arm.ball((i*25.5,-23,50.5),(8.6,8.4,8.8),hand,n=16,k=10)
    arm.ball((i*20,-27,53),(4.2,4,4.2),hand,n=10,k=7)

def curve(path,values,steps=4):
    """Catmull-Rom resampling for tails, brows and smiles. Returns points and blended values."""
    pts=[Vector(p) for p in path]; out=[]; vals=[]
    last=len(pts)-1
    for i in range(last):
        a,b,c,d=pts[max(0,i-1)],pts[i],pts[i+1],pts[min(last,i+2)]
        for k in range(steps):
            t=k/steps
            out.append(.5*((2*b)+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
            u,v=values[i],values[i+1]
            vals.append(u*(1-t)+v*t if isinstance(u,(int,float)) else mix(u,v,t))
    return out+[pts[-1]],vals+[values[-1] if isinstance(values[-1],(int,float)) else lin(values[-1])]

def swoop(b,path,radii,colors,n=14):
    pts,rs=curve(path,radii); _,cs=curve(path,colors)
    b.tube(pts,rs,cs,n)

def brows(head,x,y,z,c,r=1.35):
    for i in sides:
        pts,_=curve([(i*(x-5.6),y-.6,z-.2),(i*(x-1),y+.4,z+2),(i*(x+5.8),y+3.6,z+.2)],[0,0,0],5)
        head.tube(pts,[r*(.62+.5*sin(pi*(.12+.8*k/(len(pts)-1)))) for k in range(len(pts))],c,8)

def bow(b,p,w,c,knot,h=None):
    h=h or w*.62
    x,y,z=p
    for s in sides:
        b.ball((x+s*w*.55,y,z),(w*.52,w*.2,h*.62),c,(0,s*-12,0),n=14,k=9,power=.8)
        b.ball((x+s*w*.62,y-w*.13,z),(w*.26,w*.12,h*.24),tint(c,.78),(0,s*-12,0),n=10,k=6)
    b.ball((x,y-w*.1,z),(w*.22,w*.2,h*.36),knot,n=12,k=8)

def collar(b,c):
    b.rings([(73,20,16.5),(76,19.5,16.5),(80,16,14),(83,14,13)],[tint(c,.8),c,c,tint(c,.94)],24)
    for s in sides: b.leaf((s*3,-16,79),(s*15,-18.6,68),5.6,c,.16,(0,-1,.3))

def paw(leg,x,c,toe,sock=None):
    leg.pill((x,0,34),(x,0,9),8.7,c)
    if sock: leg.rod((x,0,17),(x,0,21),9.6,sock,16)
    leg.ball((x,-3.5,8.6),(11.4,14.8,8.6),toe,power=.8,n=18,k=11)
    for j in (-1,1): leg.tube([(x+j*3.8,-17.6,8.5),(x+j*3.8,-17.2,5)],.75,tint(toe,.6),6)

def shoe(leg,x,c,trim_c,sock):
    leg.rod((x,0,14),(x,0,37),8.2,sock,16)
    leg.rings([(0,10,14,0,-4),(2,11.8,16,0,-4),(4.6,11.9,16.2,0,-4),(6,11.3,15.4,0,-4),
               (11,10.8,13.6,0,-3),(14.5,9.8,10.6),(16,8.8,9)],['4c2f33',trim_c,trim_c,c,c,c,tint(c,.65)],18,(x,0,0),power=.88)

def catmouth(head,y,z,c=espresso,r=.95,w=1.):
    for i in sides:
        pts,_=curve([(0,y,z+2.2),(i*2*w,y-.3,z-.1),(i*5*w,y-.1,z-.7),(i*7.8*w,y+.6,z+.9),(i*9.6*w,y+1.3,z+3.6)],[0]*5,3)
        head.tube(pts,r,c,8)
    head.rod((0,y-.2,z+2),(0,y-.4,z+5.4),r*.85,c,8)

def vest(body,c,shirt,trim_c,button):
    top(body,c,trim_c)
    # Open V of the shirt, piping and three buttons.
    for i,(z,w) in enumerate([(71,9.4),(65,7.2),(59,4.7),(54,2.5)]):
        body.ball((0,-17.6-.35*i,z),(w,2.5,4.6),shirt,n=14,k=8)
    for s in sides:
        body.tube([(s*13.6,-14.6,76),(s*10,-19,68),(s*5.4,-20.7,59),(s*.6,-21.2,50.5)],1.25,trim_c,8)
        body.ball((s*14,-17.4,42),(6.2,1.7,1.5),trim_c,(0,0,s*14),n=10,k=6)
    for z in (46.5,40): body.ball((0,-21,z),(2,1.3,2),button,n=12,k=7)
    body.box((0,19.3,46),(23,2.4,3.6),trim_c,bevel=1)
    body.hoop((0,20.8,46),(3.4,3.2),.95,button,(90,0,0),14,6)

def meerkat(char):
    fur='dfa56a'; pale='ffe9c6'; dark='6a4033'; wine='a43c46'; shirt='fff4da'; gold='f3b63c'
    body=char.part('Body')
    vest(body,wine,shirt,gold,yolk)
    collar(body,shirt)
    bow(body,(0,-19.5,74),11,'2b8a84','63c7b4')
    # Trousers, a round of keys and the coin purse for home loans.
    body.ball((0,0,32.5),(20,16,6.6),'5a4452',power=.72,n=22,k=11)
    body.hoop((0,0,31.5),(20.4,16.4),1.5,'3b2a38',n=28)
    body.hoop((17,-17.5,33.5),(4.3,4.3),.9,gold,(90,0,32),16,6)
    for j,(x,z) in enumerate([(13.5,27),(17.5,25),(21.4,27.4)]):
        body.rod((x,-18.6+(x-13)*.32,z+4),(x,-18.8+(x-13)*.32,z-4),.95,(gold,'c9d6d8',gold)[j],7)
        body.box((x+1.6,-18.8+(x-13)*.32,z-3),(3,1.3,1.6),(gold,'c9d6d8',gold)[j],bevel=.3)
    for i,side in zip(sides,'LR'):
        leg=char.part('Leg'+side,(i*12,0,34))
        shoe(leg,i*12,'7b4a34','f2dcae','5a4452')
    arm=char.part('ArmL',(-19,0,67))
    bent(arm,-1,shirt,gold,fur)
    # The contract board faces outward so its house is readable during a talk.
    board=Shape('board')
    board.box((0,0,0),(27,2.4,34),'8c5434',bevel=1.1)
    board.box((0,-1.7,-1),(22.6,1.2,28),'fffaf0',bevel=.5)
    board.box((0,-2.2,15.4),(11,2.8,4.4),gold,bevel=1)
    board.box((0,-2.6,1.2),(9,.8,7),'ef7f5c',bevel=.3)
    board.mesh([(-7,-3.3,4.6),(7,-3.3,4.6),(0,-3.3,10.4)],[(0,1,2)],'2b8a84',False)
    board.box((0,-3.1,.2),(2.8,.6,4.8),'fff0c8',bevel=.2)
    for j in range(2): board.box((-1.6*j,-2.5,-6-j*3.4),(15-3.2*j,.6,1.3),'b7a78f',bevel=.2)
    board.ball((7,-2.7,-10.6),(2.7,.7,2.7),'e4584c',n=12,k=6)
    arm.place(board,(-15.5,-30,54.5),(-14,0,-10))
    sleeve(char.part('ArmR',(19,0,67)),1,shirt,gold,fur)
    head=char.part('Head',(0,0,78))
    head.ball((0,0,118),(44,39,43),fur,n=104,k=62,power=.9,gradient=.07)
    dab(head,0,101,31,20,pale,1,both=False)
    dab(head,27,109,12,14,pale,.9)
    dab(head,0,141,8,17,'c98650',.75,both=False,soft=.6)
    dab(head,18.6,116.4,12.8,14.8,'5b362c',1,turn=-24,soft=.1)
    shade(head,lambda v:(v[1]-6)/22,'c98a52',.8)
    for i in sides:
        # Low, small ears are the clearest difference from the cats.
        head.ball((i*43,3,131),(8.4,7,11),dark,(0,i*20,0),n=18,k=12)
        head.ball((i*44.5,-2.4,130.5),(4.7,3.2,7),'9d6a55',(0,i*20,0),n=14,k=9)
        head.ball((i*7,-36.6,101.5),(9.4,4.4,6.8),'fff3dc',n=18,k=10)
    brows(head,18,-36.4,136.5,dark)
    head.ball((0,-41.6,107),(5,2.9,3.4),'43272b',n=16,k=9)
    head.ball((-1.4,-44,108.4),(1.2,.6,.7),'b98a85',n=8,k=5)
    catmouth(head,-41.2,99.4)
    cheeks(head,29,-31,103,'f28c6d')
    for x,z,w,a in [(-7,163,4,-24),(0,167,4.6,0),(7,162,4,26)]:
        head.ball((x,-7,z),(w,4,9),'c98650',(8,a,0),n=12,k=8)
    # A pencil rests above the right ear.
    head.rod((41.5,-24,137),(46,12,143),2.1,'f4b93c',8)
    head.rod((41,-28,136.3),(41.5,-24,137),1.3,'ffe0b0',8)
    head.rod((46,12,143),(46.6,16,143.7),2.3,'ef7f7a',8)
    eyes(char.part('Eyes',(0,0,116)),18,-37.6,116,6.5,8.9,'c27a2c')
    tail=char.part('Tail',(0,15,37))
    swoop(tail,[(0,14,36),(7,27,31),(20,37,34),(31,40,46),(36,38,62),(37,35,78),(34,33,90)],
              [6,5.8,5.4,5,4.7,4.4,3.6],[fur,fur,fur,fur,tint(fur,.9),dark,dark],14)
    tail.ball((33.4,32.6,91),(3.8,3.8,4.6),dark,n=12,k=8)

def beaver(char):
    fur='9a5c3a'; pale='f3cfa0'; dark='5a3428'; navy='34507d'; shirt='fff4da'; gold='f3b63c'
    body=char.part('Body')
    vest(body,navy,shirt,'5f86b8',gold)
    collar(body,shirt)
    bow(body,(0,-19.5,74),11,gold,'fbd978')
    body.ball((0,0,31.5),(21.4,17,6.6),fur,power=.76,n=22,k=11)
    body.box((13.5,-19.6,63),(7.4,1.6,4.6),'f7e6b4',(0,0,14),.5)
    body.ball((13.5,-20.8,63),(1.6,.6,1.6),'3aa59a',n=10,k=6)
    for i,side in zip(sides,'LR'):
        leg=char.part('Leg'+side,(i*12,0,34))
        paw(leg,i*12,fur,dark)
    sleeve(char.part('ArmL',(-19,0,67)),-1,navy,shirt,fur)
    arm=char.part('ArmR',(19,0,67))
    bent(arm,1,navy,shirt,fur)
    glass=Shape('glass')
    glass.rod((0,0,-15),(0,0,-2),2.5,'8c5434',12)
    glass.rod((0,0,-3),(0,0,0),2.9,gold,12)
    glass.hoop((0,0,10.4),(10.4,10.4),1.9,gold,(90,0,0),28,8)
    glass.rod((0,-.5,10.4),(0,.5,10.4),9.6,'bfe8ec',26)
    glass.box((-3,-.9,13),(2,.7,8),'f3fffb',(0,34,0),.3)
    arm.place(glass,(22,-31,58),(-10,16,-8))
    head=char.part('Head',(0,0,77))
    head.ball((0,0,116),(50.5,40.5,41),fur,n=72,k=44,power=.88,gradient=.08)
    dab(head,0,97,25,17,pale,1,both=False)
    dab(head,19,117,14,15,'b97a50',.75)
    shade(head,lambda v:(v[2]-139)/12,'7d472f',.85)
    for i in sides:
        head.ball((i*37,3,151),(10.6,7.6,10.8),fur,(0,i*24,0),n=18,k=12)
        head.ball((i*37.4,-2.8,151),(6.2,3.2,6.6),'d98f77',(0,i*24,0),n=14,k=9)
        head.ball((i*10.4,-35.8,100),(12.6,6,9),pale,n=20,k=11)
        for j in range(3): head.ball((i*(11+j%2*5),-41.8+(j%2)*1.1,98+j*2.2),(.75,.5,.75),'b9825b',n=7,k=5)
    brows(head,19,-37.6,134.5,dark,1.6)
    # Two short front teeth sit under the smile. The face stays flat.
    for i in sides: head.box((i*2.65,-41,90.6),(4.9,2.4,8.4),'fffdf2',bevel=.9)
    head.ball((0,-42.6,107.4),(6.4,3.4,4.3),'42272a',n=18,k=10)
    head.ball((-1.8,-45.4,109),(1.5,.7,.9),'b98a85',n=8,k=5)
    catmouth(head,-42.2,97.2,w=1.12,r=1.15)
    cheeks(head,32,-30.6,103,'ef8068')
    puffs(head,(0,-14,155),(12,8,5),6.6,9,'7d472f',4)
    for i in sides:
        head.hoop((i*19,-41.6,116),(12.4,12.6),1.45,gold,(90,0,i*21),30,8)
        head.tube([(i*30.8,-37,117),(i*41,-25,119),(i*47,-8,120)],1.2,gold,7)
    head.tube([(-7.6,-45.6,117),(0,-46.4,119),(7.6,-45.6,117)],1.3,gold,7)
    eyes(char.part('Eyes',(0,0,116)),19,-38.4,116,6.5,8.7,'6b4326')
    tail=char.part('Tail',(0,15,37))
    tail.pill((0,13,36),(0,25,31),7.4,fur)
    paddle=Shape('paddle')
    paddle.ball((0,0,0),(18.5,4.6,27),dark,n=30,k=20,power=.86,gradient=.05)
    for a in (-1,1):
        for j in range(-3,4):
            pts=[]
            for t in range(-9,10):
                u=t/9*24; x=u*.7+j*8.4; z=a*u*.86
                e=1-(abs(x)/17.2)**2.3-(abs(z)/25.4)**2.3
                if e>0: pts.append((x,3.6*e**.42+.75,z))
            if len(pts)>2: paddle.tube(pts,.62,'8a5745',6)
    tail.place(paddle,(0,38,37.5),(-24,0,0))

def poodle(char):
    fur='fff3e2'; curl='fffaf1'; skin_c='ffe7d3'; rose='e0607f'; deep='a93a5e'; lace='fff7ea'; gold='f3b63c'
    body=char.part('Body')
    body.rings([(28,31,23),(29,32.6,24),(33,32,23.6),(44,26,20),(56,22,18),(68,23,18),(75,18,15.5),(79,13,12)],
               [lace,lace,rose,rose,rose,rose,rose,deep],30)
    for j in range(16):
        a=tau*j/16
        body.ball((31.6*cos(a),23.2*sin(a),29.6),(5.4,5,3.4),lace,n=10,k=6)
    body.hoop((0,0,54),(22.6,18.6),2.1,deep,n=30)
    body.ball((0,-19,42),(12,3.4,8.6),lace,power=.56,n=18,k=10)
    body.tube([(-6,-22.6,45),(0,-22.9,45),(6,-22.6,45)],.8,'f3b8c4',6)
    # Scissors in the apron pocket.
    for s in sides: body.hoop((s*2.7,-22.5,51.5),(2.5,2.9),.85,'5fb6b0',(90,0,0),14,6)
    collar(body,lace)
    # Measuring tape with evenly spaced marks.
    for s,low in ((-1,39),(1,46)):
        path=[(s*8,15,77),(s*16.5,8,79),(s*18,-6,77),(s*14.4,-17.8,69),(s*14.2,-21,58),(s*15,-21.6,low)]
        body.tube(path,2.15,yolk,8)
        for j in range(5):
            z=66-j*(66-low)/5
            body.box((s*14.4,-22.6+max(0,z-60)*.34,z),(4,1.1,.9),'7a4a3a',bevel=.2)
        body.box((s*15,-21.7,low-1),(5.4,2.8,2.6),'c9d6d8',bevel=.5)
    for i,side in zip(sides,'LR'):
        leg=char.part('Leg'+side,(i*12,0,34))
        leg.pill((i*12,0,34),(i*12,0,8),7.2,skin_c)
        puffs(leg,(i*12,0,17),(7.4,7.4,4.6),5.6,15,curl,8+i)
        leg.ball((i*12,-4,6.6),(10,13.6,6.6),deep,power=.84,n=18,k=10)
        leg.tube([(i*12-6,-12,11),(i*12,-13.4,11.6),(i*12+6,-12,11)],1.2,lace,7)
        arm=char.part('Arm'+side,(i*19,0,67))
        arm.ball((i*21,0,66),(10.6,10.2,10.4),rose,n=18,k=11)
        arm.hoop((i*25,-1,60),(8.4,8.4),1.7,lace,(0,i*-38,0),20,7)
        arm.pill((i*25,-1,60),(i*32,-3,47),6.8,skin_c)
        puffs(arm,(i*31.4,-2.6,48),(5.6,5.6,4),4.9,13,curl,5+i)
        arm.ball((i*34,-5,39.6),(8,8.2,8.4),skin_c,n=16,k=10)
        arm.ball((i*30,-10.6,42),4.1,skin_c,n=10,k=7)
    arm=char.parts[-1][0]
    arm.ball((37.6,-8.6,49),(5.4,5.2,4.6),'5fb6b0',n=14,k=8)
    for x,y,c in ((35.4,-12.4,'e4584c'),(39,-13,gold),(41.4,-9.6,'fffaf1')):
        arm.rod((37.6,-8.6,50),(x,y,55),.5,'c9d6d8',6)
        arm.ball((x,y,55.4),1.5,c,n=8,k=6)
    head=char.part('Head',(0,0,77))
    head.ball((0,0,114),(43.5,38.5,38.5),skin_c,n=48,k=32,power=.92,gradient=.05)
    for i in sides:
        head.ball((i*7.6,-36.6,101),(10,4.8,7.4),'fffaf2',n=18,k=10)
        # Long curled ears hang beside the cheeks without hiding them.
        puffs(head,(i*47,3,121),(8,11,12),8.8,18,curl,20+i)
        puffs(head,(i*50.5,2,100),(10,12,14),9.6,24,curl,30+i)
    brows(head,17.4,-36,129.6,'9b6f63',1.2)
    puffs(head,(0,5,145),(33,29,15),12.8,50,curl,3,lambda q:q.z>132)
    puffs(head,(0,3,157),(19,18,9),11.4,24,curl,6,lambda q:q.z>152)
    puffs(head,(0,22,126),(33,17,28),11.8,42,curl,9,lambda q:q.y>14)
    head.ball((0,-42.4,106.4),(5.2,3,3.6),'43272b',n=16,k=9)
    head.ball((-1.5,-44.9,107.9),(1.3,.6,.7),'b98a85',n=8,k=5)
    catmouth(head,-42,98.4)
    head.ball((0,-41.9,96.4),(2.6,1.4,2.2),'f0808a',n=12,k=7)
    cheeks(head,26.6,-31.6,102,'f99aa3')
    bow(head,(28,-27,147),16,rose,gold,11)
    eyes(char.part('Eyes',(0,0,115)),17.2,-37.4,115,6.3,9,'7b4a74',True)
    tail=char.part('Tail',(0,15,37))
    swoop(tail,[(0,15,38),(2,28,44),(3,34,56),(3,35,66)],[4.6,4.2,3.8,3.6],[skin_c]*4,12)
    puffs(tail,(3,35,71),(7.6,7.6,7.6),7,20,curl,14)

def siamese(char):
    fur='fff0d9'; seal='6e4a42'; dark='4d3236'; green='3d7f63'; lime='9ed08c'; shirt='fffaf0'; gold='f3b63c'
    body=char.part('Body')
    vest(body,green,shirt,'78b58f',gold)
    collar(body,shirt)
    # Town-office neckerchief, name plate and epaulette tabs.
    body.leaf((0,-18.6,75),(0,-23.2,55),4.8,'ec8e3c',.2,(0,-1,0))
    body.ball((0,-20.2,74),(4,2.8,3.4),'f7a94f',n=12,k=8)
    body.box((13.8,-19.3,62.5),(10.4,1.7,5.6),'fffaf0',(0,0,14),.6)
    body.box((13.8,-20.4,63.4),(6.6,.6,1.1),green,(0,0,14),.2)
    body.box((13.8,-20.4,61.3),(4.6,.6,.9),'b7a78f',(0,0,14),.2)
    body.ball((0,0,32.5),(20,16,6.6),'35586a',power=.72,n=22,k=11)
    for i,side in zip(sides,'LR'):
        leg=char.part('Leg'+side,(i*12,0,34))
        leg.rod((i*12,0,20),(i*12,0,37),9.3,'35586a',18)
        leg.rod((i*12,0,19),(i*12,0,22),9.9,'50798a',18)
        paw(leg,i*12,seal,dark)
    arm=char.part('ArmL',(-19,0,67))
    bent(arm,-1,green,shirt,dark)
    # A folder of village papers is tucked under the arm.
    file=Shape('file')
    file.box((0,1,0),(25,3.4,31),'f6b84d',bevel=1)
    file.box((1,-1.2,1.4),(22,1.2,29),'fffaf0',bevel=.4)
    file.box((0,-2.4,-1.6),(25,1.6,28),'ffd077',bevel=.7)
    file.ball((0,-3.6,-1),(5,.8,5),'e4584c',n=16,k=7)
    file.ball((0,-4.2,-1),(3.4,.6,3.4),'fff0d0',n=14,k=6)
    arm.place(file,(-16,-30,54),(-12,0,-12))
    arm=char.part('ArmR',(19,0,67))
    bent(arm,1,green,shirt,dark)
    stamp=Shape('stamp')
    stamp.ball((0,0,13),(4.6,4.6,4.8),'c8643f',n=14,k=9)
    stamp.rings([(-2,6.6,6.6),(1,6.8,6.8),(3,3,3),(10,2.6,2.6)],['8c5434','b7713f','b7713f','c8643f'],16)
    stamp.rod((0,0,-4.6),(0,0,-2),6.2,'e4584c',16)
    arm.place(stamp,(22,-31.6,53),(-8,6,0))
    head=char.part('Head',(0,0,77))
    head.ball((0,0,116),(49,40,41),fur,n=80,k=52,power=.89,gradient=.05)
    # Seal points fade from the nose. Both blue eyes sit at the edge of the mask.
    dab(head,0,106,24,22,seal,.95,both=False,soft=.42)
    dab(head,0,125,8,17,seal,.55,both=False,soft=.7)
    shade(head,lambda v:(v[2]-141)/16*max(0,(abs(v[0])-10)/22),seal,.75)
    for i in sides:
        ear=Shape('ear')
        ear.rings([(0,20,12),(16,15.4,10),(33,7.4,6),(41,3.4,3),(42.4,1.2,1.2)],[seal,seal,dark,dark,dark],18)
        ear.rings([(4,12,2),(16,8.4,2),(29,3.2,1),(33,1,1)],'d08a83',14,(0,-9.7,0),(-9,0,0))
        head.place(ear,(i*30.5,0,136),(-1,i*22,0))
        head.ball((i*6.8,-37,101.4),(9.4,4.6,6.6),'8a6156',n=18,k=10)
        for j in range(2):
            head.tube([(i*30,-31.6,102-j*5),(i*43,-26.4,103-j*6),(i*54,-21,106-j*9.4)],[1.1,.95,.5],dark,7)
    brows(head,19.4,-36.4,132.6,seal,1.35)
    head.ball((0,-41.6,107),(4.5,2.6,3),'f0a097',n=14,k=8)
    catmouth(head,-41.4,99.2,'2f1a20',1.15)
    cheeks(head,31,-30.6,104,'f6a08f')
    eyes(char.part('Eyes',(0,0,116)),19.4,-37.6,116,6.9,8.9,'2f86dd')
    tail=char.part('Tail',(0,15,37))
    swoop(tail,[(0,15,37),(-9,30,36),(-25,38,40),(-37,38,52),(-42,36,66),(-40,33,80),(-33,31,88)],
              [6,5.8,5.6,5.4,5.2,5,4.2],[fur,mix(fur,seal,.4),seal,seal,dark,dark,dark],14)
    tail.ball((-32.4,30.8,88.6),(4.3,4.3,4.4),dark,n=12,k=8)

CAST=[('Duri',meerkat),('Beodeul',beaver),('Bogeul',poodle),('Syami',siamese)]
