"""Lifelike low-poly fish. Bodies are lofted from real side profiles and painted per vertex with scales and markings.
The nose points to -X, the back to +Z. The origin is the middle of the body."""
import numpy as np
from mathutils import noise
from meshkit import *

RINGS,AROUND=78,44
L=30.                       # Nose to tail root before the species scale.
smooth=lambda a,b,x:(lambda t:t*t*(3-2*t))(min(1,max(0,(x-a)/(b-a))))
def nz(u,v,f=1,k=0): return noise.noise(Vector((u*f*3,v*f,k*7.3)))
def spots(u,v,fu,fv,size,seed=0,chance=1.):
    """1 inside a round spot. Spots sit in a jittered grid."""
    x,y=u*fu,v*fv; best=0
    for i in (-1,0,1):
        for j in (-1,0,1):
            cx,cy=math.floor(x)+i,math.floor(y)+j
            r=random.Random(cx*7919+cy*104729+seed)
            if r.random()>chance: continue
            d=sqrt((x-cx-.2-.6*r.random())**2+(y-cy-.2-.6*r.random())**2)/(size*(.75+.5*r.random()))
            best=max(best,1-smooth(.75,1.1,d))
    return best
def shade3(back,side,belly,v,hi=.55,lo=-.45):
    return mix(side,back,smooth(hi-.45,hi+.2,v)) if v>hi-.45 else mix(belly,side,smooth(lo-.3,lo+.25,v))
def over(c,d,a): return mix(c,d,min(1,max(0,a)))

class Body:
    def __init__(self,profile,power=.86,size=1.,bend=None,blunt=.88,nose=.06):
        t=np.linspace(0,1,601); p=np.array(profile,float); p[0,1:]=np.maximum(p[0,1:],p[1,1:]*blunt); k=np.hanning(47); k/=k.sum()
        def f(i):
            q=np.interp(t,p[:,0],p[:,i]); e=np.concatenate([2*q[0]-q[23:0:-1],q,2*q[-1]-q[-2:-25:-1]]); return np.maximum(np.convolve(e,k,'valid'),.12)
        cap=np.sqrt(np.maximum(0,1-(1-np.minimum(1,t/nose))**2))
        self.top,self.bot,self.wid=[np.maximum(.1,f(i)*cap) for i in (1,2,3)]; self.power=power; self.size=size; self.bend=bend
    def at(self,u):
        i=min(600,max(0,u*600)); a=int(i); b=min(600,a+1); f=i-a
        return [float(q[a]*(1-f)+q[b]*f) for q in (self.top,self.bot,self.wid)]
    def point(self,u,v,s=-1,lift=0):
        t,b,w=self.at(u); y=w*max(0,1-v*v)**(.5*self.power/.86)
        return Vector((-L/2+L*u,s*(y+lift),(t if v>0 else b)*v))

def paint(b,m,color,scale=3,strength=.2,gill=(.235,.045),line=True):
    vs=[];cs=[];fs=[]
    for i in range(RINGS):
        u=(i/(RINGS-1))**1.08
        for j in range(AROUND):
            a=tau*j/AROUND; h=sin(a); q=math.asin(max(-1,min(1,h)))/(pi/2); v=.45*h+.55*q; s=-1 if cos(a)<0 else 1
            p=b.point(u,v,s)
            if abs(abs(h)-1)<1e-6: p.y=0
            g=gill[0]+gill[1]*(1-(v*1.25)**2); d=u-g; edge=abs(v+.08)<.74
            if edge: p.y+=s*.32*smooth(-.09,-.004,d)*(1-smooth(-.004,.012,d))
            c=color(u,v)
            if scale and u>g+.012 and u<.985:
                row=int((v+1)*15); ph=(u*RINGS/scale+(row%2)*.5)%1
                c=tint(c,1+strength*(.45-smooth(.5,.95,ph)-.35*(((v+1)*15)%1>.7)))
            if line and abs(v-.12+.1*sin(u*3))<.035 and u>g+.02: c=tint(c,.76)
            if edge: c=tint(c,1-.5*(1-smooth(0,.014,abs(d))))
            c=tint(c,1+.06*nz(u*4,v*4,2))
            vs.append(p);cs.append(tuple(c))
        if i:
            for j in range(AROUND): fs.append(((i-1)*AROUND+j,(i-1)*AROUND+(j+1)%AROUND,i*AROUND+(j+1)%AROUND,i*AROUND+j))
    fs+=[tuple(reversed(range(AROUND))),tuple(range(len(vs)-AROUND,len(vs)))]
    m.mesh(vs,fs,cs)

