"""Deterministic 48 kHz stereo print. No network, no external sound libraries."""
from timing import *
import argparse, math
import numpy as np, soundfile as sf
from scipy import signal as dsp, ndimage
p=argparse.ArgumentParser()
p.add_argument('--master',type=Path,default=MASTER)
p.add_argument('--out',type=Path,default=RUSH/'sound.wav')
args=p.parse_args()
prng=np.random.default_rng(10704)
n=S*N
def secs(dur):return np.arange(round(dur*S))/S
def env(t,*points):return np.interp(t,*zip(*points))
def db(x):return 10**(x/20)
def band(a,lo,hi):return dsp.sosfilt(dsp.butter(3,(lo,hi),'bandpass',fs=S,output='sos'),a,axis=0)
def norm(x):return x/(np.max(np.abs(x))+1e-9)
def colored(t,lo,hi):
    x=band(prng.normal(size=len(t)),lo,hi)
    return x/np.std(x)
def read(path,rate=1.):
    x,s=sf.read(str(path),dtype='float32')
    j=round(s*rate/10)
    return dsp.resample_poly(x,S//10,j,axis=0) if j!=S//10 else x
def put(dst,x,when,level=0,pan=0):
    i=round(S*when)
    if i<0:x=x[-i:];i=0
    if x.ndim==1:x=x[:,None]
    v=x[:len(dst)-i]
    dst[i:i+len(v)]+=v*db(level)*np.sqrt([1-pan,1+pan])
def track():return np.zeros((n,2),np.float32)
talk,fx,diegetic=track(),track(),track()
stamp=np.arange(n,dtype=float)/S
key=stamp*0
for j,b in enumerate(starts,1):
    d=read(take(j))
    r=read(take(j,'radio'))
    remote=j in female
    radio=.68 if remote else (.32 if j==2 else .085 if j<11 else 0)
    y=(1-radio)*d+radio*r
    e=b+len(y)/S
    print('Line',j,round(b,2),round(e,2),len(y),flush=True)
    if j<len(starts):assert e<starts[j]+.015
    g=1.7 if remote else (.6 if j!=11 else 1.8)
    put(talk,y,b,g,.031 if remote else -.012)
    if remote:
        put(fx,read(VOICE/'fx/12.wav'),b-.23,-7.8,.17)
    for k,ms in enumerate([41,78,108,152,193,275,337,491]):
        delay=ms/1000
        put(talk,band(y,165,5200),b+delay,-23-1.68*k+(5 if j==11 else 0),(-1)**k*.62)
    level=4.4 if j==11 else 5.3
    key=np.maximum(key,env(stamp,(b-.25,0),(b-.02,level),(e,level),(e+.38,0)))
put(fx,read(VOICE/'fx/13.wav'),59.875,-8,-.17)
score=read(SCORE/'DEAD_AIR_Full.wav')
assert score.shape==(n,2)
score*=db(env(stamp,(0,-3.2),(18,-3.3),(23,-3.5),(27.9,-4.9),(28,-4.1),(35,-4.2),(52,-4.1),(59.98,-3.8),(60,-3),(64,-2.35),(72,-2.35))-key)[:,None]
source=np.fromfile(args.master/'sound.s16',dtype='<i2').astype('f').reshape(-1,2)/32768
assert source.shape==(64*32000,2)
g=dsp.resample_poly(source,3,2,axis=0)
gain=env(stamp,(0,.6),(.7,-.7),(4.2,2.3),(14,0),(17.54,-2),(18.31,-12),(18.58,-45),(19.84,-32),(20,2),(24,2.7),(27,0),(27.9,-14),(28,3),(32,3.8),(36.82,1.2),(37,-3.7),(38.7,-.2),(40,2.9),(44,2),(48,-.5),(50,4),(52,4.7),(59.65,5.2),(60,-4),(61.2,4),(63.5,5),(63.98,-30))
diegetic[:len(g)]=g*db(gain[:len(g)])[:,None]
for cut in (28,32,36,40,44,50,52,60):
    i=cut*S; d=round(S*.011)
    diegetic[i-d:i+d]*=np.abs(np.linspace(-1,1,2*d))[:,None]
art=ROOT/'Art/audio'
# Rain on the headset, low distant thunder, drops around camera.
t=secs(28)
for side in (-1,1):
    air=colored(t,470,4300)*.003+colored(t,4900,10200)*.0023+colored(t,87,580)*.004
    air*=env(t,(0,0),(.18,.86),(4.36,1.6),(7,.93),(14,1.23),(17.21,.71),(18.42,0),(19.91,0),(20.07,1.3),(24,1),(27.81,0))
    put(fx,air,0,0,side*.98)
    for off in prng.uniform(0,27.68,365):
        if 17.84<off<19.99:continue
        a=secs(.085);freq=prng.uniform(650,3650)
        plink=np.sin(2*math.pi*(a*freq+39000*a**2))*np.exp(-a*prng.uniform(260,540))
        put(fx,plink,off,prng.uniform(-53,-39),side*prng.random())
def rumble(off,level,duration):
    t=secs(duration)
    for side in [-.74,.74]:
        b=colored(t,37,108)+.22*colored(t,108,420)
        filt=(1-np.exp(-24*t))*np.exp(-4.5*t/duration)
        filt*=.68+.21*np.sin(t*14.45)+.11*np.cos(t*25.5)
        put(fx,norm(b*filt),off,level,side)
rumble(.08,-16,2.88)
rumble(4.54,-19,3.82)
rumble(23.32,-18.3,2.36)
# One listener, then four steps in distinct stereo positions.
def boot(off,level,side):
    t=secs(.45)
    d=prng.uniform(.9,1.14)
    q=colored(t,80,270)*np.exp(-t*27)+.4*colored(t,410,1080)*np.exp(-t*18)
    q+=np.sin(2*np.pi*(63*d*t+2.1*(1-np.exp(-62*t))))*np.exp(-t*15)*1.46
    q+=colored(t,2020,7200)*env(t,(0,.13),(.013,.08),(.04,.38),(.09,.13),(.27,0))
    q=norm(q*(1-np.exp(-385*t)))
    put(fx,q,off,level,side)
    put(fx,band(q,200,1400),off+.117,level-10.5,-side)
    for _ in range(12):
        u=secs(.036)
        drop=np.sin(2*np.pi*(u*prng.uniform(490,1460)+u*u*prng.uniform(8300,23000)))*np.exp(-u*165)
        put(fx,drop,off+prng.uniform(.016,.18),level-prng.uniform(18,24),side*.65)
for j,off in enumerate((5.96,6.4,6.86,7.32,7.81,8.27,8.75,9.2,9.65,10.1,10.54,11.06,11.65)):
    boot(off,-17.8 if j<7 else -24.7,.25*(-1)**j)
for j,(offset,pan) in enumerate([(20.00,-.23),(20.21,.66),(20.49,-.68),(20.69,.06)]):
    for k in range(7):
        boot(offset+.49*k+prng.uniform(-.034,.034),(-10 if k==0 else -15)-k*1.86,pan)
for j in range(12):
    boot(26.01+j*.152,-22.6,.51*(-1)**j)
for j in range(7):boot(60.23+j*.52,-24.7,(-1)**j*.46)
# Channel alerts and detailed prop sounds.
for j,off in enumerate((9.47,9.96,10.43,19.63,60.08,61.74)):
    t=secs(.28)
    hz=[1580,1150,824,590,948,1264][j]
    beep=(np.sin(2*np.pi*t*hz)+.19*np.sin(4*np.pi*t*hz))*np.exp(-t*29)*(1-np.exp(-830*t))
    put(fx,beep,off,-28 if j!=3 else -32,(-1)**j*.25)
for off,f,g,rate in [(13.29,'switch',-21,.86),(13.85,'pistol_dry',-21.5,1.22),(15.91,'switch',-28,.73),(17.98,'bolt_fwd',-25,.59),(24.03,'rifle_rack',-16,.87),(26.34,'switch',-21,.8)]:
    put(fx,norm(read(art/'foley'/f'{f}.ogg',rate)),off,g,-.32)
# Camera fly-by. Engine pitch and rotor chop drop as they pass the squad.
t=secs(3.78)
q=env(t,(0,0),(.39,.18),(.89,.41),(1.29,1),(1.51,.81),(2.2,.28),(3.78,0))
phase=2*np.pi*np.cumsum(26.4-6*env(t,(0,0),(1.01,0),(1.65,1)))/S
r=(np.sin(phase*3)+1.16*colored(t,60,350)+.74*colored(t,380,3900))*(1+.88*np.sin(phase))
r+=.31*np.sin(phase*25.12)+.31*np.sin(phase*36.04)
for i,pan in enumerate([-.88,.88]):
    put(fx,norm(q*r)*env(t,(0,1-.58*i),(2.3,.42+.58*i)),23.52+.004*i,-13.4,pan)
for b,pan in [(37.06,.18),(48.86,-.11)]:
    put(fx,norm(read(art/'explosion/lowFrequency_explosion_001.ogg',.92)),b,-13,pan)
    for j in range(11):
        frag=read(art/'impacts'/('impact_glass_light_%03d.ogg'%(j%5)),prng.uniform(.55,1.43))
        put(fx,norm(frag),b+prng.uniform(.03,1.4),prng.uniform(-36,-23),prng.uniform(-.76,.76))
# Short lateral air rush in the breach pan.
t=secs(.96)
swoosh=norm((.43*colored(t,80,310)+.24*colored(t,330,1700)+.067*colored(t,1350,5000))*np.exp(-((t-.46)*5.3)**2))
put(fx,np.stack([swoosh*(1-t),swoosh*t],axis=1),41.665,-16)
rumble(37.14,-22,2.53)
rumble(48.94,-20,1.74)
# Stereo linked look-ahead peak protection. Master loudness measured downstream.
mix=talk+score+diegetic+fx
mix*=env(stamp,(0,0),(.014,1),(71.81,1),(71.998,0))[:,None]
mix=dsp.sosfilt(dsp.butter(2,26,'highpass',fs=S,output='sos'),mix,axis=0)
peak=ndimage.maximum_filter1d(abs(mix).max(axis=1),round(.042*S))
duck=np.minimum(1,.677/(peak+.00001))
duck=ndimage.uniform_filter1d(duck,round(.034*S))
print('limit',20*np.log10(duck.min()),'dB')
sf.write(str(args.out),mix*duck[:,None],S,subtype='PCM_24')
for name,data in [('Voices',talk),('Design',fx),('Engine',diegetic),('Score',score)]:
    sf.write(str(RUSH/(name+'.wav')),data,S,subtype='FLOAT')
export()

