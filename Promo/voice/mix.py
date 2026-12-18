"""Dry and field-radio masters for Dead Air, original radio FX, 48 kHz."""
from pathlib import Path
import json,math,sys
import scipy.signal as sp
from scipy.ndimage import uniform_filter1d,maximum_filter1d,gaussian_filter1d
import numpy as np
import soundfile as sf
R=48000
def amp(db):return 10**(db/20.)
def hp(x,f,n=2):return sp.sosfilt(sp.butter(n,f,'highpass',fs=R,output='sos'),x)
def lp(x,f,n=2):return sp.sosfilt(sp.butter(n,f,'lowpass',fs=R,output='sos'),x)
def bell(x,f,q,d):
 a=amp(.5*d);w=2*np.pi*f/R;t=np.sin(w)/(2*q);b=-2*np.cos(w)
 return sp.lfilter([1+t*a,b,1-t*a],[1+t/a,b,1-t/a],x)
def loud(x):
 y=sp.lfilter([1.53512485958697,-2.69169618940638,1.19839281085285],[1,-1.69065929318241,.73248077421585],x)
 y=sp.lfilter([1.,-2.,1.],[1.,-1.99004745483398,.99007225036621],y)
 q=np.cumsum(np.r_[0,y*y])
 if len(x)>=19200:
  b=(q[19200::4800]-q[:-19200:4800])/19200
 else:b=np.array([q[-1]/len(x)])
 b=b[b>10**(-6.931)]
 m=b.mean()
 return -.691+10*np.log10(b[b>.1*m].mean()+1e-16)