def membrane(m,base,tip,color,n=(0,1,0),seg=5,thick=.28,scallop=.07,curve=None):
    """A thin fin with rays. Even columns are rays: thicker, darker and a little longer."""
    n=Vector(n).normalized(); K=len(base); vs=[];cs=[];fs=[]
    for side in (1,-1):
        for k in range(K):
            ray=k%2==0
            for j in range(seg+1):
                t=j/seg; e=t*(1 if ray else 1-scallop)
                p=Vector(base[k]).lerp(Vector(tip[k]),e)
                if curve: p+=curve(k/(K-1),t)
                w=thick*(1.25 if ray else .45)*(1-.8*t)
                vs.append(p+n*side*w); c=color(k/(K-1),t); cs.append(tuple(tint(c,.8 if ray else 1.1)))
    N=K*(seg+1); at=lambda s,k,j:s*N+k*(seg+1)+j
    for s in (0,1):
        for k in range(K-1):
            for j in range(seg):
                q=(at(s,k,j),at(s,k+1,j),at(s,k+1,j+1),at(s,k,j+1)); fs.append(q if s else q[::-1])
    rim=[at(0,0,j) for j in range(seg+1)]+[at(0,k,seg) for k in range(1,K)]+[at(0,K-1,j) for j in range(seg-1,-1,-1)]+[at(0,k,0) for k in range(K-2,0,-1)]
    for a,b in zip(rim,rim[1:]+rim[:1]): fs.append((a,b,b+N,a+N))
    m.mesh(vs,fs,cs)

def back_fin(m,b,u0,u1,h,color,up=1,lean=.5,rays=9,prof=None,spiny=False):
    prof=prof or (lambda t:(.42+.58*smooth(0,.22,t))*(1-.62*smooth(.2,1,t)))
    base=[];tip=[]
    for k in range(rays*2-1):
        t=k/(rays*2-2); u=u0+(u1-u0)*t; a=b.at(u)[0 if up>0 else 1]; x=-L/2+L*u; q=h*prof(t)
        base.append((x,0,up*(a-.5))); tip.append((x+lean*q,0,up*(a+q)))
    membrane(m,base,tip,color,scallop=.24 if spiny else .06)
def tail(m,b,length,height,fork,color,rays=9,splay=0,wave=0,root=None):
    t,bt,_=b.at(1); x=L/2
    for s in ((-1,1) if splay else (0,)):
        base=[];tip=[]
        for k in range(rays*2-1):
            q=k/(rays-1)-1; r=length*((1-fork)+fork*abs(q)**1.5) if fork>=0 else length*(1+fork*q*q)
            z=q*(t if q>0 else bt); base.append((x-1.1,s*.2,z*.92)); tip.append((x+r,s*splay*length*(.5+.5*abs(q)),q*height+(z*.2)))
        n=(0,1,0) if not s else (-.25,s,.0)
        membrane(m,base,tip,color,n=n,seg=6,scallop=.05,curve=(lambda p,t:Vector((0,wave*sin(p*9+t*4)*t,-abs(wave)*t*t*1.5))) if wave else None)
def side_fin(m,b,u,v,length,width,color,down=.35,out=.55,rays=5,pair=(-1,1)):
    for s in pair:
        o=b.point(u,v,s,-.2); base=[];tip=[]
        for k in range(rays*2-1):
            q=k/(rays-1)-1; base.append(o+Vector((.25*abs(q),0,q*width*.24)))
            r=length*(1-.24*q*q); d=Vector((1,s*out,-down+q*width/length*.62)).normalized(); tip.append(o+d*r)
        membrane(m,base,tip,color,n=(-out,s,0),seg=4,thick=.22)
def eye(m,b,u,v,r,iris='D9B45A',pupil='14141C',bulge=.45,pair=(-1,1)):
    for s in pair:
        p=b.point(u,v,s); n=Vector((-.12,s,.06)).normalized(); q=n.to_track_quat('Z','Y')
        m.rings([(-r*.6,r*1.16,r*1.16),(r*.12,r*1.12,r*1.12),(r*.3,r*.94,r*.94)],tint(iris,.35),18,p,q)
        m.rings([(r*.1,r*.96,r*.96),(r*(.2+bulge*.45),r*.86,r*.86),(r*(.27+bulge*.62),r*.62,r*.62),(r*(.29+bulge*.68),r*.56,r*.56),(r*(.3+bulge*.8),r*.3,r*.3),(r*(.31+bulge*.84),r*.05,r*.05)],
            [tint(iris,.7),iris,tint(iris,1.25),pupil,pupil,pupil],20,p,q)
        m.ball(p+n*r*(.3+bulge*.74)+Vector((-r*.26,0,r*.3)),(r*.16,r*.1,r*.16),'FFFFFF',n=7,k=5)
def mouth(m,b,u,v,c='3A2A2A',r=.17,start=.004,v0=-.1):
    for s in (-1,1): m.tube([b.point(start+(u-start)*t,v0+(v-v0)*t,s,.03) for t in (0,.3,.65,1)],[r,r,r,r*.5],c,6)
def barbel(m,b,u,v,path,c,r=.28):
    for s in (-1,1):
        o=b.point(u,v,s); m.tube([o]+[o+Vector((x,s*y,z)) for x,y,z in path],[r*(1-.8*k/len(path)) for k in range(len(path)+1)],c,7)
def flat(c,tipc=None,rim=None): 
    def f(k,t):
        q=over(c,tipc,smooth(.2,1,t)) if tipc else lin(c)
        return over(q,rim,smooth(.72,.86,t)) if rim else q
    return f
def dotted(c,d,fu,fv,size,seed=3): return lambda k,t:over(c,d,spots(k,t,fu,fv,size,seed))
def finish(m,b,length=44,lift=0):
    if b.bend: m.vertices=[b.bend(Vector(v)) for v in m.vertices]
    x0,x1=min(v[0] for v in m.vertices),max(v[0] for v in m.vertices); k=length/(x1-x0); c=(x0+x1)/2
    m.vertices=[Vector(((v[0]-c)*k,v[1]*k,v[2]*k+lift)) for v in m.vertices]; return m
