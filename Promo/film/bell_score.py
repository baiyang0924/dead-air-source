"""Two original 2.5 cues. The call A-E-F appears first as a pitched bell,
then as a brass line, and finally as the three tones of the playback."""
from bell_edit import ROOT,SECONDS,NAMES
import chamber as ch
from design import *
import soundfile as sf
import sys,json
out=ROOT/'Runs/sound250'
out.mkdir(exist_ok=True,parents=True)

def tower(m,t,d,n,voicing,energy=1):
    # 3+3+2 metre in the bowed ostinato, kept off the centre dialogue track.
    g=-6+2.9*energy
    synth(m,t,n,d+.24,g-2.7,'under',a=.038,r=.38)
    if energy>1:growl(m,t+.008,n+12,d+.02,g-4,pan=-.13)
    for k,step in enumerate((0,7,12,15,12,7,12,7)):
        u=t+k*d/8.
        strength=0 if k in (0,3,6) else -5.2
        if energy>.45:
            note=step+n+12
            m.note(u+jitter(.004),'csp',note,d*.16,g-3.7+strength,-.23,2,r=.081)
            m.note(u+.01,'spic',note+12,d*.139,g-7.8+strength,.39,2,colour=4200,r=.063)
        if k in (0,3,6):tom(m,u,g-8.2+energy*1.42,k-6,.38-k*.14)
        if energy>=1 and k in (2,5,7):tick(m,u,-17.4,.54-k*.12)
    if energy>.66:
        drum(m,t,g-.6,n+6,1 if energy<1.4 else 2)
        if energy>1:snare(m,t+d*.5,g-8.9,True)
    if energy>1.05:
        for j,tag in enumerate(('trb','horn','horn')):
            m.note(t+.018*j,tag,voicing[j],d+.21,g-4-j*1.77,(-.41,.28,.48)[j],2,a=.087+j*.077,r=.31,colour=3190)
    ch.held(m,t-.06,[voicing[1],voicing[2]+7],g-7.2,d+.39,.88)

def playbell():
    m=Mix(SECONDS['bell'])
    plunge(m,.028,-2.7,1.71,33)
    ch.chime(m,.019,45,-3,-.32,1.94)
    drum(m,.703,-4.3,29,2)
    rush(m,.94,.349,-9.6,True,-.14)
    for i,(t,n) in enumerate([(1.44,57),(2.04,64),(2.67,65),(5.09,52),(7.48,53),(9.11,52)]):
        m.note(t,'felt',n,2.51,-7.5-.7*i,-.24+i*.071,1,colour=4100,r=.71)
    ch.held(m,2.11,[45,52,60],-16,3.83,.6)
    ch.held(m,6.74,[41,52,57],-13.7,4.15,.64)
    lift(m,11.28,2.8,-10.5,.27)
    ch.chime(m,11.54,45,-.91,-.05,5.1)
    ch.held(m,11.64,[45,52,53],-12.9,3.57)
    for j,(t,d,n,notes,e) in enumerate([
      (12.70,1.75,33,(45,52,57),.47),(14.45,1.75,32,(44,52,57),.73),
      (16.20,2.,29,(41,48,57),1.65),(18.20,2.,28,(40,50,56),1.19),
      (20.20,1.5,33,(45,52,57),1.37),(21.70,2.,31,(43,50,59),1.6),
      (23.70,1.93,29,(41,48,60),1.41),(25.63,1.57,28,(40,47,62),.76),
      (27.335,1.455,33,(45,52,64),1.32),(28.79,2.24,29,(41,52,65),.74),
      (31.03,1.27,31,(43,50,67),1.54),(32.30,2.4,28,(40,47,64),1.27)]):
        tower(m,t,d,n,notes,e)
    for t,d in [(16.2,2.33),(20.19,1.78),(23.7,1.84),(27.18,1.37),(31.03,2.3),(34.7,2.84)]:
        lift(m,t,d,-7.6,.21)
    m.hit(27.334,'gongHit',-4.9,.11,-4,d=4.3)
    ch.chime(m,27.41,45,-2,-.32,3.98)
    plunge(m,34.7,-4.1,2.41,26)
    ch.held(m,34.58,[33,48,52],-12.3,2.65)
    # Leave the bent bell and a held breath alone before the second timeline.
    m.note(39.97,'felt',69,2.3,-9.1,v=1,r=.6)
    m.note(40.35,'felt',76,2.4,-10.2,v=1,r=.67)
    m.note(40.73,'felt',77,2.98,-7.4,v=1,r=.7)
    ch.held(m,41.96,[33,52,65,71],-11.3,3.26,.66)
    for j in range(10):
        t=42.73+.535*j
        tick(m,t,-16+j*.57,.33*(-1)**j)
        synth(m,t,33,.39,-11+j*.36,'motor',a=.019,r=.13)
        m.note(t+.009,'spic',[64,69,76,72,71][j%5],.42,-14+j*.7,-.28,v=1,colour=3100)
    ch.held(m,45.86,[33,52,60,69],-12.7,3.67,.71)
    lift(m,50.43,4.81,-5.5,-.21)
    m.x[ns(50.08):]*=env(m.d-50.08,[(0,1),(.35,0),(m.d-50.08,0)])[:,None]
    # Soundstage opens after the flash. Give the first wave to the effects.
    for k,(t,n) in enumerate([(51.22,33),(53.03,29),(55.09,31)]):
        synth(m,t,n,2.7,-6,'under',a=.213,r=.61)
        ch.held(m,t,[n+12,n+24,n+36,n+43],-11.7+.41*k,2.93)
    for j,(t,d,n,notes,e) in enumerate([
        (56.93,1.11,29,(41,48,60),1.1),(58.04,2.43,33,(45,52,60),1.69),
        (60.47,2.80,29,(41,52,65),1.74),(63.27,1.50,31,(43,50,64),1.54),
        (64.77,2.40,28,(40,50,64),1.32)]):
        tower(m,t,d,n,notes,e)
    for t in (56.93,60.47,64.77,67.17):lift(m,t,2.23,-5.43,-.46)
    for j,(t,n,top) in enumerate([(67.17,33,69),(69.32,29,76),(71.47,31,77),(73.01,28,76)]):
        synth(m,t,n,2.73,-4.9,'under',a=.053,r=.56)
        if j==0:m.hit(t,'gongHit',-3.1,-.08,-7,d=5.73)
        ch.held(m,t-.22,[n+12,top-12,top,top+7],-8.6,2.76)
        for k,voice in enumerate((n+12,top-12,top)):
            m.note(t+.053*k,'horn' if k else 'trb',voice,2.54,-5.4-k*1.8,.39-k*.39,v=2,a=.17,r=.58,colour=3620)
        if j<3:drum(m,t,-3.6,38,2)
    m.x[ns(74.13):]*=env(m.d-74.13,[(0,1),(1.5,0),(m.d-74.13,0)])[:,None]
    # The same bell is heard on the narrow channel, then fills both speakers.
    tape=Mix(4.06)
    ch.chime(tape,0,45,0,.13,4.)
    m.add(81.53,band(tape.x,332,3971),-9.7,-.08)
    ch.chime(m,82.44,45,-2.3,.23,3.72)
    ch.held(m,82.27,[45,52,57,64,69],-9.1,3.63,.78)
    plunge(m,82.45,-5.9,2.01,33)
    for i,n in enumerate([69,76,77,76]):
        m.note(82.44+.51*i,'felt',n,2.7,-6.2-i*1.4,-.22+i*.12,1,r=.71)
    return m,1.86,.21

