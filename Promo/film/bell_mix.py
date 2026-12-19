"""Original post for Whiteout and Sound Check. Dialogue and score stay clean.
Cut stereo game sound on the same 60 Hz boundaries as its picture.
"""
import sys
from bell_edit import *
from room_mix import volume,read,noise,ping,knock,gate,breaking,finish_master
from palette import Mix,fade,normal,verb,impulse,env,band,filt,rms,level,ns,db,time,rng,pi,tau
from design import rush,plunge
import numpy as np
import soundfile as sf
from scipy import signal

out=ROOT/'Runs/sound250'
out.mkdir(exist_ok=True,parents=True)

def write(p,x):
    assert np.isfinite(x).all()
    sf.write(out/(p+'.wav'),x,RATE,subtype='FLOAT')

def voice(film):
    m=Mix(SECONDS[film])
    fx=Mix(m.d)
    duck=np.zeros(len(m.x),'f4')
    for at,i,d,words,gain in CUES[film]:
        source=read(ROOT/'Promo/voice/bell'/f'{i:02}.wav')
        span=len(source)/RATE
        assert span<d+.06
        v=band(source,85 if i in REMOTE else 60,14600)
        v=np.tanh(volume(v,-17.)*1.33)
        v-=band(v,5100,9000)*.111
        radio=volume(band(np.tanh(3.2*band(v,284,3720)),221,4400),-14.)
        pan=-.136 if i in REMOTE else .099
        amount=(.68 if film=='bell' else .38) if i in REMOTE else .13
        # Keep the recording near the ear as the camera pulls away.
        if i in (8,9,10):amount*=.61
        v=fade(volume(radio*amount+v*(1.-amount),-16.85+gain),.005,.014)
        m.add(at,v,pan=pan)
        if i in REMOTE or i in (4,10):gate(fx,at,span,-15.5 if film=='bell' else -20.5,pan)
        for lag,trim in ((.052,-23.),(.128,-25.),(.19,-30.)):
            m.add(at+lag,band(v,126,4870),trim,.41 if lag==.128 else -.55)
        a=ns(at-.177);b=min(len(duck),ns(at+span+.383))
        key=env((b-a)/RATE,[(0,0),(.173,1),(span+.18,1),((b-a)/RATE,0)])
        duck[a:b]=np.maximum(duck[a:b],key)
    m.x+=verb(m.x,impulse(.79 if film=='bell' else .46,170,5500))*.085
    return m.x,fx,duck

def roll(m,at,d,g,pan):
    # Body, textured air and a far reflection arrive at separate times.
    v=time(d)
    cone=np.sin(tau*(43*v+1.87*(1.-np.exp(-v*28))))*np.exp(-5.6*v/d)
    grain=noise(d,46,191)+.43*noise(d,194,491)
    amp=np.exp(-v*3.44/d)*(.81+.146*np.cos(26*v)+.084*np.sin(19*v))
    x=np.tanh(cone*.88+grain*6.6*amp)
    m.add(at,normal(fade(x,.008,.34)),g,pan*.25)
    for j in range(2):
        x=(noise(d,108,1801)+.17*noise(d,2500,5200))*amp
        m.add(at+.077+j*.149,normal(fade(x,.097,.26)),g-6.2-j*2,(-1)**j*.67)
    m.add(at+.285,fade(noise(d,65,297),.25,d*.72),g-5,-pan)

def slam(m,t,g):
    # Give the two big transients different weights across the stereo image.
    v=time(1.68)
    phase=tau*(41*v+2.43*(1.-np.exp(-v*38))+.24*np.sin(15*v))
    bass=(np.sin(phase)+.43*np.sin(phase*2)+.14*np.sin(phase*3))*np.exp(-3.95*v)
    snap=noise(1.68,560,7390)*np.exp(-v*76)
    gravel=noise(1.68,141,810)*np.exp(-v*8.1)
    core=np.tanh(1.13*bass+9.2*snap+4.*gravel)
    m.add(t,normal(fade(core,.0011,.32),1384),g)
    for lag,p,loss in ((.137,.61,-6.),(.278,-.58,-8.4),(.533,.31,-11.),(.71,-.51,-13.6)):
        echo=normal(filt(core,2420-lag*1740))
        m.add(t+lag,fade(echo,.011,.256),g+loss,p)