def new(n): return Shape('SM_'+n)

SLIM=[(0,.5,.5,.4),(.05,1.5,1.3,1.1),(.14,2.6,2.4,1.9),(.26,3.5,3.4,2.5),(.42,4.1,4.1,2.7),(.6,3.6,3.7,2.3),(.78,2.4,2.4,1.4),(.92,1.5,1.5,.75),(1,1.6,1.6,.5)]
def slim(h=1,w=1): return [(u,t*h,b*h,q*w) for u,t,b,q in SLIM]
def deep(front=1.,h=1.,w=1.,root=1.7): return [(0,.5,.6,.45),(.05,2.2*front,1.7,1.2),(.13,4.4*front,3.2,2.0),(.25,6.6*h,5.2*h,2.7*w),(.4,7.6*h,6.6*h,3.0*w),(.56,6.8*h,6.2*h,2.7*w),(.74,4.2*h,3.9*h,1.7*w),(.9,root,root,.8),(1,root,root,.5)]

def trout(name='Trout',salmon=False):
    b=Body(slim(1.02 if not salmon else 1.08)); m=new(name)
    def c(u,v):
        q=shade3('4C5B3A','B9B79A','F2EDE2',v,.5) if not salmon else shade3('3C5566','B9C6CB','F3F3EE',v,.42)
        if not salmon: q=over(q,'D8606E',.72*(1-smooth(.1,.3,abs(v-.05)))*smooth(.06,.2,u)); q=over(q,'1F2320',.95*spots(u,v,24,9,.3,1,.8)*smooth(-.25,.05,v))
        else: q=over(q,'E8A79A',.25*(1-smooth(.1,.4,abs(v+.1)))); q=over(q,'20272C',.9*spots(u,v,17,7,.27,4,.6)*smooth(.15,.35,v))
        return q
    paint(b,m,c,2,.16)
    f='8E8A5C' if not salmon else '6E8089'; d='23261E'
    back_fin(m,b,.42,.58,3.6,dotted(f,d,7,4,.27) if not salmon else flat(f),lean=.55); back_fin(m,b,.8,.84,1.5,flat(f),lean=1.1,rays=3)
    back_fin(m,b,.7,.81,2.8,flat('C98B72' if not salmon else 'A9B0B0','F1E3D3'),-1,.5,6); tail(m,b,6,5.4,.3 if not salmon else .42,dotted(f,d,8,4,.27,9) if not salmon else flat(f,'55646C'))
    side_fin(m,b,.27,-.62,4.6,3,flat('C98B72' if not salmon else 'A9B0B0')); side_fin(m,b,.52,-.86,3.2,2.2,flat('D49A80' if not salmon else 'C2C6C4'),.6,.3)
    eye(m,b,.115,.25,.85,'D8B960'); mouth(m,b,.13,-.28); return finish(m,b)
def salmon(): return trout('Salmon',True)
def bass():
    b=Body([(0,.7,.9,.6),(.05,1.9,2.1,1.5),(.14,3.3,3.5,2.3),(.27,4.8,4.7,2.9),(.42,5.3,5.2,3.0),(.6,4.5,4.4,2.5),(.78,2.7,2.7,1.5),(.92,1.8,1.8,.8),(1,1.9,1.9,.5)]); m=new('Bass')
    def c(u,v):
        q=shade3('3E5230','8FA05E','EFEAD2',v,.5); band=.05+.12*nz(u*5,3,2)
        q=over(q,'222E1E',.85*(1-smooth(.1,.24,abs(v-band+.02)-.1*nz(u*9,1,2)))*smooth(.16,.3,u)); return over(q,'2C3B22',.5*smooth(.1,.4,nz(u*5,v*3,2))*smooth(.2,.4,v))
    paint(b,m,c,3,.2); f='5D6D41'
    back_fin(m,b,.33,.52,2.6,flat(f,'7E8B58'),rays=8,spiny=True,lean=.4); back_fin(m,b,.54,.74,3.5,flat(f,'7E8B58'),lean=.5); back_fin(m,b,.66,.79,2.8,flat(f),-1,.5,7)
    tail(m,b,5.6,5.6,.22,flat(f,'46542F')); side_fin(m,b,.3,-.35,4.4,3.2,flat('9A9C66')); side_fin(m,b,.34,-.86,3.6,2.4,flat('B9B283'),.55,.3)
    eye(m,b,.13,.38,.9,'C9A13F'); mouth(m,b,.15,-.38,r=.24,v0=0); return finish(m,b)
