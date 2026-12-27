"""Original sound effects made from filtered noise, modal taps and pitch envelopes. No samples."""
from math import sin, pi, exp, tanh
import random, wave, array
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEST = ROOT/'ArtSource'/'Audio'
DEST.mkdir(exist_ok=True,parents=True)
SR=44100
rng=random.Random(188)
U=rng.uniform
sounds={}
def tone(start,length,hz,vol,decay=4.,bend=0.,attack=.003,wood=False):
    for i in range(int(length*SR)):
        t=i/SR
        phase=2*pi*(hz*t+bend*.043*(1-exp(-t/.043)))
        env=min(1,t/attack)*exp(-decay*t/length)*min(1,(length-t)*100)
        osc=sin(phase)+.21*sin(phase*2.003)+.095*sin(phase*3.995)
        if wood: osc+=.28*sin(phase*1.528)+.17*sin(phase*2.735)*exp(-t*70)
        out[int(start*SR)+i]+=vol*env*osc

def noise(start,length,vol,low,high,attack=.05):
    a=b=0
    kl,kh=(1-exp(-2*pi*f/SR) for f in (low,high))
    for i in range(int(length*SR)):
        t=i/SR
        env=min(1,t/attack)*exp(-3.3*t/length)*min(1,(length-t)*100)
        v=U(-1,1)
        a+=kl*(v-a); b+=kh*(v-b)
        out[int(start*SR)+i]+=vol*env*(b-a)

def splash(start,vol):
    noise(start,.3,.72*vol,300,6100,.008)
    noise(start+.03,.43,.48*vol,1300,8200,.066)
    for _ in range(18):
        t=U(.01,.3)
        hz=U(470,1780)
        tone(start+t,U(.056,.16),hz,U(.04,.17)*vol,5,-hz*.52)
    tone(start,.154,294,.28*vol,3,-166)

def pcm(buf):
    return array.array('h',(int(32766*max(-1,min(1,val))) for val in buf)).tobytes()
def write(file,buf):
    with wave.open(str(file),'wb') as w:
        w.setparams((1,2,SR,0,'NONE','NONE'))
        w.writeframes(pcm(buf))
def finish(name,level):
    last=len(out)-1
    while last>4 and abs(out[last])<.00003: last-=1
    mx=max(map(abs,out))
    assert mx>.001
    buf=[level*tanh(1.6*x/mx) for x in out[:last+32]]
    sounds[name]=buf
    write(DEST/('S_'+name+'.wav'),buf)

out=[0.]*SR
for j,level in enumerate((1,.93,.65,.38)):
    start=j*.134
    tone(start,.175,127+j*17,.21*level,bend=70,wood=True)
    noise(start,.29,.63*level,650,5300,.033)
    for _ in range(24):
        noise(start+U(.004,.17),U(.013,.073),U(.045,.24)*level,1350,9700,.003)
finish('Leaves',.49)
out=[0.]*SR
tone(0,.166,145,.72,5,144,wood=True)
tone(.009,.152,340,.29,4,122)
noise(0,.11,.58,120,3900,.002)
tone(.128,.088,220,.18,5,78,wood=True)
finish('Land',.4)

for name,notes,volume in [('Pickup',[660,988,1318.5],.41),('Catch',[493.88,739.99,987.77,1244.51,1480],.43),
                          ('Bag',[370,554.37],.29),('Equip',[587.33,880],.38),('Chat',[440,493.88],.27),
                          ('Bite',[1046.5,1318.5],.4),('Full',[392,329.63],.28),('Sort',[783.99,880,987.77],.28)]:
    out=[0.]*SR
    for i,hz in enumerate(notes):
        start=i*(.071 if name!='Bite' else .13)
        tone(start,.38,hz,.58,5,-hz*.085,wood=True)
        tone(start+.009,.39,hz*2,.099,4.,hz*.04)
        tone(start+.084,.23,hz,.098,3.)
    finish(name,volume)

out=[0.]*SR
noise(0,.37,.82,220,3900,.12)
for j in range(13): tone(.06+j*.014,.042,1350-j*55,.035,6,bend=22)
splash(.31,.81)
finish('Cast',.46)
out=[0.]*SR
splash(0,1.)
splash(.183,.48)
finish('Splash',.42)
out=[0.]*SR
noise(0,.139,.77,180,1300,.013)
noise(.014,.15,.21,1300,3600,.004)
tone(0,.078,113,.085,4,24,wood=True)
finish('Step',.25)
# Two small coins, then three taps of a mallet with a bright finish.
out=[0.]*SR
for start,hz in ((0,1760),(.075,2349.3)):
    tone(start,.31,hz,.4,6,-14)
    tone(start,.2,hz*2.76,.12,8)
finish('Coin',.3)
out=[0.]*SR
for i in range(3):
    tone(i*.16,.12,196+i*24,.62,6,90,wood=True)
    noise(i*.16,.05,.3,500,4200,.002)
tone(.47,.36,783.99,.3,5,-30,wood=True)
tone(.55,.36,1174.66,.26,5,-30,wood=True)
finish('Craft',.38)
# Pouring rises in pitch as the cup fills. Serving is one small bell.
out=[0.]*SR
noise(0,.95,.34,500,2600,.05)
for j in range(30): tone(.03+j*.03,.06,420+j*21+U(-40,40),.13,3,bend=60)
finish('Pour',.24)
out=[0.]*SR
for hz,level in ((1567.98,.5),(3135.96,.18),(4703,.07)): tone(0,.8,hz,level,4)
tone(.1,.5,2093,.3,5)
finish('Serve',.3)

sequence=[]
for name in ['Bag','Equip','Cast','Bite','Splash','Catch','Leaves','Land','Pickup']:
    sequence.extend(sounds[name])
    sequence.extend([0.]*int(SR*.18))
write(ROOT/'Docs'/'Gallery'/'Sounds.wav',sequence)
print('Original effects', len(sounds), 'samples',sum(map(len,sounds.values())))