def strike(m,t,level,tape=False):
    # Two slightly detuned faces share a low hum. Keep a brighter third and
    # quint to carry the strike on small phone speakers.
    d=2.7 if tape else 4.04
    v=time(d)
    x=np.zeros(len(v),'f4')
    for f,a,r in [(110,.37,1.26),(220,.82,1.35),(262,.42,1.57),(330,.24,2.11),
                  (441,.73,1.39),(614,.22,3.16),(747,.39,1.98),(922,.14,3.37),(1210,.21,4.1),
                  (1456,.23,4.3),(1780,.125,7.89),(2394,.06,12.8)]:
        x+=a*(.67*np.sin(tau*f*v)+.33*np.sin(tau*f*1.0026*v))*np.exp(-v*r)
    x+=noise(d,409,3860)*np.exp(-v*64.)*3.34
    x=normal(fade(band(x,330,3730) if tape else x,.0022,.7))
    m.add(t,x,level,-.07)
    for lag,p,g in ((.172,.46,-9),(.28,-.59,-11),(.482,.4,-13.6),(.83,-.55,-17.9)):
        m.add(t+lag,x,level+g,p)

def bell(m):
    strike(m,11.54,1.1)
    strike(m,27.42,-5.3)
    strike(m,81.53,-4.8,True)
    strike(m,82.44,.85)
    slam(m,27.342,1.35)
    slam(m,50.974,3.1)
    breaking(m,.045,-1.7,-.28,100)
    rush(m,.65,.48,-4.3,True,.42)
    roll(m,.712,.91,-1.6,.45)
    gate(m,1.39,.36,-10.2,.03)
    ping(m,1.515,1018,.265,-13,-.13)
    # The tower mechanism anticipates the bell motif.
    for j in range(6):
        knock(m,5.44+j,-20.4 if j<2 else -13.2,(-1)**j*.25,350 if j%2 else 270)
    for t,d in [(4.44,.41),(10.51,.23),(13.5,.41),(40.96,.42),(79.56,.7)]:
        m.add(t,fade(noise(d,317,3210),d*.24,d*.56),-20,.28)
    for t,f in ((13.68,762),(15.16,988),(43.733,910),(44.95,1190)):
        ping(m,t,f,.27,-14,.18)
    for t,d,g,p in ((16.19,.86,-6,-.43),(19.16,.62,-7,.65),(21.21,.6,-7,-.53),
                    (23.7,.83,-5,.26),(25.71,1.3,-4,.27),(29.67,1.,-5,.41),
                    (31.05,.62,-8,-.5),(34.7,.64,-6,.31),(45.94,.9,-9,.26),
                    (47.56,.57,-7,-.63),(50.32,1.58,-4,.31)):
        rush(m,t,d,g-2.35,True,p)
    for j in range(7):
        d=.55+.06*j;v=time(d)
        x=noise(d,641,3129)*.54+normal(np.sin(tau*(670*v-180*v*v+1.5*np.sin(34*v))))
        m.add(21.8+.55*j,fade(x,.284,.18),-12+j*.33,(-1)**j*.53)
    # Tower clock, lower colonnade and the long wing.
    for t,p,g,f in [(27.338,-.33,.48,91),(27.62,.48,-3,113),(27.91,-.19,-6,81),
                    (28.33,.41,-3,118),(29.055,.32,-3.,82),(29.78,-.43,-1.8,124),
                    (31.09,-.17,.4,87),(32.4,.54,-3.,93),(33.23,-.47,-4,113),
                    (34.87,.26,-2.7,78),(35.49,-.48,-5.,117),(36.04,.46,-7.8,84)]:
        breaking(m,t,g,p,f)
    for t,d,g,p in ((27.392,3.28,-1.5,.38),(30.03,2.2,-3.7,-.33),(32.33,3.1,-4,.4),(34.9,4.1,-4,-.39)):
        roll(m,t,d,g,p)
    ping(m,29.94,358.42,3.5,-13.,-.2)
    ping(m,30.06,522.12,3.,-18.,.31)
    for t,g in ((37.4,-16),(39.5,-21),(40.39,-21)):
        knock(m,t,g,.55,180)
    # Negative space before the white frame. An almost dry hit, then a
    # slow pressure roll and separate fracture cascades on the next cuts.
    breaking(m,50.973,2.22,-.12,106)
    plunge(m,51.007,-3.4,2.4,28)
    roll(m,51.05,5.7,1.27,.14)
    for t,d,g,p in ((53.15,4.6,-1.1,.59),(55.48,3.8,-2.9,-.67),
                    (57.55,4.3,-3.4,.55),(60.56,4.1,-2.7,-.35),(63.54,3.6,-2.7,.37),
                    (65.18,4.3,-3.5,-.25),(67.33,7.3,-3.3,.59),(71.51,5.4,-5.6,-.47)):
        roll(m,t,d,g,p)
    for t,g,p in ((51.72,-5,.58),(53.18,-2,-.59),(54.49,-3,.52),(56.04,-4,.08),
                  (57.17,-2,-.44),(57.99,-2,.34),(58.74,-2.5,.55),(59.58,-3.,-.61),
                  (60.72,-.3,.34),(61.52,-1.7,-.37),(62.44,-3,.29),(63.52,-2,-.47),(64.18,-5,.31)):
        breaking(m,t,g,p,rng.uniform(71,118))
    for t,d,g,p in ((53.,1.,-2.,-.59),(56.9,1.,-5,.56),(60.45,.8,-5,-.4),
                    (63.29,.58,-8,.42),(67.21,1.96,-3,-.53),(71.3,.73,-7,.56)):
        rush(m,t,d,g-2.35,True,p)
    for i in range(48):
        d=rng.uniform(.41,1.18)
        m.add(65.1+i*.26,fade(noise(d,400,2300),.14,d*.74),-26.-rng.random()*7,rng.uniform(-.73,.73))
    # Replay button click. The recorded and full-band chimes are in the score.
    knock(m,81.27,-6,.11,276)
    knock(m,81.345,-11,.1,463)
    gate(m,81.525,.613,-16.5,.13)
    return m