def peak(x):return abs(sp.resample_poly(x,4,1)).max()
def edgeramp(x,inms=6,outms=15):
 def ramp(ms):return np.sin(np.linspace(0,np.pi/2,min(int(ms*R/1000),len(x)//2)))**2
 a,b=ramp(inms),ramp(outms)
 if len(a):x[:len(a)]*=a
 if len(b):x[-len(b):]*=b[::-1]
 return x
def resample(x,r):
 g=math.gcd(int(r),R);return sp.resample_poly(x,R//g,int(r)//g,window=('kaiser',8.8))
def env(x,ms=15):return np.sqrt(np.maximum(1e-15,uniform_filter1d(x*x,int(R*ms/1000))))
def trim(x,lo=0.034,hi=.072):
 e=env(x,7.5)
 t=np.flatnonzero(e>max(e.max()*.014,.00025))
 assert len(t)>=.035*R,'no voice'
 a,b=int(t[0]-R*lo),int(t[-1]+R*hi)
 x=np.pad(x,(max(0,-a),max(b-len(x),0)))
 return edgeramp(x[max(0,a):b-min(0,a)],6,20)
def level(x,target=-18,ceiling=-3.2):
 x=x*amp(target-loud(x))
 for _ in range(2):
  x=x/np.maximum(1.,maximum_filter1d(np.abs(x),250)/amp(ceiling))**.18
  x=x*amp(target-loud(x))
 if peak(x)>amp(ceiling):
  limiter=np.maximum(1.,maximum_filter1d(np.abs(x),350)/amp(ceiling))
  limiter=uniform_filter1d(limiter,175)
  x=x/limiter
 return x*min(1.,amp(ceiling)/peak(x))
def clean(x,idx):
 male=idx not in (1,3,7,9)
 x=hp(x,61 if male else 82,3)
 x=bell(x,260 if male else 415,.83,-.8)
 x=bell(x,145 if male else 210,.8,1.2)
 x=bell(x,2480,1.12,.75)
 x=bell(x,6900,.77,-.9)
 x=x*amp(-21-loud(x))
 h=hp(x,5250)
 x-=h*(.35*(1-1/np.maximum(1,env(h,17)/.043)))
 compress=np.maximum(1,env(x,21)/.077)**(-.46)
 x=x*uniform_filter1d(compress,720)
 return level(x)
def hiss(rng,n):
 x=rng.normal(size=n)
 x=lp(hp(x,400,3),6800,4)+.15*hp(x,6000)
 x=bell(x,2100,.55,3.)
 x=bell(x,970,1.2,2)
 return x/np.std(x)
def gates(t,s,e,fade=.005):
 return np.clip((t-s)/fade,0,1)*np.clip((e-t)/fade,0,1)
def processed(x,index):
 rng=np.random.default_rng(7182+index)
 n=len(x); t=np.arange(n)/R; duration=n/R
 dry=x.copy(); female=index in (1,3,7,9)
 x=hp(x,205 if female else 163,3)
 x=lp(x,5020 if female else 4680,4)
 x=bell(x,935,1,2.2)
 x=bell(x,2200,1.3,2.3)
 x=bell(x,3690,1.2,-.9)
 x=x*amp(-18-loud(x))
 gain=uniform_filter1d(np.maximum(1,env(x,14)/.065)**(-.57),475)
 x=.56*np.tanh(2.5*x*gain)
 x-=.085*np.r_[np.zeros(47),x[:-47]]
 x=hp(lp(x,4860,4),166)
 x=x*.9+.095*dry
 x=x*amp(-18-loud(x))
 flutter=np.interp(t,np.linspace(0,duration,int(duration*55)),rng.normal(size=int(duration*55)))
 x*=np.clip(.99+.015*flutter,.94,1)
 dust=hiss(rng,n)
 noise=.0028*(1.+.24*flutter)+.018*gates(t,0,.023,.005)+.017*gates(t,duration-.042,duration,.013)
 # Short squelch tail with a restrained mechanical release, on radio tracks only.
 click=np.zeros(n)
 for s,hz,decay,strength in [(duration-.044,1420,.0035,.039),(.005,970,.004,.033)]:
  u=t-s
  click+=np.sin(2*np.pi*hz*u)*np.exp(-np.maximum(0,u)/decay)*(u>0)*strength
 x+=noise*dust+click
 return level(edgeramp(x,3,6),-18)
def stinger(variant):
 rng=np.random.default_rng(1137+variant)
 duration=.46 if variant==12 else .83
 t=np.arange(round(R*duration))/R;n=len(t)
 base=hiss(rng,n)
 x=0.*t
 if variant==12:
  breaks=[(0,.028,.37),(.037,.070,.17),(.077,.122,.6),(.102,.221,.29),(.242,.3,.42),(.316,.445,.16)]
 else:
  breaks=[(0,.118,.31),(.115,.154,.1),(.168,.285,.21),(.31,.357,.44),(.39,.532,.14),(.52,.63,.25),(.64,.7,.45),(.70,.818,.16)]
 for k,(s,e,a) in enumerate(breaks):
  tone=sp.chirp(t-s,f0=rng.uniform(420,1670),t1=e-s,f1=rng.uniform(1200,2260))
  x+=a*(base+.24*tone)*gates(t,s,e,min(.015,.17*(e-s)))
  x+=.39*np.exp(-np.maximum(t-s,0)/.006)*(t>s)*np.sin(2*np.pi*rng.uniform(185,430)*t)
 x+=.11*np.sin(2*np.pi*(1080 if variant==12 else 808)*t)*gates(t,duration-.119,duration-.062,.009)
 x=np.tanh(x*1.15)
 return level(edgeramp(x,2,10),-24,-5.6)
def write(path,x):
 path.parent.mkdir(parents=True,exist_ok=True)
 sf.write(str(path),x,R,subtype='PCM_24')
 print(str(path),f'{len(x)/R:.6f}',f'L{loud(x):.2f}',f'P{20*np.log10(peak(x)):.2f}',flush=True)
def load_take(tag,i):
 path=Path('takes')/tag/f'{i:02d}.wav'
 x,r=sf.read(str(path))
 assert np.isfinite(x).all() and x.ndim==1
 return trim(resample(x,r))
def publish(choices):
 info=[]
 for i,k in enumerate(choices,1):
  raw=load_take(k,i)
  dry=clean(raw,i)
  radio=processed(dry,i)
  for name,x in [('dry',dry),('radio',radio)]:
   write(Path(name)/f'{i:02d}.wav',x)
  info.append(dict(id=i,take=k,samples=len(dry),duration=len(dry)/R))
 for idx in [12,13]:
  x=stinger(idx)
  write(Path('fx')/f'{idx:02d}.wav',x)
  info.append(dict(id=idx,take='fx',samples=len(x),duration=len(x)/R))
 Path('durations.json').write_text(json.dumps(info,indent=2),encoding='utf8')
if __name__=='__main__':
 if len(sys.argv)>1:publish(sys.argv[1])
 else:
  for i in [12,13]:write(Path('fx')/f'{i:02d}.wav',stinger(i))

