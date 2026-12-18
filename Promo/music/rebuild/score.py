"""原创 72 s track 《归队》, bespoke score for DEAD AIR. Timebase = seconds, quarter = 0.5."""
from design import *
work=Path('cache');work.mkdir(exist_ok=True)
duration=72
sonar,bow,wind,motor,kit,extra=[Mix(duration) for i in range(6)]
def string(t,ts,d,g,sw=.3,cc=None):
 # Three stereo chairs, each sampled as its own ensemble.
 for i,n in enumerate(ts):
  tag='cello' if n<=54 else 'vla' if n<65 else 'vln'
  pan={'cello':.32,'vla':-.13,'vln':-.39}[tag]
  if i==len(ts)-1 and tag=='vln':pan=.08
  bow.note(t+jitter(.014),tag,n,d,g-.44*i,pan,v=2,det=jitter(.022),a=sw,r=min(d*.24,.57),colour=5000 if g<-10 else 0,cc=cc,w=.9)
  if n<=59:bow.note(t+.02,tag,n,d,g-8,-pan-.03,v=1,det=-.041,a=sw,r=.28,cc=cc)
def brass(t,root,d,g=0,bright=False):
 # octave low-brass salvo, horns on fifth, rasping tenor in the center
 rdb=12 if root<32 else 0
 notes=[('tuba',root,-.4,.23),('trb',root+12,-.5,-.18),('trb',root+7,-3.5,.47),('horn',root+19,-2.9,-.45),('horn',root+12,-3,.1)]
 if bright:notes+=[('tpt',root+24,-7.5,-.14),('tpt',root+19,-10,.38)]
 for i,(tag,n,gain,pan) in enumerate(notes):
  wind.note(t+jitter(.006)+.005*i,tag,n,d,g+gain,pan,v=3,det=jitter(.04),a=.014,r=min(.4,d*.22),cc=[(0,.94),(.09,1),(.19,.86),(d,.67)])
def call(t,melody,g=0,bright=False):
 for s,n,d,k in melody:
  if n>=68:neck=n-12
  else:neck=n
  # paired performance on the principal line. Maintain a single leading contour.
  wind.note(t+s-.035,'horn',neck,d+.09,g+k,.19,4,det=-.013,a=.067,r=.14)
  wind.note(t+s-.016,'horn',neck,d+.04,g+k-4.3,-.27,2,det=.06,a=.042,r=.11,slip=.074)
  if neck>56:wind.note(t+s,'trb',neck-12,d+.035,g+k-5,.22,3,det=-.045,a=.06,r=.096)
  if bright:wind.note(t+s-.02,'tpt',n,d+.05,g+k-7,-.09,3,det=.012,a=.028,r=.11)
  bow.note(t+s-.03,'vln',n+12 if n<70 else n,d+.045,g+k-5.8,-.11,2,a=.075,r=.13)