def monitor(m):
    # Tactile punctuation for the earpiece, sling and sight.
    for at,g,p,f in [(1.23,-11,.25,326),(1.346,-14,.35,525),(2.44,-8,-.31,452),
                     (8.53,-11,.46,147),(9.82,-11,-.19,270),(11.18,-9,.14,675),
                     (13.59,-11,-.08,332),(15.7,-12,-.19,494),(19.71,-9,.12,216),
                     (21.23,-13,-.15,223),(23.02,-17,.25,430),(25.41,-14,-.17,310),
                     (36.7,-11,.36,421),(36.87,-16,.34,633),(41.48,-14,.21,287)]:
        knock(m,at,g,p,f)
    for t,g in ((1.38,-13),(2.558,-15),(12.17,-19),(37.21,-17),(46.44,-13)):
        ping(m,t,1032,.14,g,-.18)
        ping(m,t+.125,1545,.133,g-2,.18)
    for t,d,p in [(4.68,.43,.37),(8.3,.5,-.28),(10.7,.46,.16),(11.24,.29,-.21),
                  (13.56,.4,.45),(16.95,.21,.34),(19.51,.44,.21),(21.2,.33,.34),
                  (22.29,.53,-.3),(28.63,.56,.31),(42.39,.52,-.52),(45.3,.53,.46)]:
        m.add(t,fade(noise(d,240,4130),d*.27,d*.69),-15,p)
    for t,g,p in [(16.99,-11,-.23),(17.38,-14,.13)]:
        v=time(.39)
        m.add(t,normal(fade(np.exp(-v*21)*(noise(.39,92,1500)+np.sin(tau*69*v)*.17),.011,.11)),g,p)
    for t,d,p,f in ((.0,2.48,.35,83),(25.35,12.81,-.31,97),(38.6,2.71,.26,97),(41.26,2.53,.57,63)):
        v=time(d)
        tone=np.sin(tau*f*v+.27*np.cos(v*6))+.22*np.sin(tau*f*2.05*v)
        m.add(t,fade(noise(d,114,961)+normal(tone)*.27,.29,.81),-21,p)
    # Alternating downstroke, key return and the case of the long space bar.
    for at,g in ((31.44,-7),(31.68,-9),(32.002,-9),(32.2,-6),(38.87,-5.8),(39.102,-9)):
        knock(m,at,g,.145,rng.uniform(206,223))
        knock(m,at+.082,g-4,-.07,rng.uniform(417,439))
        v=time(.211)
        x=(noise(.211,1200,6480)+normal(np.sin(tau*873*v))*.54)*np.exp(-v*49)
        m.add(at+.024,normal(fade(x,.002,.08)),g-1,.2)
        m.add(at+.131,normal(fade(x,.003,.07)),g-10,-.27)
    return m

