"""Stereo instruments made here from oscillators and filtered noise. No sample library."""
from pathlib import Path
from functools import lru_cache
import numpy as np
import scipy.signal as sig
from scipy.io import wavfile
from math import tau, pi, cos, sin
import re
ROOT=Path(__file__).resolve().parents[2]
SR=48000
rng=np.random.default_rng
def time(length):
    return np.arange(round(SR*length),dtype='f4')/np.float32(SR)
def filt(x,freq,kind='lowpass',n=2):
    return sig.sosfilt(sig.butter(n,freq,fs=SR,btype=kind,output='sos'),x,axis=0).astype('f4')
def fade(t,seconds):
    a=np.clip(t/seconds,0,1)
    return a*a*(3-2*a)
def shape(t,atk,hold,rel):
    return fade(t,atk)*(1-fade(t-hold,rel))
def pitch(note):
    if not isinstance(note,str):return note
    name,alter,octave=re.fullmatch(r'([A-G])([#b]?)(-?\d)',note).groups()
    return 12*(int(octave)+1)+dict(C=0,D=2,E=4,F=5,G=7,A=9,B=11)[name]+{'':0,'#':1,'b':-1}[alter]
def hz(n):return 440.*2**((pitch(n)-69)/12)
def noise(t,source,low,high):
    x=source.standard_normal(len(t),dtype='f4')
    if low>0:x=filt(x,low,'highpass')
    x=filt(x,high)
    return x/max(1.e-6,x.std())
def osc(t,f,phase=0):
    return np.sin(t*np.float32(tau*f)+np.float32(phase))
@lru_cache(maxsize=320)
def key(kind,n,length,variation):
    f=hz(n)
    p=rng(552+int(n*77)+variation*581)
    if kind in ('celesta','glint','chime','box','glass'):
        modes={
            'celesta':[(1.,1.,1.),(2.001,.087,.23),(2.981,.043,.17),(3.994,.294,.21),(5.927,.032,.16),(8.961,.071,.089)],
            'glint':[(1.,.74,.7),(1.008,.29,.66),(2.72,.16,.17),(4.914,.26,.217),(5.82,.036,.16),(7.15,.089,.024)],
            'box':[(1.,1.,.68),(1.003,.18,.49),(2.003,.08,.126),(5.42,.236,.139),(8.04,.116,.079),(12.13,.092,.046)],
            'glass':[(1.,.71,1.2),(1.001,.28,1.36),(2.5,.09,.45),(3.963,.044,.08)],
            'chime':[(.501,.402,1.21),(1.,.921,1.44),(1.203,.399,.75),(1.507,.28,.51),(2.002,.42,.53),(2.558,.123,.31),(3.018,.116,.27),(3.943,.143,.28),(5.433,.05,.17)]
        }[kind]
        length=min(length+.84,4.7)
        t=time(length)
        y=t*0
        tau0=(618./f)**.32
        for k,a,d in modes:
            if f*k>13900:continue
            phase=p.uniform(.05,2.1)
            y+=osc(t+.00011*(1.-np.exp(-t*110)),f*k,phase)*a*np.exp(-t/(tau0*d))
        click=noise(t,p,1500,8300)*np.exp(-t*242)*(.069 if kind=='box' else .033)
        y+=click+.092*osc(t,377+p.uniform(-26,28))*np.exp(-t*92)
        y*=shape(t,.0038,length*.632,length*.365)
        if kind=='box':
            y=filt(y,6010)
        y*=np.clip((500./f)**.19,.64,1.25)
    elif kind in ('piano','felt','pizz','harp','bass','glock'):
        release=.23 if kind=='pizz' else .41 if kind in ('bass','felt') else .71
        t=time(length+release)
        warm=kind in ('felt','bass')
        pluck=kind in ('harp','pizz')
        rate=(f/320.)**.244
        tau0={'piano':1.27,'felt':.887,'pizz':.236,'harp':.576,'bass':.991,'glock':1.43}[kind]/rate
        stiffness=.000179*(f/330.)**.398
        y=t*0
        u=t+(.000311 if pluck else .000134)*(1.-np.exp(-t*78))
        for j in range(1,13):
            if f*j>13300:break
            d=tau0/(1.+(j-1)*(.317 if pluck else .836))
            freq=f*j*(1+stiffness*(j*j-1))**.5
            if j==1:amp=1.
            else:
                amp=np.sin(j*(.728 if pluck else .517))*j**(-.794 if pluck else -.92)
                if warm:amp/=max(1.,(j/1.58)**1.41)
                if kind=='glock':amp*=.056
            a=osc(u,freq,.029*j)+.398*osc(u,freq*1.00161+.15,.1*j)
            y+=a*amp*(.88*np.exp(-t/d)+.12*np.exp(-t/(1.95*d)))
        if pluck:y=filt(y,6000)
        y+=.052*noise(t,p,104,1120)*np.exp(-t*62)
        y+=.036*noise(t,p,1415,5500)*np.exp(-t*152)
        y*=shape(t,.002 if pluck else .008,length,release*.994)
        y*=np.clip((370./f)**.15,.65,1.18)*.78
    elif kind in ('silk','cello','frost','choir','violin','horn'):
        t=time(length+.51)
        attack={'silk':.29,'cello':.128,'frost':.558,'choir':.273,'violin':.094,'horn':.082}[kind]
        attack=min(attack,length*.37)
        y=t*0
        partials={'silk':[1,.469,.242,.163,.104,.044,.028,.014],
                  'frost':[1,.141,.056,.024,.074],
                  'choir':[1,.284,.17,.084,.11,.051],
                  'cello':[1,.68,.442,.211,.12,.136,.104,.112,.085,.06,.025,.019,.012],
                  'violin':[.91,.716,.52,.281,.237,.173,.112,.087,.062,.049,.027,.024],
                  'horn':[.738,.64,.56,.31,.082,.026,.013]}[kind]
        count=3 if kind in ('violin','cello','horn') else 5
        for no in range(count):
            a=(no-(count-1)*.5)
            shift=2**((a*4.718+p.uniform(-1.6,1.6))/1200.)
            vibrato=osc(t,p.uniform(4.1,5.72),p.uniform(0,tau))*fade(t,.375)*(.000127 if kind in ('violin','cello') else .000053)
            drift=.00031*osc(t,p.uniform(.4,.888),p.uniform(0,tau))
            q=(t+drift+vibrato)*shift
            phase=p.uniform(0,tau)
            a=t*0
            for j,v in enumerate(partials):
                if (j+1)*f>12300:break
                a+=osc(q,(j+1)*f,phase*(j+1)+p.uniform(-.67,.67))*v
            y+=a*(.94+.086*osc(t,p.uniform(1.4,2.027),phase))
        y/=count**.61
        y+=.015*noise(t,p,922,4810)
        y*=shape(t,attack,length-.041,.54)*(.917+.13*osc(t,.63,p.uniform(0,tau)))
    else:raise KeyError(kind)
    return y.astype('f4')