def soundtrack():
 # Distant movement falling into the call-sign motif.
 plunge(sonar,.02,-3,2.7,27)
 growl(sonar,0,38,2.93,-7.8)
 sonar.hit(.08,'gongHit',-22,-.27,-7,4.4,r=1.4,lo=260)
 beacon(sonar,.186,69,-11.8)
 synth(sonar,.06,38,6.8,-9,'under',.05,2.7)
 string(.363,[50,57,64],5.81,-19,.94)
 # initial dialogue, distant pulse
 for i,(t,n,vel) in enumerate([(3.1,38,-10),(4.6,38,-16),(6.09,38,-11),(8.52,34,-9),(10.02,34,-12),(12,33,-9),(13.52,33,-12),(15,26,-7)]):
  synth(motor,t,n,.92,vel,'motor',.03,.48)
  kit.hit(t+.004,'BDrumNewhit_v5',vel-2,.1,n-36,.93,r=.52,hi=630)
 for t,n,d,k in [(3.5,69,2,-18),(5.02,76,2.2,-14),(6.06,77,2.8,-16),(8.29,62,3.2,-12),(10.1,69,2,-18),(10.82,70,2.42,-18),(12.5,64,3.1,-17),(15.2,73,2.3,-17)]:
  sonar.note(t,'felt',n,d,k,-.15,1,colour=3900,r=.58)
 string(4.94,[50,57,62,64],3.85,-16,1.14)
 string(8.05,[46,53,62,64],4.37,-15,.89)
 string(11.78,[45,52,61,65],3.45,-13,.72)
 for t,n in [(1.1,62),(7.38,65),(10.5,64),(12.481,61)]:
  synth(sonar,t,n,2.8,-20.,'alarm',.86,.93,-.22)
 sonar.add(2.1,padnoise(13.3,[(0,.09),(7,.42),(11,.6),(12.76,1),(13.29,.03)],124,876),-16,0)
 lift(sonar,15.05,4.1,-12)
 # An interrupted call recedes to a stop. Tails are closed by the master envelope.
 plunge(sonar,15.006,-6.6,2.69,26)
 string(15.007,[38,57,64],2.81,-18,.37)
 for t in [15.3,16.4,17.13]:
  sonar.note(t,'harp',76,.77,-20.,.21,det=-.12,r=.38)
 signalshot(sonar,15.0,-20)
 # Reveal under quartet of bootfalls
 synth(sonar,20.22,38,3.68,-13,'under',.6,.5)
 string(20.017,[38,45,57,64],4.1,-12.1,1.75,[(0,.25),(2,.52),(3.7,1),(4,.71)])
 for j,n in enumerate((50,53,57,64)):
  t=20.23+j
  bow.note(t,'csp',n,.45,-13+j*.89,.34)
  sonar.note(t,'felt',n+12,2,-18,-.07)
  tick(kit,t,-23,.32*(-1)**j)
 wind.note(21.15,'horn',50,2.99,-11,-.21,2,a=1.02,r=.51)
 wind.note(22.66,'horn',57,1.54,-12,.19,2,a=.43,r=.35)
 beacon(sonar,22.93,57,-18)
 # tempo snaps to 120
 drum(kit,24,-2,38,2)
 string(23.87,[46,53,62,69],2.53,-9,.3)
 string(25.86,[45,52,61,69,70],1.98,-8,.24)
 for i in range(8):
  t=24+i*.5
  if i<7:
   synth(motor,t,34 if i<4 else 33,.41,-8+i*.43,'motor',.011,.194)
   tom(kit,t,-11+1.1*i,-5 if i%2==0 else -2,.48*(-1)**i)
  for j in range(1 if i<=1 else 2 if i<=5 else 4):
   p=t+j*(.5 if i<=1 else .25 if i<=5 else .125)
   if p<27.81:
    n=46 if i<4 else 45
    bow.note(p+jitter(.005),'csp',n+7*(j%2),.23,-11+i*.57,.27)
    snare(kit,p+.006,-21+i*2.1,False,.31*(-1)**i)
   if p<27.94:tick(kit,p,-18+i*.7,.3*(-1)**i)
 lift(sonar,27.86,3.6,-6)
 sonar.hit(24.09,'susCymb1-cresc-Short',-13,.22,3,3.8,r=.08,lo=510)
 wind.note(25.92,'horn',57,1.94,-6,.16,4,cc=[(0,.35),(1.77,1)],a=.24)
 kit.hit(27.44,'Snare2-rollSN',-10,.05,3,.43,r=.08)
 # reply at the far end
 for t,n,d,k,p in [(60.24,62,2.9,-8.7,-.12),(60.82,69,2.62,-11.4,-.05),(61.73,76,2.04,-13.6,.13),(62.23,77,2.19,-11.5,.22),(63.15,69,1.5,-16,-.11)]:
  sonar.note(t,'felt',n,d,k,p,r=.64)
  sonar.note(t+.02,'harp',n,d,k-8,-p,r=.57,colour=3900)
 string(61.25,[57,65],3.48,-18,1.21)
 sonar.add(60.,padnoise(4.,[(0,.01),(.56,.3),(3.7,.8),(4,.1)],100,614),-21)
 # Main title
 plunge(motor,64,-3,3.8,26)
 carbon(motor,64,2.5,38,-8.8)
 brass(64,38,2.6,-5.5)
 drum(kit,64,-1,38,2)
 growl(motor,64,38,3.07,-7.9)
 string(63.97,[38,45,53,62,69,76],4.84,-8,.14)
 call(64.02,[(0,57,1.13,-6),(1.5,64,.53,-9),(2,65,1.55,-8)],-1,False)
 sonar.hit(64.08,'gongHit',-15,-.11,-9,4.625,r=2.,lo=110,hi=5300)
 beacon(sonar,68.09,69,-12,wide=True)
 synth(sonar,66.23,38,4.86,-14,'under',1.1,2)
 sonar.note(68.22,'felt',50,3.6,-13,-.14,a=.04,r=1.25)