def build(film):
    rng.bit_generator.state=np.random.default_rng(998518 if film=='bell' else 721404).bit_generator.state
    dialogue,fx,key=voice(film)
    bellmix=film=='bell'
    foley=(bell if bellmix else monitor)(fx).x
    foley=band(foley+verb(foley,impulse(1.63 if bellmix else .77))*.185,33,16700)
    music=volume(read(out/(film+'_score.wav')),-24.1 if bellmix else -23.9)
    if bellmix:
        music*=env(86,[(0,1),(24,1),(26.67,.85),(27.12,.54),(27.29,.11),(27.338,.23),(27.81,.87),(34,.88),(36.1,.91),(41.3,1),
                       (47,.91),(50.37,.74),(50.51,0),(50.97,0),(51.7,1),(55,.94),
                       (62,.89),(66,1),(67.14,1.16),(72.,1.22),(75.5,1),(82.3,1),(86,1)])[:,None]
        foley*=env(86,[(0,1.18),(33,1.16),(41,1),(50.3,1),(50.47,0),
                       (50.953,0),(50.963,1.12),(64.7,1.15),(67,1.05),(77,1.13),(86,1.)])[:,None]
    else:foley*=db(1.94)
    music*=db(-4.28*key)[:,None]
    foley*=db(-4.65*key)[:,None]
    write(film+'_speech',dialogue)
    write(film+'_foley',foley)
    write(film+'_bed',music)
    np.save(out/(film+'_key.npy'),key)
    print(film,'voice foley score',np.round([level(rms(x)) for x in [dialogue,foley,music]],1))
    write(film+'_dry',np.tanh((dialogue+foley+music)*1.233))

def game(film,folder):
    mix=np.zeros((ns(SECONDS[film]),2),'f4')
    for idx,k,a,n,slow,f,length in sequence(film):
        pos=f*RATE//FPS[film]
        y=read(folder/(k+'.wav'))[a*800:(a+n)*800]
        assert y.shape==(n*800,2)
        if slow!=1:y=signal.resample_poly(y,slow,1,axis=0)
        assert len(y)==length*RATE//FPS[film]
        src=level(rms(y))
        if k in ('stilllife','evening','dispatch','portrait','study'):
            target=-36
            ceiling=-20.
        elif k=='steady':
            target=-30.5
            ceiling=-14.
        elif idx in (5,7,20,21,22,23,33,34):
            target=-29.7
            ceiling=-12.3
        else:
            target=-23.8 if 24<=idx<=29 or 13<=idx<=16 else -25.25
            ceiling=-7.5
        y=volume(y,target,15)
        y*=min(1.,db(ceiling)/max(1e-6,abs(y).max()))
        print(k,idx,'%.2f -> %.2f dB'%(src,level(rms(y))))
        mix[pos:pos+len(y)]+=fade(y,.014,.041)
    if film=='bell':
        mix*=env(86,[(0,1.),(26.86,1.),(27.244,.24),(27.32,.22),(27.4,1.17),(28.2,1.),(50.32,1.),(50.48,0),(50.959,0),(50.98,1.),(86,1.)])[:,None]
    return mix

def master(film,folder):
    dialogue=read(out/(film+'_speech.wav'))
    music=read(out/(film+'_bed.wav'))
    foley=read(out/(film+'_foley.wav'))
    key=np.load(out/(film+'_key.npy'))
    native=game(film,folder)
    write(film+'_client',native)
    final=fade(np.tanh((dialogue+music+foley+native*db(-5.35*key)[:,None])*1.085),.032,.412)
    write(film+'_full',final)
    finish_master(out,film,len(dialogue))

if __name__=='__main__':
    for film in sys.argv[2:] or NAMES:
        build(film)
        if len(sys.argv)>=2 and sys.argv[1]!='dry':master(film,ROOT/'Runs'/sys.argv[1])