def mandarin():
    b=Body([(0,.5,.8,.5),(.05,1.5,1.7,1.2),(.14,3.1,3.1,2),(.24,5.2,4.4,2.6),(.38,6.1,5.1,2.8),(.56,5.3,4.6,2.4),(.76,3,2.8,1.4),(.91,1.7,1.7,.75),(1,1.8,1.8,.5)]); m=new('Mandarin')
    def c(u,v):
        q=shade3('8A6A2E','D6AE4C','F4E7BE',v,.6); s=spots(u,v,12,8.5,.44,8); r=spots(u,v,12,8.5,.27,8)
        q=over(q,'3B2818',.95*s*smooth(-.75,-.4,v)); q=over(q,'6F4A22',.55*r)
        return over(q,'3B2818',.8*(1-smooth(.03,.09,abs(v-.28-(u-.1)*.3)))*(1-smooth(.2,.25,u)))
    paint(b,m,c,2,.13); f=dotted('C99C42','4A321C',9,4,.36)
    back_fin(m,b,.27,.58,3,f,rays=11,spiny=True,lean=.35); back_fin(m,b,.6,.78,3.7,f,lean=.45); back_fin(m,b,.67,.79,3.1,f,-1,.45,7); tail(m,b,5.4,5,-.18,f)
    side_fin(m,b,.29,-.35,4.6,3.6,flat('D9B25A')); side_fin(m,b,.32,-.88,3.8,2.4,f,.6,.3); eye(m,b,.135,.42,.85,'B8842F'); mouth(m,b,.15,-.3,r=.22,v0=.05); return finish(m,b)
def pike():
    b=Body([(0,.45,.45,.75),(.06,.8,.75,1.15),(.13,1.2,1.1,1.25),(.2,1.9,1.8,1.5),(.3,2.5,2.5,1.8),(.5,2.8,2.9,1.9),(.7,2.6,2.6,1.6),(.84,1.6,1.6,.95),(.94,1.1,1.1,.6),(1,1.2,1.2,.4)],blunt=.6); m=new('Pike')
    def c(u,v): q=shade3('38472A','6E8443','EFE9CB',v,.55,-.5); return over(q,'E2DB9A',.9*spots(u*1.0,v,20,5.4,.33,5)*smooth(-.6,-.35,v)*smooth(.2,.27,u))
    paint(b,m,c,2,.14,(.24,.03)); f=dotted('A4793F','3E2A18',7,4,.32)
    back_fin(m,b,.72,.85,3,f,lean=.5,rays=8); back_fin(m,b,.74,.85,2.7,f,-1,.5,7); tail(m,b,4.4,4.2,.4,f); side_fin(m,b,.27,-.7,2.9,1.9,flat('B98A4C')); side_fin(m,b,.52,-.9,2.4,1.7,flat('B98A4C'),.5,.3)
    eye(m,b,.145,.62,.6,'E0C04F'); mouth(m,b,.13,-.05,r=.15,v0=0); return finish(m,b,47)
def bluegill():
    b=Body(deep(1.05,1.12)); m=new('Bluegill')
    def c(u,v):
        q=shade3('33453C','6F8464','E99A3C',v,.55,-.35); q=over(q,'2B3A3A',.55*smooth(.25,.75,sin(u*58))*smooth(-.45,-.1,v)*smooth(.28,.36,u)); q=over(q,'3E86B4',.75*(1-smooth(.05,.22,u))*(1-smooth(-.15,.1,v)))
        q=over(q,'E8752B',.7*(1-smooth(.2,.42,u))*(1-smooth(-.6,-.35,v))); return over(q,'12161C',1-smooth(.022,.034,sqrt((u-.275)**2+((v-.12)*.16)**2)))
    paint(b,m,c,3,.2); f='4B5E50'
    back_fin(m,b,.32,.56,2.8,flat(f,'6D7F66'),rays=10,spiny=True); back_fin(m,b,.57,.78,4,flat(f,'2E3B38'),lean=.6); back_fin(m,b,.58,.79,3.6,flat('8A7A4C',f),-1,.6); tail(m,b,5.8,5.4,.25,flat(f,'33443F'))
    side_fin(m,b,.31,-.2,6,3,flat('B8A35E')); side_fin(m,b,.36,-.9,4.2,2.4,flat('D98B42'),.6,.25); eye(m,b,.125,.3,1.05,'A85B2C'); mouth(m,b,.06,-.2); return finish(m,b,41)
def goldfish():
    b=Body([(0,.6,.7,.5),(.06,3.3,2.9,2.3),(.16,5.0,4.5,3.2),(.3,5.7,5.5,3.7),(.45,6.1,6.2,3.9),(.62,5.1,5.2,3.1),(.8,2.9,2.9,1.6),(.93,1.7,1.7,.8),(1,1.8,1.8,.6)]); m=new('Goldfish')
    c=lambda u,v:over(shade3('E2541B','F58A2A','FFD98E',v,.6,-.4),'FFF1D6',.5*smooth(.2,.5,nz(u*3,v*2,1,5))*(1-smooth(-.2,.2,v)))
    paint(b,m,c,4,.24); f=flat('F27A24','FFD9A2')
    back_fin(m,b,.33,.66,5.2,f,rays=11,lean=.5); back_fin(m,b,.72,.82,3.4,f,-1,.8,5); tail(m,b,12,7.4,.5,f,10,.34,.7)
    side_fin(m,b,.29,-.5,5,3.2,f); side_fin(m,b,.46,-.9,4.6,3,f,.7,.35); eye(m,b,.13,.22,1.05,'E8B24A'); mouth(m,b,.05,-.3); return finish(m,b,43)
