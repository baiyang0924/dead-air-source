"""DEAD AIR 2.4 stereo post. Keep dialogue, Foley, score and client audio separate."""
import sys,math,re,json,subprocess as sp
from room_edit import *
import chamber as ch
from palette import Mix,fade,normal,verb,impulse,env,band,filt,rms,level,ns,db,time,rng,pi,tau
from design import rush
import numpy as np
import soundfile as sf
from scipy import signal
out=ROOT/'Runs/sound240'
out.mkdir(exist_ok=True,parents=True)

def volume(x,target,maxgain=21):
    return x*min(db(maxgain),db(target)/max(1.e-8,rms(x)))

def read(p):
    x,s=sf.read(p,dtype='float32')
    assert s==RATE and np.isfinite(x).all()
    return x

def write(p,x):
    assert np.isfinite(x).all()
    sf.write(out/(p+'.wav'),x,RATE,subtype='FLOAT')

def noise(d,lo=150,hi=3700):
    return normal(band(rng.normal(size=ns(d)),lo,hi))

def ping(m,t,f,d,g,p=0):
    v=time(d)
    x=(np.sin(tau*f*v)+.10*np.cos(tau*f*2.005*v))*np.exp(-v*4.8/d)
    m.add(t,normal(fade(x,.006,.082)),g,p)

def knock(m,t,g,p=0,f=270):
    # Two layers of a finger on a hollow polymer cup. Avoid copying either tap.
    v=time(.32)
    x=noise(.32,300,9200)*np.exp(-v*155.)*5.8
    for k,a,d in ((1,1.,32),(1.65,.61,44),(3.72,.45,50),(6.316,.28,75),(8.96,.32,87)):
        x+=a*np.sin(tau*f*k*v+.26*np.exp(-v*79))*np.exp(-v*d)
    m.add(t,normal(fade(x,.00053,.043),1184),g,p)
    m.add(t+.019,normal(fade(x[::-1][-1190:],.002,.01),700),g-13,-p)

def gate(m,t,d,g,p=0):
    # Carrier, opening contact, burst, squelch closure.
    d+=.24
    v=time(d)
    mod=(.87+.10*np.cos(410*v)+.22*np.sin(47*v))
    sq=env(d,[(0,0),(.014,1),(.076,.13),(d-.161,.077),(d-.105,.78),(d-.053,.56),(d,0)])
    x=fade(noise(d,560,6600)*mod*sq,.003,.023)
    m.add(t-.096,normal(x),g,p)
    knock(m,t-.105,g-3,p,630)
    knock(m,t+d-.139,g-5,p,524)

def voice(film):
    m=Mix(SECONDS[film]);fx=Mix(m.d)
    duck=np.zeros(len(m.x),'f4')
    for at,i,start,end,d,words,gain in WORDS[film]:
        v=read(ROOT/'Promo/voice/room'/f'{i:02}.wav')[ns(start):ns(end)]
        v=band(v,78 if i not in (13,15,16) else 58,13500)
        v=np.tanh(volume(v,-17.7)*1.48)
        if film=='home':
            # A close phone message with its own soft, natural high end.
            v=.77*band(v,104,10400)+.23*v
            if i in (2,4):v+=.21*band(v,1650,5500)
            else:v-=.095*band(v,3650,9100)
            pan=-.035
        else:
            remote=i not in (13,15,16)
            air=band(np.tanh(3.4*band(v,318,3660)),240,4460)
            air=volume(air,-14,16)
            mix=.81 if remote else .32
            v=mix*air+(1-mix)*v
            pan=-.153 if remote else .111
            gate(fx,at,len(v)/RATE,-13.5 if remote else -18,pan)
        v=fade(volume(v,-16.9+gain,14),.006,.024)
        m.add(at,v,pan=pan)
        for lag,vol in [(.041,-21.4),(.097,-25.5),(.146,-31.2)]:
            m.add(at+lag,v,vol,-.31 if lag==.097 else .34)
        a=ns(at-.175);b=min(len(duck),ns(at+len(v)/RATE+.34))
        curve=env((b-a)/RATE,[(0,0),(.169,1),(len(v)/RATE+.174,1),((b-a)/RATE,0)])
        duck[a:b]=np.maximum(duck[a:b],curve)
    m.x+=verb(m.x,impulse(.56 if film=='home' else .88,140,4700))*.096
    return m.x,fx,duck

