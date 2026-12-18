"""DEAD AIR / synthesis primitives. All time arguments in seconds."""
from palette import *

def beacon(m,t,root=69,g=-9,p=-.32,wide=False):
 # Carrier call. Statement + trailing answer. A, E, F contour shared with top brass.
 for i,(off,n,d,scale) in enumerate([(0,0,.135,0),(.238,7,.153,-2),(.51,8,.44,-2)]):
  if wide:d*=1.75;off*=1.55
  v=time(d);f=hz(root+n)
  pm=tau*(v*f+.37*np.exp(-v*49)+.041*np.sin(tau*v*8.9))
  grain=.5+.5*np.tanh(4*np.sin(tau*19.7*v))
  q=(np.sin(pm)+.19*np.sin(2*pm)+.19*np.sin(3.008*pm)+.09*np.sin(4.02*pm))*np.exp(-2*v/d)*(.74+.26*grain)
  z=normal(fade(q,.008,.045),1100)
  for j in range(5):
   m.add(t+off+j*.369,z,g+scale-5.9*j,p*(-1)**j)
def synth(m,t,n,d,g=0,shape='motor',a=.01,r=.025,pan=0):
 v=time(d);f=hz(n);amp=env(d,[(0,1),(d,.88)])
 if shape=='motor':
  kick=np.exp(-v*27);p=tau*(v*f+.051*np.sin(v*4.3)+.34*(1-kick))
  q=(np.sin(p)+.52*np.sin(2*p)+.19*np.sin(3*p)+.09*np.sin(6*p))
  z=np.tanh(q*1.94)*.88+np.sin(p)*.42+.19*np.sin(5*p+2*np.sin(p))
  z=filt(z,800)+filt(z,2700)*.24
  amp*=.53+.53*np.exp(-v*12)
 elif shape=='grit':
  p=tau*(v*f+.24*(1-np.exp(-v*23)))
  q=signal.sawtooth(2*p,.51)+.9*signal.sawtooth(2**(.051/12)*p,.03)+.3*signal.square(p*.994,duty=.42+.21*np.sin(v*7))
  q+=.11*band(rng.normal(size=len(v)),80,1700)
  z=filt(np.tanh(q*3.),2500)-.19*filt(q,300)
  amp*=.18+.86*np.exp(-v*9.5)
 elif shape=='under':
  p=tau*(v*f+.031*np.sin(v*6)+.44*(1-np.exp(-v*1.7)))
  q=np.sin(p)+.45*np.sin(2.004*p)+.31*np.sin(3*p)*(.4+.6*np.sin(v*3))
  z=filt(np.tanh(q*1.5),420)
  amp*=.68+.35*np.cos(v*2.8)
 elif shape=='alarm':
  h=tau*(v*f+.28*np.sin(v*1.32)+.19*np.sin(v*.874))
  z=filt(np.sin(h)+np.sin(h*1.0052)+np.sin(h*2.001)*.44+np.sin(h*3)*.31+np.sin(h*4.96)*.22,2200)
  amp*=.51+.44*np.sin(v*6.5)**2
 m.add(t,fade(normal(z*amp),a,r),g,pan)
def drum(m,t,g=0,n=38,weight=1):
 # A compressed wood strike and downward membrane modes over a real concert bass drum.
 d=.83;v=time(d)
 f=np.clip(hz(n)*.79,53,83)
 phi=tau*(f*v+1.85*(1-np.exp(-v*32))+.274*(1-np.exp(-v*90)))
 body=(np.sin(phi)*np.exp(-8*v)+.34*np.sin(1.99*phi)*np.exp(-18*v)+.2*np.sin(2.28*phi)*np.exp(-25*v))
 attack=band(rng.normal(size=len(v)),760,7200)*np.exp(-90*v)
 z=filt(np.tanh((body+.76*attack)*1.76),5900)
 m.add(t,fade(normal(z),.0009,.08),g-.7)
 if weight>=1:
  m.hit(t+.002,'BDrumNewhit_v7',g-1.9,0,n-37.4+jitter(.3),1.36,r=.68,lo=34)
  m.hit(t-.001,'Tumba-HitN',g-6.5,-.29,n-46.2+jitter(.55),.42,hi=8600)
 if weight>=2:
  m.hit(t-.007,'Timpani1_Hit',g-4,.17,(n-41.3)+jitter(.12),1.55,r=.61,lo=53)
  m.hit(t+.026,'timpsnaretenor_fff',g-10,.32,-10,.41,lo=68)
  m.hit(t+.007,'Snare2-HitSN_v9',g-13,.24,-13,.48,lo=134)
def tom(m,t,g=0,p=0,pan=0):
 m.hit(t,'Tumba-HitN',g-1,pan,p+jitter(.65),.56,r=.26,lo=62)
 m.hit(t+.011+jitter(.004),'timpsnaretenor_ff',g-.9,-pan*.62,p-4+jitter(.69),.56,lo=98)
 m.hit(t+.018,'Timpani4_Hit_v4',g-4,pan*.2,p-7,.6,r=.31,lo=76)
def snare(m,t,g=0,heavy=True,pan=.16):
 m.hit(t,'Snare2-HitSN_v'+('9' if heavy else '5'),g,pan,-2.65+jitter(.68),.74,r=.28,lo=115)
 if heavy:
  m.hit(t-.006,'timpsnaretenor_ff',g-3.8,-pan,-6+jitter(.2),.46,lo=101)
  m.hit(t+.014,'Snare2-HitSN_v9',g-3.9,-.41,-8+jitter(.3),.67,lo=107)
  # synthetic crack
  d=.62;v=time(d);z=rng.normal(size=(len(v),2))
  splash=band(z,950,10400)*(.92*np.exp(-v*18.6)+.18*np.exp(-((v-.115)*8)**2))[:,None]
  stick=np.sin(tau*(v*176+.67*(1-np.exp(-v*36))))*np.exp(-v*25)
  m.add(t+.002,fade(normal(splash+stick[:,None]*.5),.0007,.13),g-5.4,0)
