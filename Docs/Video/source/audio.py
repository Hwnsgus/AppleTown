"""Original background tune and cues. Everything is synthesised here or by Tools/Art/make_sfx.py."""
import numpy as np,json,wave,sys
SR=44100;BPM=100;B=60/BPM
W=sys.argv[-1]; PLAN=json.load(open(W+'/plan.json',encoding='utf8')); AUD='D:/git/AppleTown/ArtSource/Audio/S_%s.wav'
hz=lambda m:440*2**((m-69)/12)
def wav(n):
    with wave.open(AUD%n) as w: return np.frombuffer(w.readframes(w.getnframes()),np.int16)/32768
def pluck(m,l,rng,bright=.5):
    N=int(SR/hz(m)); buf=rng.uniform(-1,1,N); buf=np.convolve(np.r_[buf,buf,buf],np.ones(5)/5,'same')[N:2*N]
    n=int(l*SR); out=np.empty(n+N); k=0
    while k<n: out[k:k+N]=buf; k+=N; buf=.4975*(buf+np.roll(buf,1))
    return out[:n]*np.minimum(1,(n-np.arange(n))/900)
def bell(m,l):
    t=np.arange(int(l*SR))/SR; f=hz(m)
    return (np.sin(2*np.pi*f*t)*np.exp(-5*t)+.35*np.sin(2*np.pi*f*3.93*t)*np.exp(-16*t)+.15*np.sin(2*np.pi*f*2*t)*np.exp(-7*t))*np.minimum(1,t/.003)*np.minimum(1,(l-t)/.02)
def bass(m,l):
    t=np.arange(int(l*SR))/SR; f=hz(m); return (np.sin(2*np.pi*f*t)+.3*np.sin(4*np.pi*f*t))*np.exp(-2.6*t)*np.minimum(1,t/.006)*np.minimum(1,(l-t)/.03)
CH={'I':(0,4,7),'vi':(9,12,16),'IV':(5,9,12),'V':(7,11,14),'ii':(2,5,9),'iii':(4,7,11)}
PRO=[['I','vi','IV','V'],['I','iii','IV','V'],['IV','V','iii','vi'],['I','V','vi','IV'],['I','IV','ii','V'],['vi','IV','I','V']]
for ei,(ep,shots) in enumerate(PLAN.items()):
    if ep=='ep7': ei=7
    rng=np.random.default_rng(40+ei); beats=sum(s['b'] for s in shots); n=int(beats*B*SR); L=np.zeros(n+SR*3); Rr=np.zeros(n+SR*3)
    key=[60,62,65,60,67-12+0,62,60,65][ei]; prog=PRO[ei%6]; bars=int(np.ceil(beats/4))
    def put(beat,s,v,pan=0.):
        i=int(beat*B*SR); 
        if i>=n: return
        L[i:i+len(s)]+=s[:len(L)-i]*v*(1-max(0,pan)); Rr[i:i+len(s)]+=s[:len(L)-i]*v*(1+min(0,pan))
    motif=[(0,2),(1,4),(1.5,3),(2,2),(3,0)]; motifs=[[(0,2),(.5,3),(1,4),(2,2)],[(0,4),(1,3),(1.5,2),(2.5,1),(3,2)],[(0,0),(.5,1),(1,2),(2,4),(3,3)],[(0,2),(1,2),(1.5,1),(2,0)],[(0,3),(1,4),(2,5),(3,4)]]
    scale=[0,2,4,7,9,12,14]
    for b in range(bars):
        c=CH['I'] if b==bars-1 else CH[prog[b%4]]; t0=b*4
        for o,up in ((0,0),(1,0),(1.5,1),(2.5,1),(3,0),(3.5,1)):
            for j,m in enumerate(c if not up else c[::-1]): put(t0+o+j*.022,pluck(key+m,1.1,rng),.11 if up else .15,-.25)
            if b==bars-1 and o>=1: break
        put(t0,bass(key-24+c[0]%12,1.),.30)
        if b<bars-1: put(t0+2,bass(key-24+(c[2])%12,.8),.24)
        if b>=1 and b<bars-1:
            for o in np.arange(0,4,.5):
                k=int(.05*SR); s=np.diff(rng.uniform(-1,1,k+1))*np.exp(-np.arange(k)/SR*70); put(t0+o,s,.05 if o%1 else .03,.35)
            for o in (0,2):
                t=np.arange(int(.18*SR))/SR; put(t0+o,np.sin(2*np.pi*(52*t+3.2*(1-np.exp(-t*38))))*np.exp(-t*20),.34)
            for o in (1,3):
                k=int(.12*SR); s=rng.uniform(-1,1,k)*np.exp(-np.arange(k)/SR*42); s=s-np.convolve(s,np.ones(9)/9,'same'); put(t0+o,s,.09,.1)
        if b==bars-1: put(t0,bell(key+12,2.2),.16,.2); put(t0+.5,bell(key+16,2),.13,.2); put(t0+1,bell(key+24,1.8),.12,.2)
        elif b%8!=0 or b==0:
            m=motifs[(b%4+ei+(b//8))%5] if b%2 else motifs[(ei+b//4)%5]
            for o,d in m:
                note=key+12+min((scale[d]+k for k in (0,)),key=abs); 
                if o==0: note=key+12+min((x%12+q for x in c for q in (0,12)),key=lambda v:abs(v-scale[d]))
                put(t0+o,bell(note,1.3),.17,.2)
    # light echo
    e=int(.75*B*SR); L[e:]+=.16*Rr[:-e]; Rr[e:]+=.16*L[:-e]
    bg=np.stack([L,Rr])[:,:n]; bg*=.42/np.abs(bg).max(); t=0
    for s in shots:
        for name,off in [(s.get('sfx'),0)]+list(s.get('more') or []):
            if not name: continue
            w=wav(name); i=int((t*B+off)*SR); w=w[:max(0,n-i)]; bg[:,i:i+len(w)]+=w*(.42 if off==0 else .3)
        t+=s['b']
    f=int(.9*SR); bg[:,-f:]*=np.linspace(1,0,f)**1.5
    bg=np.tanh(bg*1.35); bg*=.86/np.abs(bg).max(); rms=20*np.log10(np.sqrt((bg**2).mean()))
    with wave.open(f'{W}/{ep}.wav','wb') as w: w.setparams((2,2,SR,0,'NONE','NONE')); w.writeframes((bg.T*32767).astype('<i2').tobytes())
    print('AUD',ep,round(n/SR,2),'rms',round(rms,1))
