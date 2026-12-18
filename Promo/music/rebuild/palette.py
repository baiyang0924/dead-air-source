"""DEAD AIR — modular chamber & trailer synthesis. 48 kHz native stereo, deterministic."""
import os
os.environ['OMP_NUM_THREADS']='1'
os.environ['OPENBLAS_NUM_THREADS']='1'
import warnings, math, wave, json, hashlib, re, shutil
from pathlib import Path
from functools import lru_cache
import numpy as np
from scipy import signal, ndimage
from scipy.io import wavfile
from scipy.io.wavfile import WavFileWarning
warnings.filterwarnings('ignore',category=WavFileWarning)
SR=48000
rng=np.random.default_rng(10440)
rand=rng.uniform
jitter=lambda x:rng.normal(0,x)
db=lambda x:10**(x/20)
level=lambda x:20*np.log10(np.maximum(1e-9,x))
hz=lambda n:440*2**((n-69)/12)
pi=np.pi
tau=2*pi
ns=lambda d:round(SR*d)
def time(d):return np.arange(ns(d),dtype='f8')/SR
R=Path('sampler')

T=json.loads((R/'tree.json').read_bytes())
tree={i['path']:i for i in T['tree'] if i['type']=='blob'}
M=json.loads((R/'catalog.json').read_bytes())
def findkey(name):
 return R/name
def verified(name):
 path=findkey(name)
 return path.exists() and path.stat().st_size==tree[M[name]]['size'] and hashlib.sha1(b'blob %d\0'%path.stat().st_size+path.read_bytes()).hexdigest()==tree[M[name]]['sha']
used=set()
bank={}
pit=json.loads((R/'notes.json').read_bytes())
for name in sorted(M):
 tag=name.split('/')[0]
 if tag not in ['horn','tuba','trb','tpt','csp','spic','cello','vln','vla','piano','felt','bell','harp','mallet']:continue
 if name in pit:note=pit[name]+(0 if tag in ['harp','felt'] else 12)
 else:
  match=re.search('_([A-G]#?)([0-7])_',name)
  note=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'].index(match[1])+12*(2+int(match[2]))
 v=re.search(r'_v([0-9])',name)
 strength=int(v[1]) if v else 1
 bank.setdefault(tag,[]).append((note,strength,name))
def env(d,points):
 a,b=zip(*points)
 return np.interp(time(d),a,b).astype('f4')
def fade(x,a=.001,r=.005):
 l=(len(x)-1)//2
 for d,z in ((a,x),(r,x[::-1])):
  n=min(ns(d),l)
  if n>0:
   w=np.sin(np.linspace(0,pi/2,n,dtype='f4'))**2
   z[:n]*=w[:,None] if x.ndim>1 else w
 return x
def dc(x,f=26):
 return filt(x,f,'high',2)
@lru_cache(maxsize=300)
def sos(f,b,n):
 return signal.butter(n,f,btype=b,fs=SR,output='sos')
def filt(x,f=3000,b='low',n=2):
 return signal.sosfilt(sos(f,b,n),x,axis=0).astype('f4')
def band(x,lo,hi,n=2):
 return filt(x,(lo,hi),'band',n)
def rms(x):
 return np.mean(x*x)**.5