def steps(m):
    # Quiet fabric, sole and room reflection, edited to the door passage.
    for j,t in enumerate([4.45,4.99,5.56,6.13,6.72,7.33,7.88,8.43,9.01,9.63,10.28,11.07,
                          14.39,15.04,15.73,16.42,26.38,27.13,27.9,28.69,40.38,41.2,42.03]):
        p=(-.12 if j%2 else .11);g=-19+rng.uniform(-1.2,1.1)
        v=time(.275);pitch=rng.uniform(60.,77.)
        body=np.sin(tau*pitch*v+1.-np.exp(-v*144.))*np.exp(-v*32.)
        x=noise(.275,64,912)*np.exp(-v*28)+body*.25
        m.add(t,normal(fade(x,.002,.036)),g,p)
        m.add(t-.049,normal(fade(noise(.176,1380,5310),.046,.115)),g-6,p)
        m.add(t+.071,normal(fade(noise(.18,330,1100),.015,.135)),g-6,p)

def postcard(fx):
    for i,f in enumerate((740,987,1109)):ping(fx,.20+i*.092,f,.24,-11-i*2,-.038)
    steps(fx)
    m=fx
    knock(m,12.32,-11,.18,447)
    for i,f in enumerate([1590,2100]):ping(m,12.344+i*.089,f,.16,-12,.14)
    for t,g,f in [(13.42,-6,251),(13.49,-12,478),(14.04,-11,191),(16.66,-9,188),(16.76,-8,322)]:
        knock(m,t,g,-.27,f)
    m.add(13.55,fade(noise(.55,931,2680),.119,.25),-22,-.27)
    m.add(19.96,fade(noise(4.46,220,1810),.45,.69),-27,.22)
    # Passing the desk fans, the loggia and the dryer.
    for i,(t,d,f,g) in enumerate([(26,14.6,90,-23),(42.6,4.8,67,-19)]):
        v=time(d)
        tone=np.sin(tau*(f*v+.09*np.sin(6.3*v)))+.21*np.sin(tau*f*2*v)
        x=noise(d,120,760)+normal(tone)*.24
        m.add(t,fade(x,.91,1.2),g,-.49 if i else .28)
    m.add(41.23,fade(noise(15,160,2050),2.24,2.31),-22.1,.22)
    for i,f in enumerate([987,740]):ping(m,56.11+i*.117,f,.37,-12,-.073)
    m.add(56.04,fade(noise(.12,980,3790),.044,.068),-25)
    return m

def breaking(m,t,g,pan,pitch):
    # A short low-mid knock stays audible on a phone. Leave the first forty
    # milliseconds centred, then let the smaller sounds open out in stereo.
    v=time(.62)
    ring=np.sin(tau*(v*pitch+1.92*(1.-np.exp(-v*39.))))*np.exp(-v*13.1)
    knock=normal(noise(.62,107,540)*np.exp(-v*19))*5.4
    grit=normal(noise(.62,610,4800)*np.exp(-v*28))*3.8
    x=np.tanh((ring*.64+knock+grit)*1.42)
    m.add(t,normal(fade(x,.0015,.19),1640),g,pan*.34)
    m.add(t+.077,normal(fade(filt(x,1650),.006,.15)),g-8,-pan)
    body=normal(noise(.91,60,267)*np.exp(-time(.91)*3.95))
    m.add(t+.034,fade(body,.016,.28),g-2.3,pan)
    for j in range(21):
        d=rng.uniform(.068,.4)
        lag=.064+(j/21)**1.55*.94+rng.uniform(-.016,.024)
        f=rng.uniform(334,1985)
        v=time(d)
        a=np.sin(tau*f*v)*.23+np.sin(tau*f*1.74*v)*.15
        y=(a+noise(d,900,6490)*5.7)*np.exp(-v*(45.+48*rng.random()))
        m.add(t+lag,normal(fade(y,.0018,.02),610),g-rng.uniform(15,25)-lag*9,
              rng.uniform(-.84,.84))
    # Restrained glass/metal resonance behind the crumbling material.
    ping(m,t+.20,pitch*12,.43,g-22,-pan)
    ping(m,t+.262,pitch*17.81,.46,g-25,pan)

