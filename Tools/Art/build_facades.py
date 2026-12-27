"""Address-specific roof colours and a vacant hall. No freestanding shop fittings."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from houses import house, mill, window, door, porthole
from meshkit import *

def acorn(name,colors):
    ob=mill()
    ob.name='SM_'+name+'House'
    swatches=['a55337','de813f','fcbf4f','eb963c','bb5a36','c96532','e68a34','ffdfac','f8c589','25807a']
    mapping={lin(k):lin(v) for k,v in zip(swatches,colors)}
    ob.colors=[mapping.get(c,c) for c in ob.colors]
    return ob

def cottage(name,colors):
    ob=house(False,colors)
    ob.name='SM_'+name+'House'
    return ob

def hall():
    ob=Shape('SM_HallFront')
    oak='955239'
    milk='ffefc9'
    enamel='317c79'
    ob.box((0,0,133),(585,348,267),'ffd998',bevel=11)
    ob.box((0,0,25),(589,358,49),'92766a',bevel=8)
    ob.box((0,0,50),(592,361,13),oak,bevel=4)
    for s in [-1,1]:
        for t in [-1,1]:
            ob.box((282*s,169*t,138),(24,28,274),oak,bevel=5)
        ob.box((73*s,-178,132),(17,13,256),oak,bevel=3)
        window(ob,s*177,-176,139,146,136,False)
        side=Shape('side')
        window(side,0,0,135,171,117,False)
        ob.place(side,(s*294,0,0),(0,0,s*90))
    door(ob,0,-178,12,enamel,True)
    # A broad hipped roof, a ridge ventilator and a glazed clerestory.
    ob.box((0,0,256),(650,427,25),oak,bevel=9)
    ob.box((0,0,272),(661,431,19),milk,bevel=8)
    for j in range(6):
        w=661-48*j
        d=442-48*j
        ob.box((0,0,285+19*j),(w,d,29),['b8553e','c35b3b','d66b43','dc6843','e7744d','e9794f'][j],bevel=14)
    for s in [-1,1]:
        for t in [-1,1]:
            ob.rod((s*318,t*207,288),(s*173,t*62,391),12,'a14b33',10)
    ob.box((0,0,407),(330,123,59),milk,bevel=7)
    ob.box((0,-63,410),(306,9,42),'85d1d3',bevel=3)
    for j in range(-4,5):
        ob.box((j*37,-68,410),(6,7,45),milk,bevel=2)
    ob.box((0,0,448),(368,157,25),oak,bevel=9)
    ob.box((0,0,461),(344,136,16),'d65e41',bevel=6)
    for side in [-1,1]:
        for j in range(7):
            x=side*(94+j*28)
            shade=milk if j%2 else '4b9c91'
            ob.box((x,-200,232),(29,78,9),shade,(16,0,0),3)
            ob.box((x,-236,215),(28.4,10,21),shade,bevel=4)
    ob.box((0,-197,225),(155,67,13),oak,bevel=4)
    # Push the dormer forward so the round frame clears every row of the roof.
    ob.rod((0,-104,326),(0,-223,326),44,oak,32)
    porthole(ob,(0,-224,326),40)
    return ob

reset()
facades=[
    cottage('Nari',('fff4d4','dc7979','7cb79f','c75264')),
    cottage('Toto',('ebf5df','497299','ca6344','599fbe')),
    acorn('Bomi',('ab592f','df8030','ffd449','fcb53a','a75637','903d22','d28e22','fff4c3','ffe093','b76432')),
    acorn('Lumi',('644067','8668a9','bb9bdf','9980c3','755594','674c87','8970ae','ffe3eb','ecbdd4','5375b0')),
    hall()]
for i,facade in enumerate(facades):
    export(facade,'Object/Building',((i-2)*643,0,0))
save('Facades')