def closeup():
    m=Mix(SECONDS['monitor'])
    # An intimate acoustic version of the theme, using a shorter room response.
    chords=[
      (38,45,53,57,64),(36,43,52,55,62),(34,41,50,53,60),(33,40,48,57,64),
      (38,45,53,57,62),(41,48,52,57,64),(36,43,50,55,62),(33,40,52,57,64),
      (34,41,50,53,60),(36,43,52,55,62),(38,45,53,57,64),(33,40,49,52,64),
      (34,41,50,57,65),(36,43,52,55,67),(38,45,50,57,64),(41,48,55,57,64),
      (34,41,50,57,65),(36,43,52,57,64),(38,45,53,57,62),(38,45,50,57,64)]
    melody=[69,76,77,76,72,69,67,69,65,67,69,73,74,76,77,76,74,72,69,62]
    for j,c in enumerate(chords):
        t=.12+j*2.5
        loud=-1.88 if j in (1,2,11,15,17) else 0.
        m.note(t,'felt',c[0],3.11,-7.1+loud,-.18,1,colour=1940,r=.91)
        for k in range(6):
            n=c[(1,3,4,2,3,2)[k]]
            if j in (0,1,2,18,19) and k%2==1:continue
            m.note(t+k*2.5/6+jitter(.009),'harp',n,1.39,-10.1-k*.8+loud,(-1)**k*.36,1,a=.014,r=.42,colour=4100)
        m.note(t+.047,'felt',melody[j],2.31,-4+loud,.135,v=1,r=.62,colour=3880)
        if j in (4,6,9,12,14,16,18):
            m.note(t+1.31,'felt',melody[j]+(2 if j%4 else -3),1.6,-7.1,.11,v=1,r=.57)
        if j>1 and j<19:
            ch.held(m,t-.09,[c[1],c[3]],-14.8+loud,2.82,.63)
        if 2<j<10:
            for k in (0,3,6):
                tick(m,t+.3125*k,-23+k*.53,.44-k*.15)
            synth(m,t,c[0]-5,2.63,-11.8,'under',a=.22,r=.46)
    ch.chime(m,46.42,57,-10.9,.14,3.59)
    return m,1.38,.26

if __name__=='__main__':
    ch.select_bank()
    for film in sys.argv[1:] or NAMES:
        rng.bit_generator.state=np.random.default_rng(2513 if film=='bell' else 2514).bit_generator.state
        used.clear()
        m,length,wet=(playbell if film=='bell' else closeup)()
        bus=m.x+verb(m.x,impulse(length))*wet
        bus=fade(normal(band(bus,31,17100)),.038,.71)
        assert len(bus)==SECONDS[film]*SR and np.isfinite(bus).all()
        sf.write(out/(film+'_score.wav'),bus,SR,subtype='PCM_24')
        (out/(film+'_instruments.json')).write_text(json.dumps(sorted(used),ensure_ascii=False,indent=2),encoding='utf8')
        print(film,len(bus)/SR,len(used),'instruments',round(float(level(rms(bus))),1),'RMS',flush=True)