def mag(x,n=1920):
 if len(x)<n:return rms(x)
 a=x[:len(x)//n*n];return np.sqrt(np.max(np.mean(a.reshape(len(a)//n,-1)**2,axis=1)))
def normal(x,n=1920):
 return x.astype('f4')*(0.1/max(mag(x,n),1e-7))
def mono(x):
 return x.mean(axis=1) if x.ndim==2 else x
def stereo(x,pan=0,width=.85):
 pan=np.clip(pan,-1,1)
 out=np.array([np.sqrt(1-pan),np.sqrt(1+pan)],dtype='f4')
 if x.ndim==1: return x[:,None]*out
 c=mono(x)[:,None]
 return (c+width*(x-c))*out
def stretch(x,fac):
 if abs(fac-1.0)<1e-5:return x.copy()
 ax=np.arange(0,len(x)-1,fac)
 idx=ax.astype(np.int32)
 dist=(ax-idx).astype('f4')
 if x.ndim>1:dist=dist[:,None]
 return ((1-dist)*x[idx]+dist*x[idx+1]).astype('f4')
@lru_cache(maxsize=52)
def read(name):
 path=findkey(name)
 assert verified(name),'Not verified '+name
 used.add(name)
 rate,x=wavfile.read(path)
 x=x.astype('f4')
 if rate!=SR:x=signal.resample_poly(x,SR//math.gcd(rate,SR), rate//math.gcd(rate,SR),axis=0)
 x/=max(abs(x).max(),1e-7)
 x=dc(x,25)
 y=np.abs(x).max(1) if x.ndim==2 else np.abs(x)
 pos=np.argmax(y>.041)
 pos=max(0,pos-340)
 x=x[pos:]
 return fade(normal(x),.003,.022)
def save(path,x):
 path=Path(path)
 path.parent.mkdir(parents=True,exist_ok=True)
 assert x.ndim==2 and x.shape[1]==2
 assert np.isfinite(x).all() and np.max(np.abs(x))<1,(path,abs(x).max())
 pcm=(x*8388607).round().astype('<i4').view('u1').reshape(-1,4)[:,:3]
 with wave.open(str(path),'wb') as f:
  f.setnchannels(2);f.setsampwidth(3);f.setframerate(SR);f.writeframes(pcm.tobytes())
class Mix:
 def __init__(self,d):self.d=d;self.x=np.zeros((ns(d),2),dtype='f4')
 def add(self,t,x,g=0,pan=0,w=.89,ton=True):
  a=ns(t);b=a+len(x)
  if b<=0 or a>=len(self.x):return
  self.x[max(a,0):min(len(self.x),b)]+=db(g)*stereo(x[max(-a,0):len(x)-max(0,b-len(self.x))],pan,w)
 def note(self,t,tag,n,d,g=0,pan=0,v=2,det=0,a=.01,r=.08,colour=0,cc=None,slip=0,w=.72):
  cand=sorted(bank[tag],key=lambda q:abs(q[0]-n)+.88*abs(q[1]-v)+rand(0,.21))
  best,_,name=cand[0]
  fac=2**((n-best+det)/12)
  p=read(name)
  if slip: p=p[ns(slip):]
  x=stretch(p[:ns(d*fac)+8],fac)[:ns(d)]
  x=fade(x,a,r)
  if colour:x=filt(x,colour,'low',1)
  if cc is not None:
   e=env(len(x)/SR,cc);x*=e[:,None] if x.ndim==2 else e
  self.add(t,x,g,pan,w)
 def hit(self,t,search,g=0,pan=0,p=0,d=5,a=.001,r=.08,lo=28,hi=17400):
  keys=[name for name in M if search in name]
  assert keys,search
  k=keys[0] if len(keys)==1 else str(rng.choice(keys))
  fac=2**(p/12);x=stretch(read(k)[:ns(d*fac)+8],fac)[:ns(d)]
  self.add(t,fade(band(x,lo,hi),a,r),g,pan)
def impulse(length=.95,low=130,high=8700,pre=.021):
 t=time(length)
 def ir():
  z=band(rng.normal(size=len(t)),low,high)
  z*=np.clip((t-pre)/.055,0,1)*np.exp(-t*6.8/length)
  zr=filt(z,2000)
  z=zr+(z-zr)*np.exp(-t*7.1/length)
  z*=.92/np.sqrt(np.sum(z*z))
  for t0 in [.011,.016,.029,.041,.053,.065,.071,.082,.089,.102]:
   z[ns(pre+t0+rand(-.003,.003))]+=rand(-.12,.12)
  return z.astype('f4')
 return [ir(),ir()]
def verb(x,ir):
 s=mono(x)
 return np.stack([signal.oaconvolve(s,h,mode='full')[:len(s)] for h in ir],axis=1)
def padnoise(d,points,lo,hi):
 return normal(band(rng.normal(size=(ns(d),2)),lo,hi))*env(d,points)[:,None]