def ostinato():
 # Bass contour D / Bb / G / D / C / A / G / Eb / Bb / C / A
 # R, chord, register path for the spiccati
 bars=[
 (38,[38,45,53,64],[50,57,62,64,65,62]),
 (38,[38,45,53,62],[50,57,62,65,64,57]),
 (34,[46,53,62,69],[46,53,58,62,65,62]),
 (31,[43,50,58,65],[43,50,55,58,62,58]),
 (38,[38,45,53,62,69],[50,57,62,64,65,62]),
 (38,[38,45,53,57,64],[50,57,62,65,69,65]),
 (36,[43,48,55,64,67],[48,55,60,62,67,64]),
 (33,[45,52,57,61,70],[45,52,57,61,64,61]),
 (31,[43,50,58,62,69],[43,50,55,58,62,55]),
 (31,[43,50,58,65,69],[43,50,55,62,65,62]),
 (39,[39,46,55,62,69],[51,55,58,63,67,62]),
 (39,[39,46,55,62,70],[51,58,62,63,67,63]),
 (34,[46,53,57,62,65],[46,53,58,62,65,62]),
 (36,[48,55,58,64,67],[48,55,60,64,67,64]),
 (33,[45,52,57,62,69],[45,52,57,62,64,62]),
 (33,[45,52,57,61,70],[45,52,57,61,70,64]),
 ]
 for i,(n,notes,reg) in enumerate(bars):
  t=28+2*i
  k= -3.2 if i<4 else -2 if i<8 else -.6 if i<14 else .2
  d=1.83 if i!=7 else 1.45
  string(t-.04,notes,d+.32,k-8.85,.14)
  carbon(motor,t,1.62 if i==7 else 1.93,n,k-7.35)
  if i in (0,2,4,6,8,10,12,14):
   brass(t,n,1.41 if i<8 else 1.76,k-3.0,i in (8,12,14))
   if i in (0,4,10,14):growl(motor,t,n,1.2,k-7.2)
   plunge(motor,t,k-4,1.51,n-12 if n>=36 else n)
  if i in (1,3,5,7,11,13,15):
   brass(t+.69,n,.63,k-8,False)
  # articulated bass motif; alternate broken and sustained shapes
  for j in range(8):
   if i in (7,15) and j>=6:continue
   if j in (0,3,6) or i%4==3 and j in (2,5):
    base=n if n>=34 else n+12
    synth(motor,t+j*.25,base,.54 if j==0 else .41,k-5,'motor',.013,.12)
    synth(motor,t+j*.25,n,.42 if j==0 else .29,k-8.2,'grit',.009,.127,pan=.09)
    bow.note(t+j*.25-.017,'csp',base,.38,k-1.67,.09,det=jitter(.046))
   # staccato-cellos alternated with antiphonal violas
   a=[0,1,0,2,0,1,3,1] if i%2==0 else [0,1,2,4,0,2,3,5]
   if i in [9,13]:a=[0,1,3,4,5,2,1,2]
   strength=[1,-3.4,-4,0,-3.9,-2,-.7,-3.7][j]
   t0=t+j*.25+jitter(.006)-.014
   note=reg[a[j]]
   if j in (0,3,6) or i%4!=0:
    bow.note(t0,'csp',note,.32,k+strength-4.9,.26,det=jitter(.039),r=.095)
   bow.note(t0+.01,'spic',note+12,.284,k+strength-6.2,-.38,det=jitter(.034),r=.1)
   if i>=8 and j%2==1:
    bow.note(t0+.135,'spic',reg[2]+12,.172,k-12.,-.09,det=jitter(.053),r=.061)
   if i>=4 and j in (1,4,7):
    synth(motor,t0,n+12,.14,k-13.,'grit',.006,.057,pan=(-1)**j*.46)
  if i in [1,3,5,9,11,13]:
   for j,v in enumerate((0,.125,.25)):
    bow.note(t+1.58+v,'csp',reg[[3,2,1][j]],.207,k-7.5,.06,r=.072)
  # Rising high-line gradually spills out over the main hook
  if i>=4:
   for j,x in enumerate([reg[3],reg[4]]):
    bow.note(t+.95*j,'vln',x+12,1.3,k-11.5,.34,2,det=-.057,a=.27,r=.29)
  if i in (0,3,5,11):signalshot(sonar,t+1.733,-19.)
 for t,n,m in [(28,38,-15),(32,34,-14),(36,38,-12.4),(40,36,-15),(48,39,-13),(56,33,-13)]:
  synth(sonar,t,n+31,2.77,m,'alarm',.42,.82,.44)
 call(28,[(.56,57,.61,-3.8),(1.53,64,.5,-5),(2.24,65,.74,-4.6),(3.16,62,.62,-5.4)],-4)
 call(32,[(0,62,1.39,-3.7),(1.55,60,.47,-4.7),(2,58,.73,-3.6),(2.77,57,.56,-4.1),(3.53,55,.4,-4.2)],-5)
 call(36,[(0,57,1.13,-2),(1.5,64,.53,-3),(2,65,.74,-3),(3,69,.75,-3)],-4,True)
 call(40,[(0,67,.77,-3),(1.02,64,.84,-3),(2,61,1.28,-1.4)],-4,True)
 # low lead + upper register responses
 call(44,[(0,62,1.17,0),(1.48,69,.59,0),(2,70,1.,0),(3.24,69,.67,-.3)],-3.2,True)
 call(48,[(0,67,1.23,0),(1.5,63,.35,-.44),(2.,62,1.12,0),(3.35,58,.5,-1)],-3.2,True)
 call(52,[(0,65,1.24,.1),(1.5,69,.55,-.7),(2,72,.83,0),(3,70,.55,-.8),(3.51,67,.34,-.4)],-3.2,True)
 call(56,[(0,69,1.4,.2),(1.51,76,.54,0),(2,77,.36,-.3),(2.49,76,.44,0),(3,73,1,1)],-2.8,True)
 synth(motor,59.42,33,.62,-4,'motor')
 brass(59.47,33,.69,-3,True)
 growl(motor,59.28,33,.81,-7)
 beacon(sonar,42.83,69,-14)
