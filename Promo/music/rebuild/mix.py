"""72 second stereo print. Full = Score + Cuts. No real-time peak normalization of quiet moments."""
from design import *
sd=Path("cache");prints=Path("masters");prints.mkdir(exist_ok=True)
stems=prints/'stems';stems.mkdir(exist_ok=True)
def smooth(x,ms):
 return ndimage.uniform_filter1d(x,int(ms*48),mode='nearest')
def reduce(x,thresh=-19,ratio=2,win=120):
 s=np.sqrt(np.maximum(0,smooth((x*x).mean(axis=1),win)))
 GR=np.maximum(level(s)-thresh,0)*(1-1/ratio)
 return db(-smooth(GR,win*.5))[:,None]
def limit(x,top=.747,hold=64):
 mx=ndimage.maximum_filter1d(np.abs(x).max(axis=1),size=int(hold*48),mode='nearest')
 return smooth(np.minimum(1.,top/np.maximum(.0001,mx)),hold*.69)[:,None]
def eq(x,bands):
 y=x.copy()
 for f,g,q in bands:
  w=tau*f/SR;A=10.**(g/40.);al=np.sin(w)/(2*q);b=-2*np.cos(w)
  y=signal.lfilter([1+al*A,b,1-al*A],[1+al/A,b,1-al/A],y,axis=0).astype('f4')
 return y
def widen(x,w):
 a=mono(x)
 side=(x[:,0]-x[:,1])*.5
 side=w*filt(side,135,'high')
 return np.stack([a+side,a-side],axis=1)
def tape(x,vol):
 return (np.tanh(x*vol)/vol).astype('f4')
def statement(x):
 a=np.clip(np.abs(x),0,2)
 return [round(float(level(rms(x[ns(t):ns(t+4)]))),1) for t in range(0,72,4)]
room=impulse(1.18,97,9400,.007)
large=impulse(3.52,152,8400,.021)
plate=impulse(1.47,420,12800,.012)
dry={
'drums':(2.7,.03,.11,[(68,1.4,.86),(205,-2.2,1.1),(3150,2.2,.64),(10280,.7,.71)],1.06,31),
'drive':(3.26,.05,.06,[(80,-.8,.8),(190,1,.6),(1120,1.5,.95)],1,34),
'strings':(.3,.10,.26,[(142,-1.9,.67),(384,-1.2,.79),(2180,1.7,.76),(6700,1,.64)],1.14,62),
'brass':(-.5,.13,.29,[(374,-2.5,.73),(705,-1,.68),(1940,1.1,.56)],1.16,54),
'sonar':(2.4,.10,.28,[(46,1.,.7),(290,-.69,1.2),(5600,1.75,.82)],1.17,32),
'transitions':(1.31,.03,.17,[(50,1,.7),(400,-1.,.9),(1780,1.6,.92)],1.11,29)}
voices={}
for key,(gain,roomwet,largewet,curve,width,low) in dry.items():
 print('print',key,flush=True)
 x=eq(dc(np.load(sd/(key+'.npy')),low),curve)
 if key=='drums':
  x=.75*x+.39*tape(x,7.31)
  x+=.19*verb(x,room)+.13*verb(x,plate)
 if key=='transitions':x+=.38*verb(x,large)+.27*verb(x,room)
 if key=='drive':x=.62*x+.42*tape(x,5.9)
 if key=='brass':x=.67*x+.4*tape(x,4.)
 if key=='strings':x=.71*x+.32*tape(x,3.)
 if roomwet:x+=roomwet*verb(x,room)
 if largewet:x+=largewet*verb(x,large)
 y=widen(x,width)*db(gain)
 voices[key]=y
amp=env(72,[(0,1.78),(2.,1.61),(3.,1.47),(7,1.53),(10,1.37),(14,1.5),(15,1.56),(17.05,1.19),(17.8,.11),(18.,.01),(19.92,.01),(20.,1.54),(22.02,1.56),(23.7,1.27),(26,1.22),(27.69,1.35),(27.836,.22),(27.946,.12),(27.992,1.31),(31.44,1.29),(36,1.26),(39,1.17),(43.36,1.14),(43.63,.43),(43.94,.49),(43.99,1.19),(51,1.18),(56,1.15),(59.81,1.15),(59.997,.0),(60.213,.0),(60.26,1.74),(62.5,1.55),(63.83,1.03),(63.99,1.6),(65.4,1.51),(67.9,1.42),(70,1.28),(71.77,.035),(72,0.)])[:,None]
cut=env(72,[(0,1.),(2,1.),(9,1.),(13.8,1.18),(16,1.),(17.7,0),(20,0),(20.17,1),(28,1.),(39,1.1),(56,1.05),(59.91,1.22),(60.03,0),(61,0),(62,.3),(63.9,1.11),(64.9,1.1),(67.3,.95),(69,.9),(72,0.)])[:,None]
fx=fade(voices.pop('transitions')*cut,.005,.79)
for at in [28,32,36,40,44,48,52,56,64]:
 v=np.linspace(-.38,.67,ns(1.05))
 amp[ns(at-.38):ns(at+.67),0]*=1.-.45*np.exp(-((v+.122)/.088)**2)-.183*np.exp(-((v-.112)/.166)**2)
mix=sum(voices.values())*amp
globalgain=reduce(filt(mix,63,'high'),thresh=-19.6,ratio=2.12,win=143)*db(.92)
pair=mix*globalgain+fx
gain=limit(pair,.747,77)*np.minimum(1,limit(mix*globalgain,.798,42))
for key,x in voices.items():
 y=fade(x*amp*globalgain*gain,.005,.25)
 forment=np.max(np.abs(y))
 print(key,'peak',level(forment))
 save(stems/(key+'.wav'),y)
mix=fade(mix*globalgain*gain,.005,.25)
fx=fade(fx*gain,.005,.25)
combo=mix+fx
for key,x in [('Score',mix),('Cuts',fx),('Full',combo)]:
 print(key,'peak rms',round(float(level(abs(x).max())),2),round(float(level(rms(x))),2),'by bars',statement(x))
 save(prints/('DEAD_AIR_'+key+'.wav'),x)