def guppy():
    b=Body(slim(.92,1.05)); m=new('Guppy')
    def c(u,v):
        q=shade3('6E8478','A9BDB4','E9EDE2',v,.5); q=over(q,'1D9FC4',smooth(.42,.62,u)*.9); q=over(q,'F0682E',.9*spots(u,v,7,2.4,.4,12)*smooth(.3,.42,u)); return over(q,'16202C',.95*(1-smooth(.02,.035,sqrt((u-.5)**2+((v-.1)*.12)**2))))
    paint(b,m,c,3,.16)
    def f(k,t): q=over('2FA9CF','F47A2C',smooth(-.1,.35,nz(k*3,t*4,1.6,2))); q=over(q,'1A2440',.9*spots(k,t,9,6,.3,21)); return over(q,'FFD65A',.8*smooth(.86,1,t))
    back_fin(m,b,.5,.66,6,f,lean=1.1,rays=7); back_fin(m,b,.62,.7,2.2,flat('9DB4AA'),-1,.9,4); tail(m,b,17,11.5,-.12,f,14,0,.5); side_fin(m,b,.29,-.2,3.8,2.6,flat('B9CCC4')); side_fin(m,b,.45,-.9,2.6,1.6,flat('B9CCC4'),.7,.3)
    eye(m,b,.1,.3,.95,'CFC58A'); mouth(m,b,.04,.1); return finish(m,b,40)
def loach():
    b=Body([(0,.5,.6,.6),(.05,1.1,1.05,1.0),(.14,1.5,1.4,1.3),(.35,1.8,1.7,1.45),(.6,1.7,1.6,1.3),(.85,1.4,1.4,.8),(1,1.35,1.35,.45)],bend=lambda p:Vector((p.x,p.y+1.5*sin(p.x*.23),p.z+.55*cos(p.x*.2)))); m=new('Loach')
    def c(u,v): q=shade3('7A6038','BC9C62','F1E2BC',v,.45,-.4); return over(over(q,'463522',.8*smooth(.05,.3,nz(u*10,v*2.4,2,3))*smooth(-.35,0,v)),'2C2118',(1-smooth(.02,.05,abs(u-.965)))*smooth(.1,.4,v))
    paint(b,m,c,0,0,(.15,.02),False); f=dotted('B79A66','5A452A',7,4,.28)
    back_fin(m,b,.52,.62,2.1,f,rays=5); back_fin(m,b,.74,.81,1.6,f,-1,rays=4); tail(m,b,3.6,2,-.2,f,7); side_fin(m,b,.17,-.6,2.4,1.5,flat('C9AE79')); side_fin(m,b,.54,-.9,1.6,1.1,flat('C9AE79'),.6,.3)
    eye(m,b,.085,.6,.36,'A58A4C'); mouth(m,b,.04,-.5)
    for u,v,q in ((.012,-.2,(-1.6,.8,-1)),(.02,-.4,(-1,1.4,-1.6)),(.03,-.5,(-.1,1.5,-1.8))): barbel(m,b,u,v,[(q[0]*.5,q[1]*.6,q[2]*.4),q],'9A7C4C',.17)
    return finish(m,b,46)
def catfish():
    b=Body([(0,.8,.7,1.5),(.05,1.6,1.4,2.7),(.14,2.6,2.6,3.4),(.26,3.3,3.7,3.2),(.38,3.3,3.6,2.5),(.6,2.7,2.7,1.6),(.8,2.0,2.0,.95),(1,1.3,1.3,.4)],1.0); m=new('Catfish')
    def c(u,v): q=shade3('2F3430','59604F','DDD7BF',v,.4,-.55); return over(q,'20241F',.6*smooth(.05,.35,nz(u*5,v*2,2,9))*smooth(-.4,0,v))
    paint(b,m,c,0,0,(.2,.04),False); f=flat('4A5045','383D35')
    back_fin(m,b,.31,.37,2.7,f,rays=4); back_fin(m,b,.42,.97,2.5,f,-1,.35,20,lambda t:.75+.25*sin(pi*t)); tail(m,b,3.6,2.5,-.18,f,7); side_fin(m,b,.24,-.55,3.8,2.6,f,.2,.8); side_fin(m,b,.38,-.92,2,1.4,f,.6,.35)
    eye(m,b,.085,.66,.42,'B09A4E'); mouth(m,b,.085,-.25,r=.26,v0=-.1)
    barbel(m,b,.045,.05,[(-2,2.4,.6),(-1.2,5.4,.2),(2.6,8.2,-1.4),(6.4,9.6,-2.6)],'3C413A',.36); barbel(m,b,.06,-.7,[(-1,1,-1.6),(.2,2.2,-3)],'8A8671',.24); return finish(m,b,47)
def eel():
    def bend(p):
        x=(p.x+L/2)/L; return Vector((p.x*1.0,p.y+3.4*sin(x*tau*1.15+.4)*smooth(.02,.25,x),p.z*.95))
    b=Body([(0,.35,.4,.5),(.04,.75,.75,.8),(.1,1.05,1.05,.98),(.3,1.2,1.2,1.05),(.6,1.15,1.15,.95),(.85,.85,.85,.55),(1,.35,.35,.15)],1.0,bend=bend); m=new('Eel')
    paint(b,m,lambda u,v:over(shade3('343A2C','6B6A44','EFE6BE',v,.25,-.35),'262A20',.35*smooth(.1,.4,nz(u*9,v*2,2))),0,0,(.12,.012),False); f=flat('545638','3C4030')
    even=lambda t:.35+.65*smooth(0,.12,t); back_fin(m,b,.3,.995,.85,f,1,.3,26,even); back_fin(m,b,.42,.995,.75,f,-1,.3,22,even); tail(m,b,1.5,.8,-.5,f,5); side_fin(m,b,.135,-.1,1.7,1.3,flat('6E6C48'),.05,.5)
    eye(m,b,.045,.42,.27,'C2A24C'); mouth(m,b,.075,-.2,r=.09); return finish(m,b,50)