def percuss():
 for b in range(16):
  t=28+b*2
  gain=-1.4 if b<8 else -.45
  # Deliberately different accents for both sides of every edit
  pat=[(0,0),(.75,-2),(1.50,-2)] if b%2==0 else [(0,-1),(.5,-2),(1.25,-3.6),(1.5,-5)]
  if b in [3,5,9,13]:pat=[(.0,-.4),(.75,-3),(1.,-2.5),(1.75,-4)]
  if b==7:pat=[(0,-1),(.75,-1),(1,-.7)]
  if b==15:pat=[(0,-1),(.5,-2),(1,-1),(1.5,0)]
  for j,(off,s) in enumerate(pat):
   drum(kit,t+off,gain+s,38 if b%2==0 else 37,2 if j==0 else (1 if j==1 else 0))
  for j in range(16):
   if b==7 and j>10:continue
   if j%2==0 or (j in (1,5,11,15) and b>3):
    tick(kit,t+j*.125+jitter(.005),-17.8+jitter(.88)+(2 if j%4==0 else 0),.36*(-1)**((j+2)//4))
   if j in (0,6,12):
    kit.hit(t+j*.125+jitter(.006),'Snare2-taps',-11.+gain,.42*(-1)**j,-1+jitter(.26),.39,lo=992)
  snare(kit,t+1.002,gain)
  if b>=8:
   snare(kit,t+.498,gain-3.5,False,-.34)
   snare(kit,t+1.506,gain-3.3,False,.26)
  if b%2:
   for j in [0,1,3,4,5,7]:
    if j==3 and b==7 or b==7 and j>=5:continue
    shift=j*.25
    tom(kit,t+shift+jitter(.008),gain-5+rand(-.28,1.1),[0,-2,-5,-5,-7,-9,-11,-13][j],-.52+.15*j)
  if b%4==0:
   kit.hit(t,'cymbal-crash1_ff',gain-10.,(-1)**(b//4)*.22,-3.,3,r=.9,lo=550)
  if b in [1,5,9,11,13,14]:
   for j in range(5):
    snare(kit,t+1.532+j*.092+jitter(.004),gain-12+j*1.25,False,pan=(-1)**j*.19)
  if b in (3,7,11,15):
   rush(sonar,t+2,.8,-12,True)
   if b!=7:
    kit.hit(t+1.22,'Snare2-rollSN',gain-6.,.16,0,.8,r=.07,lo=130)
    for j in range(6):
     snare(kit,t+1.255+.122*j+jitter(.005),gain-10.+1.53*j,j==5)
  if b in (7,15):lift(sonar,t+1.63,2.97,-9.4 if b==7 else -6.5,alt=-4)
 lift(sonar,59.96,4.,-3.,alt=-5)
 rush(sonar,60,.7,-6.8,True)
def transitions():
 # Handcrafted nonlinear strikes. Printed as an independent layer.
 def smash(t,amp=0,alt=0):
  m=extra
  rush(m,t,.54,amp-6,True)
  plunge(m,t,amp-1.7,1.55,26+alt)
  rush(m,t,1.03,amp-3,False)
  m.hit(t+.012,'Anvil_Hit',amp-8.3,-.24,-21+alt,1.75,r=.5,lo=123,hi=5200)
  m.hit(t+.021,'gongHit',amp-13,.21,-12+alt,2.19,r=.92,lo=89,hi=6700)
  m.hit(t,'BDrumNewhit_v7',amp-2,.18,4.5,.84,r=.48,lo=47)
  m.hit(t+.012,'timpsnaretenor_fff',amp-2,-.16,-10,.64,r=.34)
  m.hit(t-.005,'Snare2-HitSN_v9',amp-5,.18,-8,.58)
  signalshot(m,t+.009,amp-11.8)
  for delay,k,pan in [(.061,-4,-.36),(.142,-7,.29)]:
   m.hit(t+delay,'timpsnaretenor_fff',amp+k,pan,-17+alt,.74,r=.42,lo=84)
   m.hit(t+delay,'BDrumNewhit_v7',amp+k-3,0,3.3,.9,r=.41,lo=52)
 for t,g,s in [(.033,-3,0),(15.,-5,-2),(24.,-6,0),(28.,1,0),(32.,-4,2),(36.,-2,-1),(40.,-6,1),(44.,-.6,0),(48.,-2,1),(52.,-4,-1),(56.,-.8,-2),(64.,2,0)]:smash(t,g,s)
 for t in [2.71,6.84,9.31,11.84,13.51,22.81,26.,30.75,34.75,38.12,39.64,42.75,46.,50.66,54.5,58.5,67.93]:
  g=-18 if t<15 else -11.1
  rush(extra,t,.48,g,True,p=.71)
  rush(extra,t,.62,g-2.,False,p=-.68)
  if t>18:extra.hit(t-.01,'Snare2-taps',g-3,-.36,-9.5,.58,lo=880)
 for t,d,g in [(24,2.11,-10.2),(28,1.27,-5),(36,.9,-10),(44,1.53,-6),(52,1.41,-9),(60,1.25,-3.5),(64,1.98,-4)]:
  lift(extra,t,d,g,alt=-12)
 signalshot(extra,59.813,-4)
 signalshot(extra,67.913,-11)
if __name__=='__main__':
 for fn in (soundtrack,ostinato,percuss,transitions):
  print(fn.__name__,flush=True);fn()
 for name,bus in zip(['sonar','strings','brass','drive','drums','transitions'],[sonar,bow,wind,motor,kit,extra]):
  print(name,'crest max rms',level(np.abs(bus.x).max()),level(rms(bus.x)),flush=True)
  np.save(work/(name+'.npy'),bus.x)
 good={i:dict(source=M[i],sha1_git_blob=tree[M[i]]['sha']) for i in sorted(used)}
 print('Verified source count',len(good))
 Path('sample-list.json').write_text(json.dumps(dict(vsco_revision=T['sha'],samples=good),ensure_ascii=False,indent=1),'utf8')

