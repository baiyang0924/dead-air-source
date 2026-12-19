"""Two scores with one descending answer. Existing verified VSCO samples and synthesis."""
import os,sys,json
from pathlib import Path
from room_edit import *
sys.path.insert(0,str(ROOT/'Promo/film/site'))
os.chdir(ROOT/'Promo/music/rebuild')
sys.path.insert(0,os.getcwd())
from design import *
import soundfile as sf

# Stay within the shipped sample list, including when transposing out of
# the original score's register. Verify all bytes before building either cue.
def select_bank():
    available=json.loads(Path('sample-list.json').read_text('utf8'))['samples']
    assert all(verified(n) for n in available)
    for n in list(M):
        if n not in available:del M[n]
    for k in bank:bank[k]=[q for q in bank[k] if q[2] in M]


def chime(m,t,n,g,p=0,d=4.9):
    v=time(d);x=np.zeros(len(v))
    for k,a,dec in [(1,.81,1.1),(2,1.,1.42),(2.383,.54,2.21),(3,.42,2.68),(4.02,.26,2.2),(5.4,.11,5.1),(6.79,.18,2.45),(8.2,.05,7)]:
        phi=(v*hz(n)*k+.02*np.exp(-v*8.2)*k)*tau
        x+=a*np.exp(-v*dec)*(.6*np.sin(phi)+.4*np.sin(phi+v*4.4))
    x+=band(rng.normal(size=len(v)),101,4830)*np.exp(-100*v)*1.62
    x=normal(fade(x,.002,.44))
    for i in range(3):m.add(t+i*.334,x,g-i*8.8,p*(-1)**i)

def held(m,t,notes,g,d=3.64,bright=1):
    for j,n in enumerate(notes):
        tag='cello' if n<50 else 'vla' if n<60 else 'vln'
        pan=[-.43,.22,.43,-.14][j%4]
        m.note(t+.039*j,tag,n,d,g-.72*j,pan,1,det=jitter(.026),a=min(.79,d*.34),
               r=min(.99,d*.48),colour=3600*bright)

def letter():
    m=Mix(60.)
    # Slow 6/8. A high answer first heard over the corridor returns over
    # the last window, now played in sixths with the inner string voice.
    chords=[
        [38,45,54,61,64],[37,45,52,57,64],[35,42,50,57,62],[31,43,50,59,62],
        [40,47,55,62,66],[33,45,52,59,62],[38,45,54,61,64],[42,49,57,64,66],
        [35,42,50,54,61],[33,45,52,57,61],[31,43,50,54,59],[38,45,54,57,62],
        [40,47,55,59,62],[42,49,57,62,66],[43,50,57,59,66],[33,45,52,59,62],
        [35,42,50,57,62],[31,43,54,59,62],[33,45,52,59,62],[38,45,54,61,64]]
    motif=[
        [(0,69,1.27),(1.51,74,1),(2.48,76,.48)],
        [(.08,73,1.5),(2.02,71,.58),(2.56,69,.49)],
        [(.13,66,1.5),(1.68,62,1.15)],
        [(.51,64,.61),(1,66,1.21),(2.47,62,.48)],
        [(0,67,1.5),(1.64,71,1.22)],[(.28,69,2.4)],
        [(.06,69,1.2),(1.49,74,1.2),(2.5,76,.42)],
        [(.12,78,1.3),(1.62,76,.98),(2.48,73,.51)],
        [(0,74,2.01),(2.16,71,.86)],[(.11,69,1.59),(1.56,64,1.13)],
        [(0,66,1.01),(1,67,.55),(1.55,71,1.4)],
        [(.07,69,1.7),(2,66,1)],
        [(0,67,1.27),(1.5,71,1.04),(2.5,74,.46)],[(0,76,1.58),(1.57,78,1.2)],
        [(0,78,1.24),(1.43,79,.66),(2,78,.55),(2.56,76,.51)],[(.03,74,1.48),(1.6,73,1.3)],
        [(0,74,1.74),(2.2,71,.83)],[(0,69,1.21),(1.53,66,1),(2.49,64,.5)],
        [(.1,62,.93),(1.12,64,1.43)],[(0,62,2.87),(1.1,74,1.58)]]
    for i,c in enumerate(chords):
        base=i*3.+.13
        e=-2.5 if i in (0,1,2,5,18,19) else 0.
        m.note(base,'felt',c[0],3.3,-6+e,-.17,1,colour=2400,r=.71)
        m.note(base+.06,'felt',c[2],2.8,-11+e,-.05,1,colour=3100,r=.45)
        for j,k in enumerate([1,2,3,2,4,3]):
            if i in (0,4,5,19) and j>3:continue
            m.note(base+.496*j+jitter(.014),'harp',c[k],1.9,[-9,-12,-11,-13,-10,-14][j]+e,
                   .42 if j%2==0 else -.35,1,a=.013,r=.41,colour=5100)
        for off,n,d in motif[i]:
            t=base+off+jitter(.016)
            m.note(t,'felt',n,d+.64,-3.2+.54*e+jitter(.56),.136,v=1,a=.009,r=.47,colour=4700)
            if i in (3,6,8,12,14,16,19):
                m.note(t+.027,'harp',n+12,d+.38,-14+e,-.35,v=1,a=.025,r=.44,colour=4500)
        if i in (2,3,4,6,7,8,9,10,11,12,13,14,15,16,17,18,19):
            g=-14.7 if i<8 else -11.5 if i<17 else -14.4
            held(m,base-.19,[c[0]+12,c[2],c[3]],g,3.77,.74)
            if 10<=i<=17:
                m.note(base+.82,'vln',c[4]+12,2.85,g-4,-.29,1,a=1,r=.92,colour=2600)
        if i in (8,9,10,11,12,13,14,15,16):
            m.note(base+1.486,'csp',c[0]+12,.87,-13,.12,v=1,r=.25,colour=2900)
    chime(m,56.65,57,-16,.22,3.2)
    return m,2.24,.25