def clown():
    b=Body([(0,.6,.6,.5),(.05,2.9,2.5,1.8),(.15,4.6,4.2,2.5),(.3,5.4,5.1,2.9),(.46,5.5,5.4,2.9),(.64,4.5,4.4,2.3),(.82,2.7,2.7,1.3),(1,2.3,2.3,.55)]); m=new('Clown')
    def band(u,v):
        w=[abs(u-.215+.03*v*v)-.042,abs(u-.525+.055*(1-abs(v))-.02)-.052,abs(u-.885)-.036]; return min(w)
    def c(u,v): q=shade3('DE5312','F5751C','FFA63E',v,.6,-.4); d=band(u,v); return over(over(q,'17151A',1-smooth(.012,.02,d)),'FFFDF4',1-smooth(-.004,.004,d))
    paint(b,m,c,3,.12,(.235,.03),False); f=lambda k,t:over(over('F4771F','17151A',smooth(.7,.78,t)),'FFF6E8',.9*smooth(.93,.96,t))
    back_fin(m,b,.27,.52,2.3,f,rays=9,lean=.35); back_fin(m,b,.54,.78,3.6,f,lean=.5); back_fin(m,b,.58,.78,3.3,f,-1,.5); tail(m,b,5.4,4.3,-.2,f); side_fin(m,b,.3,-.25,4.8,4.6,f,.15); side_fin(m,b,.36,-.92,3.4,2.4,f,.6,.25)
    eye(m,b,.12,.28,.95,'E88A2A'); mouth(m,b,.055,-.35,'7A2C10'); return finish(m,b,40)
def angel():
    b=Body([(0,.5,.6,.4),(.045,1.5,1.5,.9),(.12,4.1,3.3,1.7),(.25,7.0,6.0,2.4),(.42,8.2,7.4,2.6),(.6,8.0,7.3,2.3),(.78,6.0,5.4,1.6),(.92,2.6,2.6,.85),(1,2.2,2.2,.5)]); m=new('Angel')
    def c(u,v):
        q=over('F6B21C','FFD23A',smooth(-.4,.5,v)); q=over(q,'F08A1A',.6*(1-smooth(-.75,-.4,v))*(1-smooth(.2,.4,u)))
        k=(u-.25-.05*(1-v*v)+.03*v)*9.2; w=abs((k%1)-.5); on=smooth(.26,.29,u-.04*(1-v*v))*(1-smooth(.9,.92,u))
        q=over(q,'1C2348',on*(1-smooth(.23,.3,w))); q=over(q,'DCE8F4',on*(1-smooth(.1,.16,w)))
        e=abs(u-.135-.025*v); return over(over(q,'2B4FA8',(1-smooth(.024,.034,e))*smooth(-.1,.1,v)),'1A2140',(1-smooth(.012,.02,e))*smooth(-.1,.1,v))
    paint(b,m,c,2,.08,(.23,.03),False); d=lambda k,t:over(over('F6B21C','1C2348',smooth(.45,.7,k)),'3D66C8',.8*smooth(.82,.95,t)); a=lambda k,t:over('2B3F96','D9A62C',smooth(.35,.5,(t*4)%1)*.65)
    back_fin(m,b,.34,.88,2.6,d,rays=15,lean=.55,prof=lambda t:.45+.8*smooth(.1,.85,t)); back_fin(m,b,.5,.88,2.8,a,-1,.55,11,lambda t:.5+.7*smooth(0,.7,t)); tail(m,b,4.8,4.4,-.12,flat('FFCB2E','F6A81C')); side_fin(m,b,.29,-.12,4.4,2.8,flat('FFD75E')); side_fin(m,b,.33,-.93,4.8,1.8,flat('F9BE2C'),.6,.2)
    eye(m,b,.115,.36,.8,'F3C64C'); mouth(m,b,.025,-.3,'8A4A12'); return finish(m,b,40)