def save(path,x,sr=SR):
    path=Path(path)
    path.parent.mkdir(parents=True,exist_ok=True)
    wavfile.write(path,sr,pcm(x))
def pcm(x):
    return np.clip(np.rint(x*32767),-32767,32767).astype('<i2')
def diffuse(stem,decay=2.62,spin=31):
    t=time(decay)
    p=rng(spin)
    # A sparse early pattern and a band-limited, slowly darkening tail.
    out=np.zeros_like(stem)
    mid=stem.mean(axis=1)
    for j in [0,1]:
        y=mid*.77+stem[:,j]*.23
        a=noise(t,p,185,5590)*np.exp(-t*(7.9/decay))
        a+=noise(t,p,82,2516)*np.exp(-t*(6.8/decay))
        a+=noise(t,p,1810,8710)*.401*np.exp(-t*(11./decay))
        a*=fade(t-.032,.103)
        a*=.696/np.linalg.norm(a)
        for k,d in enumerate([.026,.039,.054,.073,.103,.156,.189,.251,.366]):
            a[int((d+p.uniform(-.004,.004))*SR)]+=(1-2*(k%2))*.288*.827**k
        out[:,j]=sig.oaconvolve(y,a)[:len(stem)]
    return out
class Mix:
    def __init__(self,span,seed=12,loop=False):
        self.span=span
        self.n=round(span*SR)
        self.loop=loop
        self.rand=rng(seed)
        self.direct=np.zeros((self.n,2),dtype='f4')
        self.fx=np.zeros_like(self.direct)
    def add(self,t,x,volume=1.,pan=0.,send=.25):
        if x.ndim==1:x=x[:,None]
        a=int(round(t*SR))
        p=np.clip(pan,-1,1)
        v=(np.array([cos((1+p)*pi*.25),sin((1+p)*pi*.25)],'f4')*volume*1.4142)
        while len(x):
            if self.loop:a%=self.n
            if a<0:x=x[-a:];a=0
            if a>=self.n:break
            n=min(len(x),self.n-a)
            signal=v*x[:n]
            self.direct[a:a+n]+=signal
            if send:self.fx[a:a+n]+=signal*send
            a+=n;x=x[n:]
    def note(self,kind,start,n,amount,duration=.995,pan=0.,room=.28):
        a=key(kind,pitch(n),round(duration,3),int(self.rand.integers(2)))
        self.add(start,a,amount,pan,room)
    def chord(self,kind,start,notes,vol,duration,pan=.46,room=.39,roll=0.):
        if isinstance(notes,str):notes=notes.split()
        for j,n in enumerate(notes):
            self.note(kind,start+roll*j,n,vol*self.rand.uniform(.91,1.07),duration,
                (2*(j+.5)/len(notes)-1)*pan,room)
    def render(self,decay=2.75,lowcut=37):
        if self.loop:
            d=min(self.n,round(SR*(decay+.24)))
            v=diffuse(np.vstack((self.fx[-d:],self.fx)),decay)[d:]+self.direct
            return filt(np.vstack((v[-d:],v)),lowcut,'highpass')[d:]
        return filt(diffuse(self.fx,decay)+self.direct,lowcut,'highpass')
def normal(x,ceiling=.903,drive=1.25):
    v=x*(drive/np.max(np.abs(x)))
    return ceiling*np.tanh(v)/np.tanh(drive)