def transmission():
    m=Mix(48.)
    # A clock in the distance, narrow-band strings, then a 120 BPM ostinato.
    chime(m,.05,42,-8,-.36)
    for i,n in enumerate([42,50,49,45]):
        t=.34+2.45*i
        synth(m,t,n-12,2.88,-7,'under',a=.64,r=.69)
        held(m,t+.11,[n,n+12,n+19],-13.8,2.7,.68)
        for j in range(2):m.note(t+.28*j,'felt',n+24,1.21,-9-3*j,-.55*j+.3,1,colour=2800,r=.41)
    chime(m,8.04,42,-4,.12,4.1)
    beacon(m,9.25,66,-15,-.17)
    lift(m,10.5,3.15,-2,.25,-3)
    for i,(t,d,n,top) in enumerate([
        (10.5,1.5,30,57),(12,1.5,26,54),(13.5,1.5,28,56),(15,2,30,57),
        (17,1.5,30,61),(18.5,3,26,57),(21.5,2,28,56),(23.5,3,30,61),
        (26.5,2,26,62),(28.5,2,28,64),(30.5,2,30,66),(32.5,2,30,61)]):
        gain=-3 if 15<=t<18.5 else 0
        synth(m,t,n,d+.2,-5.5+gain,'under',a=.029,r=.29)
        if i in (0,3,5,7,9,10):growl(m,t,n+12,d+.105,-5+gain)
        if i in (0,1,2,5,7,8,9,10):
            m.note(t+.03,'horn',top-12,d+.4,-8.2+gain,.35,2,a=.24,r=.37,colour=3900)
            m.note(t,'trb',n+17,d,-10+gain,-.38,2,a=.099,r=.28,colour=2700)
        held(m,t-.12,[top,top+7],-11.5+gain,d+.36)
        for j in range(int(d*4)):
            k=j%8;beat=t+j*.25
            a=(0,7,12,7,12,19,12,7)[k]
            m.note(beat+jitter(.004),'csp',n+12+a,.335,(-6 if k in (0,4,6) else -9)+gain,-.19,2,a=.005,r=.055)
            m.note(beat+.016,'spic',n+24+a,.33,(-8 if k in (0,4) else -12)+gain,.36,2,colour=4900,r=.091)
            if k%2==0:tick(m,beat,-18+gain,k*.1-.31)
            if k in (3,6):tom(m,beat,-12.8+gain,k-7,.4-k*.13)
        drum(m,t,-4.2+gain,n+7,2 if i in (0,5,8,10) else 1)
        for j in range(int(d)):
            if t+j+.51<34:snare(m,t+j+.5,-12+gain,(i+j)%2==0)
    for t,d in [(15,1.8),(18.5,2.3),(23.5,1.2),(26.5,2.32),(30.5,1.94),(34,2.9)]:
        lift(m,t,d,-7.8 if t<25 else -4.8,-.28)
    for t in [10.5,18.5,26.5,30.5]:plunge(m,t,-4.2,1.76,30)
    m.hit(30.53,'gongHit',-9.2,.33,-5,d=4.38)
    chime(m,30.52,42,-3,.14,5.05)
    # The music drops out while the two answers carry across the static.
    m.x[ns(34.37):]*=env(48-34.37,[(0,1),(1.09,0),(13.63,0)])[:,None]
    held(m,39.97,[42,57,61],-15.6,4.2,.64)
    synth(m,40.2,30,4.2,-9,'under',a=1.7,r=.8)
    m.note(41.09,'felt',73,2.23,-9,v=1,r=.6)
    m.note(41.45,'felt',69,2.13,-10,v=1,r=.72)
    lift(m,44.5,1.63,-8.7,.16)
    drum(m,44.5,-4,35,2)
    plunge(m,44.5,-6,2.72,30)
    held(m,44.15,[42,54,57,64],-10.3,3.66)
    chime(m,44.49,42,-8,-.12,3.45)
    beacon(m,44.56,66,-9,.38,True)
    return m,1.92,.22

def score(film,out):
    rng.bit_generator.state=np.random.default_rng(2418 if film=='home' else 2419).bit_generator.state
    used.clear()
    m,length,wet=(letter if film=='home' else transmission)()
    bus=m.x+verb(m.x,impulse(length)) * wet
    bus=band(bus,33,15800)
    bus=fade(normal(bus),.27,.79)
    sf.write(out/(film+'_score.wav'),bus,SR,subtype='PCM_24')
    (out/(film+'_instruments.json')).write_text(json.dumps(sorted(used),ensure_ascii=False,indent=2),encoding='utf8')
    print(film,len(bus)/SR,len(used),'instruments',round(float(level(rms(bus))),1),'RMS',flush=True)

if __name__=='__main__':
    select_bank()
    out=ROOT/'Runs/sound240'
    out.mkdir(parents=True,exist_ok=True)
    for f in sys.argv[1:] or NAMES:score(f,out)