def tang():
    b=Body([(0,.5,.6,.4),(.04,1.7,1.4,.9),(.12,4.0,3.2,1.6),(.26,6.4,5.6,2.2),(.44,7.0,6.4,2.3),(.62,6.0,5.6,1.9),(.8,3.5,3.3,1.1),(.93,1.6,1.6,.6),(1,1.6,1.6,.45)]); m=new('Tang')
    def c(u,v):
        q=over('1F5FE0','2E7BF2',smooth(-.4,.4,v)); d=(1-smooth(.05,.12,abs(v-.5+.25*(u-.3)**2)))*smooth(.13,.18,u); lo=(1-smooth(.05,.12,abs(v-.02-.25*sin((u-.3)*5))))*smooth(.34,.4,u); e=smooth(.66,.74,u)*(1-smooth(.55,.7,abs(v)))
        q=over(q,'0E1330',max(d,lo,e)); return over(q,'FFD21E',smooth(.86,.99,u+.0)*(1-smooth(.1,.5,abs(v)+(1-u)*4)))
    paint(b,m,c,2,.1,(.2,.03),False); f=lambda k,t:over('2468E6','0E1330',smooth(.72,.86,t)); g=lambda k,t:over('FFD21E','0E1330',smooth(.86,.95,abs(k-.5)*2))
    ev=lambda t:.55+.45*smooth(0,.3,t)-.15*smooth(.8,1,t); back_fin(m,b,.2,.88,2.2,f,1,.45,17,ev); back_fin(m,b,.42,.88,2,f,-1,.45,13,ev); tail(m,b,5,5.2,.3,g); side_fin(m,b,.27,-.12,4.4,2.6,flat('2E7BF2','FFD21E')); side_fin(m,b,.3,-.94,2.6,1.4,flat('2468E6'),.6,.2)
    eye(m,b,.115,.42,.72,'3A5FBE'); mouth(m,b,.025,-.3,'10204E'); return finish(m,b,40)
def puffer():
    b=Body([(0,.8,.8,1),(.05,3.1,2.9,3.1),(.14,4.7,4.7,4.6),(.25,6,6.6,5.7),(.37,6.6,8,6.1),(.5,6.1,7.6,5.7),(.64,4.4,5.3,4),(.8,2.3,2.4,1.9),(.92,1.4,1.4,.9),(1,1.4,1.4,.6)],.95); m=new('Puffer')
    def c(u,v): q=shade3('6B5A2E','B99A4C','FBF6E8',v,.32,-.12); return over(q,'33281A',.92*spots(u,v,12,5.4,.4,6)*smooth(-.02,.18,v))
    paint(b,m,c,0,0,(.27,.015),False); f=flat('E2B94E','F3D77E')
    r=random.Random(5)
    for i in range(110):
        u,v,s=r.uniform(.2,.74),r.uniform(-.95,.75),r.choice((-1,1)); p=b.point(u,v,s); n=Vector((.25,p.y/36,p.z/40)).normalized(); m.tube([p-n*.2,p+n*.85],[.24,.03],'FFF9E6' if v<.05 else '8E7638',5)
    back_fin(m,b,.7,.79,3,f,rays=5); back_fin(m,b,.72,.8,2.7,f,-1,rays=5); tail(m,b,4.8,3,-.15,f,7); side_fin(m,b,.36,-.02,3.6,3.8,f,.05,.7)
    eye(m,b,.15,.5,1.25,'6FB0A0',bulge=.6); m.ball(b.point(.0,0,1)*1+Vector((-.1,-1,-.1)),(.5,1.1,.75),'F2DFC0',n=14,k=8); m.ball((-L/2-.5,0,-.1),(.22,.75,.16),'5A3A2A',n=10,k=6); return finish(m,b,38,1.5)
def bream():
    b=Body([(0,.5,.8,.5),(.05,2.4,1.9,1.3),(.13,5.2,3.4,2.1),(.25,7.2,5,2.7),(.4,7.2,5.7,2.9),(.57,5.8,5,2.5),(.76,3.4,3.1,1.5),(.91,1.6,1.6,.75),(1,1.6,1.6,.5)]); m=new('Bream')
    def c(u,v): q=shade3('C93A3E','EE8A7E','FBE9E2',v,.5,-.35); q=over(q,'3FA9E0',.95*spots(u,v,26,8,.2,3,.55)*smooth(-.1,.15,v)*smooth(.22,.3,u)); return over(q,'9FC4DC',.5*(1-smooth(.04,.1,abs(v-.62)))*(1-smooth(.12,.2,u)))
    paint(b,m,c,3,.18); f='E0655C'
    back_fin(m,b,.27,.8,3.1,flat(f,'F0A090'),rays=16,spiny=True,lean=.45,prof=lambda t:.55+.5*sin(pi*min(1,t*1.2))-.2*t); back_fin(m,b,.62,.8,2.6,flat(f,'F0A090'),-1,.5,8); tail(m,b,7,6.2,.5,lambda k,t:over(over(f,'F0A090',t*.6),'3A2A34',smooth(.88,.97,t)))
    side_fin(m,b,.29,-.45,7.4,2.6,flat('F2A497'),.2); side_fin(m,b,.34,-.92,4.4,2.2,flat('EE8A7E'),.6,.25); eye(m,b,.14,.36,1.0,'E9C158'); mouth(m,b,.075,-.4,'8E3A38'); return finish(m,b,43)