def tick(m,t,g=-10,p=0):
 v=time(.14)
 click=band(rng.normal(size=len(v)),4300,13000)*np.exp(-v*34)
 q=fade(normal(click,ns(.06)),.0006,.024)
 m.add(t,q,g,p)
def plunge(m,t,g,d=1.7,n=26):
 v=time(d);p=tau*(v*hz(n)+.62*(1-np.exp(-v*76))+4.3*(1-np.exp(-v*7.6))+2.0*(1-np.exp(-v*1.85)))
 wave=np.sin(p)+.46*np.sin(2*p)+.16*np.sin(3*p)+.11*np.sin(5*p)
 m.add(t,normal(fade(np.tanh(1.8*wave)*np.exp(-3.7*v/d),.002,.25)),g)
def growl(m,t,n,d,g=0,pan=0):
 # Brass bend and steel harmonics, side-to-side motion.
 f=hz(n);v=time(d)
 for side in [-1,1]:
  h=tau*(v*(f*2**(side*.056/12))+.42*np.exp(-v*6)+.18*np.sin(v*1.9)+.095*np.sin(v*7))
  z=np.sin(h)+.82*np.sin(2*h)+.44*np.sin(3.006*h)+.32*np.sin(8.011*h)+.14*np.sin(9*h)
  tube=np.sin(h*1.995+.665*np.sin(h*3.02))
  z=np.tanh(2*(tube+.85*z+.22*band(rng.normal(size=len(z)),110,1250)))
  vo=env(d,[(0,.13),(.044,1),(.208,.57),(d*.52,1),(d,.34)])
  z=.73*filt(z,620)+.84*filt(z,2250)*vo
  m.add(t,normal(fade(z*(vo*.31+.66),.04,.33)),g-5.,pan+side*.51)
def lift(m,end,d,g,p=0,alt=0):
 # A bank of gas, rattling steel and filtered pressure. Broad noise, no whistle.
 v=time(d);u=v/d
 pink=rng.normal(size=(len(v),2))
 y=np.zeros((len(v),2))
 for q0,q1,at in [(105,500,.0),(213,1270,.32),(470,2800,.55),(2000,8800,.71)]:
  y+=normal(band(pink,q0,q1))*np.exp(-((u-at)**2/.18))[:,None]*(.52 if at>.65 else 1)
 pitch=hz(27+alt)*2**(.66*u*u)
 ph=tau*np.cumsum(pitch)/SR
 sb=np.tanh(np.sin(ph)*2+.71*np.cos(3*ph)+.33*np.sin(9.02*ph)+.24*np.sin(13.1*ph))
 y+=.168*normal(sb[:,None])
 y*=1+.088*np.sin(22*v[:,None]+8*v[:,None]**2)
 m.add(end-d,normal(fade(y*(.006+u**2.57)[:,None],.035,min(d*.08,.12))),g,p)
 # Swell into each cut made from an authentic struck cymbal
 nsamp=read('crash/cymbal-crash1_ff_rr1.wav')[:ns(d)]
 if d>=1.1:
  z=normal(band(nsamp[::-1],420,7200))
  m.add(end-d,fade(z*(u**2)[:,None],.043,.033),g-6.,-p)
def carbon(m,t,d,n,g):
 v=time(d);u=v/d
 pulse=np.zeros_like(v)
 for pos in (0,.75,1.5):
  pulse+=np.where(v>=pos,np.exp(-11*np.maximum(v-pos,0)),0)
 pulse=np.minimum(pulse,1.)
 for sign in (-1,1):
  f=hz(n)
  theta=tau*(v*(f*2**(.06/12*sign))+.06*np.sin(v*8+sign*2))
  wh=signal.sawtooth(theta*2,.094)
  q=np.sin(theta)+.6*np.sin(1.993*theta)+.28*wh+.43*signal.sawtooth(theta*3.007,.24)
  q+=.28*band(rng.normal(size=len(v)),460,1620)
  edge=band(np.tanh(3.8*q),130,2660)
  side=normal(edge*(.13+.88*pulse)*(.79+.21*np.sin(v*13+sign*2)))
  m.add(t,fade(side,.009,.18),g,sign*.64)
def rush(m,t,d,g,reverse=False,p=0):
 v=time(d);u=v/d
 f=band(rng.normal(size=(len(v),2)),110,7500)
 fog=normal(filt(f,2200))*.4+normal(filt(f,850))*.75+normal(filt(f,10800))*.22
 x=fade(fog*np.exp(-u[:,None]*4.6),.022,.04)
 m.add(t-d if reverse else t,x[::-1] if reverse else x,g,p)
def signalshot(m,t,g=0):
 # An electronic crack, short dispersed echoes and a bent bass tail.
 v=time(.391)
 x=.32*rng.normal(size=len(v))+np.sin(tau*(1340*v+118*np.exp(-v*12)))+.36*signal.sawtooth(tau*(344*v+20*np.sin(v*8)))
 x=normal(fade(band(x,245,6900)*np.exp(-6.9*v)*(.17+.83*(np.sin(344*v+v*v*513)>0)),.001,.11))
 for k in range(4):m.add(t+.168*k,x,g-5*k,(-1)**k*.44)