def dispatch(fx):
    m=fx
    gate(m,.16,.33,-13,.29)
    ping(m,.38,1841,.226,-17.1,.24)
    for j in range(10):
        knock(m,j+.48,-22 if j<7 else -15,(-1)**j*.43,460 if j%2 else 360)
    for t,d,g in [(2.98,.53,-19),(7.26,.41,-17),(36.22,.52,-16),(39.84,.48,-17)]:
        m.add(t,fade(noise(d,215,4820),.1,.26),g,.32)
    for t,d,g,p in [(10.5,.63,-6,-.51),(12,.42,-11,.35),(13.47,.54,-9,-.54),
                    (18.46,.85,-8,.28),(21.37,.67,-5,-.32),(23.38,.64,-9,.28),(28.49,.51,-9,.23)]:
        rush(m,t,d,g,True,p)
    for t,d in [(20.55,2.1),(23.67,.78),(24.94,1.73),(30.15,.61)]:
        v=time(d)
        y=noise(d,80,6130)*(.45+.43*np.cos(16*v))
        m.add(t,fade(normal(y),d*.19,d*.42),-12,.39)
    # The game's impact is kept intact. Add a long, distant reflection.
    for t,g,n in [(27.036,-2,26),(31.575,.2,27),(32.91,-5,28)]:
        ch.plunge(m,t,g,2.5,n)
        x=noise(2.14,44,600)*np.exp(-time(2.14)*2.58)
        m.add(t+.056,normal(fade(x,.071,.59)),g-1,.32)
        m.add(t+.24,normal(fade(x,.151,.45)),g-3,-.46)
    breaking(m,27.032,3.25,.24,89)
    breaking(m,27.837,-1.81,-.47,104)
    breaking(m,31.573,3.9,-.26,78)
    breaking(m,32.913,.2,.45,101)
    m.add(33.,fade(noise(2.49,2060,5450),1.91,.061),-15,.14)
    m.add(35.376,fade(noise(.17,430,6800),.035,.016),-5,-.12)
    v=time(4.3)
    m.add(35.58,normal(fade(np.sin(tau*1795.1*v)*np.exp(-v*1.07),.09,.81)),-22,.05)
    for t,f,g in zip(TAPS,[172.,155.],[2.,1.7]):
        v=time(.22)
        thump=(np.sin(tau*f*v+.71*np.exp(-v*220.))+ .3*np.sin(tau*f*2.64*v))*np.exp(-v*62.)
        knuckle=noise(.22,165,3100)*np.exp(-v*89)*7.+noise(.22,1370,6440)*np.exp(-v*227)*2.8
        x=filt(np.tanh(1.32*(thump+knuckle)),3790)
        m.add(t,normal(fade(x,.0009,.048),1240),g,.18)
        m.add(t+.028,normal(fade(x,.002,.038),800),g-17,-.38)
        m.add(t-.011,fade(noise(.155,135,2100),.013,.129),-17,-.14)
    m.add(39.43,fade(noise(.59,430,3400),.021,.386),-24,.12)
    m.add(41.1,fade(noise(1.75,212,3810),.23,.75),-26,-.22)
    return m