def flounder():
    b=Body([(0,.5,.5,.4),(.05,2.2,2.2,.8),(.14,5.1,5.1,1.2),(.3,7.7,7.7,1.5),(.48,8.0,8.0,1.55),(.66,6.1,6.1,1.25),(.84,2.8,2.8,.8),(.94,1.6,1.6,.55),(1,1.7,1.7,.4)],.7); m=new('Flounder')
    def c(u,v): q=mix('7A6442','A58A5C',.5+nz(u*4,v*3,1.6)); q=over(q,'45372A',.85*spots(u,v,12,6,.36,2,.8)); return over(q,'EFE3C0',.75*spots(u,v,17,8,.24,13,.6))
    paint(b,m,c,2,.12,(.21,.03)); f=dotted('8F774E','4A3B2B',18,3,.3); ev=lambda t:.35+.65*sin(pi*min(1,t*1.1+.05))
    back_fin(m,b,.1,.9,2.8,f,1,.35,26,ev); back_fin(m,b,.25,.9,2.8,f,-1,.35,22,ev); tail(m,b,4.8,3.6,-.18,f); side_fin(m,b,.27,-.05,3.4,2.4,flat('A58A5C'),.1,.6,5,(-1,))
    eye(m,b,.105,.42,.62,'C7A24E',bulge=.9,pair=(-1,)); eye(m,b,.085,-.05,.62,'C7A24E',bulge=.9,pair=(-1,)); mouth(m,b,.05,-.55,r=.2,v0=-.3)
    # Blind side is white; the fish rests on it, propped a little towards the viewer.
    for i,v in enumerate(m.vertices):
        if v[1]>.1: m.colors[i]=lin('F4EFE2')
    finish(m,b,46); q=rot((-62,0,0)); m.vertices=[q@v for v in m.vertices]; return m
def minnow():
    b=Body(slim(.84,.85)); m=new('Minnow')
    def c(u,v): q=shade3('3F6B62','C6D3D2','F7F8F4',v,.5); q=over(q,'2C7F96',.55*(1-smooth(.06,.16,abs(v-.3)))*smooth(.2,.35,u)); return over(q,'F0966E',.6*smooth(.3,.7,sin(u*46+v*2))*(1-smooth(.2,.45,abs(v+.1)))*smooth(.32,.45,u)*(1-smooth(.8,.9,u)))
    paint(b,m,c,2,.15); f=flat('B9BFA6','E5E2CC')
    back_fin(m,b,.44,.55,3.2,f,rays=6); back_fin(m,b,.64,.78,4,flat('E2A37C','F3D2B4'),-1,.6,7); tail(m,b,6,4.8,.55,f); side_fin(m,b,.26,-.6,3.8,2.2,f); side_fin(m,b,.47,-.9,2.8,1.8,f,.6,.3); eye(m,b,.095,.18,.85,'E3DCC0'); mouth(m,b,.05,-.15); return finish(m,b,38)
def carp():
    b=Body([(0,.6,.7,.5),(.05,2.9,2.4,1.9),(.14,4.7,3.8,2.5),(.27,5.9,4.9,2.9),(.41,6.5,5.5,3.1),(.58,5.5,4.9,2.7),(.77,3.1,3,1.6),(.91,1.8,1.8,.85),(1,1.9,1.9,.5)]); m=new('Carp')
    paint(b,m,lambda u,v:shade3('4C4A2A','A08B4A','EADFB4',v,.5,-.45),4,.36); f=flat('6E6440','8A7C50')
    back_fin(m,b,.36,.7,3.6,f,rays=13,lean=.4); back_fin(m,b,.7,.79,2.8,f,-1,rays=6); tail(m,b,6.4,5.8,.4,f); side_fin(m,b,.28,-.62,4.4,3,f); side_fin(m,b,.42,-.9,3.8,2.6,f,.6,.3); eye(m,b,.12,.28,.85,'C39A45'); mouth(m,b,.045,-.3); return finish(m,b,42)
def koi():
    b=Body([(0,.7,.8,.7),(.05,2.4,2.2,2),(.14,3.6,3.5,2.6),(.28,4.3,4.4,3),(.44,4.8,4.9,3.1),(.62,4.1,4.1,2.6),(.8,2.6,2.6,1.5),(.92,1.8,1.8,.85),(1,1.9,1.9,.5)]); m=new('Koi')
    def c(u,v):
        q=shade3('F6F0E2','FBF7EE','FFFDF8',v); r=max(1-sqrt(((u-a)/w)**2+((v-h)/k)**2)+.35*nz(u*6,v*2,2,4) for a,h,w,k in ((.12,.8,.09,.75),(.36,.8,.13,.95),(.62,.7,.1,.9),(.84,.8,.07,.8)))
        q=over(q,'D9391E',smooth(.0,.1,r)); return over(q,'1D1C22',.95*smooth(.36,.42,nz(u*5,v*1.7,2,11))*smooth(-.1,.1,v))
    paint(b,m,c,4,.13); f=flat('F8F1E4','FFFFFF'); h=lambda k,t:over('F8F1E4','E05A36',.8*(1-smooth(.2,.55,t)))
    back_fin(m,b,.36,.68,3.6,h,rays=12,lean=.45); back_fin(m,b,.71,.79,2.9,f,-1,rays=5); tail(m,b,6.8,5.8,.42,h); side_fin(m,b,.26,-.6,5,3.8,f,.25,.75); side_fin(m,b,.46,-.9,3.4,2.4,f,.6,.35)
    eye(m,b,.115,.3,.72,'CFC3A0'); mouth(m,b,.045,-.35,'B4776A'); barbel(m,b,.03,-.3,[(-.5,.5,-1),(-.1,1,-2)],'F2D9C4',.2); return finish(m,b,45)
FISH=[minnow,carp,koi,trout,salmon,bass,mandarin,pike,bluegill,goldfish,guppy,loach,catfish,eel,clown,angel,tang,puffer,bream,flounder]