def build(film):
    rng.bit_generator.state=np.random.default_rng(4140 if film=='home' else 9141).bit_generator.state
    dialogue,fx,duck=voice(film)
    foley=(postcard if film=='home' else dispatch)(fx).x
    foley=band(foley+verb(foley,impulse(1.1 if film=='home' else 1.54))*.221,32,15800)
    score=read(out/(film+'_score.wav'))
    if film=='home':
        score=volume(score,-23.4)
        foley*=db(-1.15)
    else:
        curve=env(48,[(0,1.),(10,1.),(12,.86),(24,.93),(28.2,1.18),(30.,1.18),(33.,.84),(34,.56),
                       (35,0),(39,0),(40,1.2),(42,1.2),(44.5,.81),(48,.91)])
        bed=env(48,[(0,1.),(26.61,1.),(27.03,.48),(27.49,.65),(28.55,1.),
                    (31.13,1.),(31.56,.45),(31.95,.67),(32.9,.76),(33.6,1.),(48,1.)])
        score=volume(score,-23.7)*(curve*bed)[:,None]
    score*=db(-4.4*duck)[:,None]
    foley*=db(-3.3*duck)[:,None]
    write(film+'_speech',dialogue)
    write(film+'_foley',foley)
    write(film+'_bed',score)
    np.save(out/(film+'_key.npy'),duck)
    print(film,'score voice foley',np.round([level(rms(x)) for x in [score,dialogue,foley]],1))
    write(film+'_dry',np.tanh((dialogue+foley+score)*1.276))

def game(film,folder):
    mix=np.zeros((ns(SECONDS[film]),2),'f4')
    for idx,k,a,n,speed,f,length in sequence(film):
        if k=='black':continue
        camera=read(folder/(k+'.wav'))[a*800:(a+n)*800]
        assert len(camera)==n*800
        if speed!=1:
            camera=signal.resample_poly(camera,speed,1,axis=0)
        assert len(camera)==length*RATE//FPS[film]
        src=level(rms(camera))
        if film=='home':
            target=-34 if k=='entry' else -37
            ceiling=-18.6
        elif k=='dispatch':
            target=-34
            ceiling=-24
        elif k=='evening':
            target=-39
            ceiling=-30
        else:
            target=-24 if k in ('peal','traffic','eave') else -25.5
            if idx in (3,13):target=-27.6
            ceiling=-6.7
        y=volume(camera,target,19)
        y*=min(1.,db(ceiling)/max(1e-6,abs(y).max()))
        print(k,idx,'%.2f -> %.2f dB'%(src,level(rms(y))))
        pos=f*RATE//FPS[film]
        mix[pos:pos+len(y)]+=fade(y,.014,.041)
    return mix

def master(film,folder):
    voice=read(out/(film+'_speech.wav'))
    music=read(out/(film+'_bed.wav'))
    foley=read(out/(film+'_foley.wav'))
    key=np.load(out/(film+'_key.npy'))
    native=game(film,folder)
    write(film+'_client',native)
    acc=music+foley+native*db(-4.4*key)[:,None]
    final=fade(np.tanh((voice+acc)*1.09),.055,.42)
    write(film+'_full',final)
    finish_master(out,film,len(voice))

def finish_master(out,film,samples):
    # Measure first. The final AAC stream is checked separately after mux.
    name=out/(film+'_full.wav')
    aim='loudnorm=I=-15.1:LRA=10:TP=-1.85'
    cmd=['ffmpeg','-nostdin','-hide_banner','-y','-i',str(name)]
    r=sp.run(cmd+['-af',aim+':print_format=json','-f','null','-'],stderr=sp.PIPE,check=True)
    stats=json.loads(re.findall(rb'\{[^{}]*"input_i"[^{}]+\}',r.stderr)[-1])
    opts=':'.join(('measured_I='+stats['input_i'],'measured_TP='+stats['input_tp'],
                   'measured_LRA='+stats['input_lra'],'measured_thresh='+stats['input_thresh'],
                   'offset='+stats['target_offset'],'linear=true'))
    target=out/(film+'_master.wav')
    sp.run(cmd+['-loglevel','error','-af',aim+':'+opts+',aresample=48000,apad,atrim=end_sample='+str(samples),
                '-ar','48000','-c:a','pcm_s24le',str(target)],check=True)
    assert len(read(target))==samples
    print(target,stats)

if __name__=='__main__':
    for film in sys.argv[2:] or NAMES:
        build(film)
        if len(sys.argv)>=2 and sys.argv[1]!='dry':master(film,ROOT/'Runs'/sys.argv[1])
