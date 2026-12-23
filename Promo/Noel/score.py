"""Four new cues to the cut, in stereo at 48 kHz. No downloaded audio.
python Promo/Noel/score.py ABCD
"""
from foley import *
import sys,subprocess as sp,json
from scipy.ndimage import maximum_filter1d,uniform_filter1d

def tap(m,at,sound,v,pan=0.,fx=.14):
    t=time(.55)
    p=m.rand
    if sound=='kick':
        q=55*t+.696*(1.-np.exp(-t*36))+.124*(1.-np.exp(-t*510))
        x=(np.sin(tau*q)+.157*np.sin(tau*2*q))*np.exp(-t/.117)+.108*noise(t,p,280,3810)*np.exp(-t/.007)
        x*=shape(t,.002,.185,.23)
    elif sound=='rim':
        x=(.91*osc(t,386)+.431*osc(t,461)+.33*osc(t,1857))*np.exp(-t/.033)
        x+=.66*noise(t,p,1460,6497)*np.exp(-t/.014)
        x*=shape(t,.0007,.103,.18)
    elif sound=='brush':
        x=(noise(t,p,1725,6950)*.41+noise(t,p,651,2673)*.53)*np.exp(-t/.104)
        x+=.504*osc(t,194)*np.exp(-t/.044)+.17*osc(t,327)*np.exp(-t/.051)
        x*=shape(t,.004,.296,.187)
    elif sound=='clap':
        x=noise(t,p,1190,6891)*.644
        x*=np.exp(-t/.066)+.432*(1.+osc(t,77))*np.exp(-t/.033)
        x*=shape(t,.0014,.164,.176)
    elif sound=='hat':
        x=noise(t,p,4651,11845)*np.exp(-t/.0396)*shape(t,.002,.16,.193)
    elif sound=='roll':
        x=noise(t,p,1105,9500)*shape(t,.496,.499,.05)*.52
        x+=noise(t,p,371,1271)*shape(t,.527,.518,.031)*.649
    elif sound=='timpani':
        x=osc(t+.0048*(1.-np.exp(-t*38)),73.42)*np.exp(-t/.348)
        x+=.388*osc(t,109.25)*np.exp(-t/.284)+.071*noise(t,p,290,4651)*np.exp(-t/.052)
        x*=shape(t,.0041,.285,.261)
    else:raise ValueError(sound)
    m.add(at,x,v,pan,fx)

def tones(notes):return [pitch(n) for n in notes.split()]
def highlight(m,t,n,v,style=0,unit=.25):
    pan=m.rand.uniform(-.262,.236)
    if style==0:
        m.note('piano',t,n-12,.84*v,unit*4.99,-pan,.37)
        m.note('celesta',t+.004,n,.91*v,2.06,pan,.396)
    if style==1:
        m.note('pizz',t,n-12,.97*v,unit*1.74,-pan,.214)
        m.note('box',t+.002,n,.869*v,.927,pan,.225)
        m.note('celesta',t+.004,n-12,.47*v,.76,-pan,.242)
    if style==2:
        m.note('box',t,n,.912*v,1.69,pan,.372)
        m.note('felt',t+.002,n-12,.67*v,1.347,-pan,.36)

def glow():
    # A / D - quarter = 120, two bars for the clock, tutti at the star.
    m=Mix(20,362)
    verse=[
       ('D2 A2 D3 A3 F#4 C#5', 'F#5 . A5 . . E5 D5 .'),
       ('B1 F#2 D3 B3 F#4 A4','C#5 D5 . . A4 . F#4 A4'),
       ('G2 D3 B3 D4 F#4 A4', 'B4 . D5 . E5 . F#5 .'),
       ('A2 E3 C#4 E4 F#4 A4','E5 . C#5 E5 A5 . G5 E5'),
       ('F#2 C#3 A3 E4 A4 C#5','F#5 . E5 . C#5 . . .'),
       ('B1 F#2 B3 D4 E4 A4','D5 . . E5 F#5 . A5 B5'),
       ('G2 D3 B3 D4 F#4 A4', 'D6 . B5 A5 . . F#5 D5'),
       ('A2 E3 A3 D4 G4 B4','E5 . G5 . C#6 . B5 A5'),
       ('D2 A2 F#3 A3 D4 E4','F#5 . A5 . . E5 D5 .'),
       ('D2 A2 D3 F#3 C#4 E4','D5 . . . . . . .')]
    for bar,(c,mel) in enumerate(verse):
        t=bar*2+.022
        ch=tones(c)
        vol=[.82,.96,.944,1.06,.61,.84,1.11,1.08,1.01,.79][bar]
        end=bar==9
        m.note('bass',t,ch[0],.212*vol,1.826,-.065,.095)
        m.note('piano',t+.008,ch[0]+12,.188*vol,1.943,.044,.264)
        m.chord('silk',t-.075,ch[1:5],.056*vol,1.926 if not end else 1.119,.917,.49,.036)
        m.chord('frost',t-.039,ch[3:6],.042*vol,1.838 if not end else 1.17,.581,.476,.016)
        if bar in (2,3,5,6,7,8):
            m.note('cello',t+.015,ch[0]+12,.063*vol,1.725,.061,.32)
            m.note('choir',t+.273,ch[2]+12,.059*vol,1.568,.071,.54)
        if bar in (0,1,2,3,5,6,7,8,9):
            for j,which in enumerate([1,2,3,4,5,3,2,4]):
                if (bar==5 and j<4) or (end and j>=3):continue
                amp=(.112 if j in (0,4) else .080)*vol
                at=t+.25*j+m.rand.uniform(-.007,.007)
                m.note('harp',at,ch[which],amp,1.02,-.54+.147*j,.39)
                if bar in (3,6,7,8) and j%2:
                    m.note('harp',at+.124,ch[which]+12,.058,1.,.59-.147*j,.44)
        if bar in (0,2,6,8,9):
            m.chord('piano',t,ch[2:5],.099*vol,1.71,.62,.416,.0314)
        if bar in (0,2,3,5,6,7,8,9):
            tap(m,t,'timpani',.076 if bar<4 else .131,.03,.38)
        for j,n in enumerate(mel.split()):
            if n=='.':continue
            amount=m.rand.uniform(.243,.279)*(.838 if j%2 else 1.)*(vol*.65+.35)
            at=t+j*.25+m.rand.uniform(-.005,.005)
            if bar==5:at+=.056 if j==0 else 0
            highlight(m,at,pitch(n),amount)
            if j==0 and bar not in (4,5) or (j==2 and bar in (0,6,8)):
                m.note('glint',at+.014,pitch(n)+12,.045,1.56,-.34,.487)
            if bar in (2,3,5,6,7,8) and j%2==0:
                m.note('violin',at-.067,pitch(n)-12,.072, .64 if j==0 else .42,.09,.462)
        if bar in (1,2,3,6,7,8):
            for j in range(4):
                at=t+j*.5
                if j%2==0:tap(m,at,'kick',.142*vol,.0,.069)
                else:tap(m,at,'brush',.044*vol,.062,.247)
                jingle(m,at+.227,.0196*vol,.42-.19*j,.984+j*.036)
        if bar==6:
            m.chord('horn',t,'G3 D4 B4',.06,1.568,.4,.43,.041)
            m.chord('choir',t+.02,'D4 G4 B4',.053,1.882,.75,.5,.028)
        if bar==7:m.chord('horn',t,'A3 E4 G4',.053,1.828,.5,.424,.043)
    for at,v in [(1.49,.021),(3.489,.027),(7.46,.031),(10.489,.038),(12.479,.054),(15.479,.036)]:
        tap(m,at,'roll',v,.0,.38)
    for i in range(14):
        at=11.167+.1239*i
        tap(m,at,'timpani',.013+.063*(i/14)**2,-.06,.368)
    m.chord('glass',13.027,'D5 G5 B5 D6',.072,2.533,.77,.677,.041)
    tap(m,13.037,'kick',.184)
    tap(m,13.05,'timpani',.14,-.04,.524)
    m.chord('piano',13.04,'G2 G3 B3 D4 A4 D5',.116,1.1,.676,.365,.019)
    twirl(m,16.321,.122,.058,'A4 D5 E5 F#5 A5 D6 A6',kind='glass')
    m.note('glass',18.05,'A5',.081,1.619,.196,.41)
    return m.render(3.144,35)

def express():
    # B / G - quarter = 160. The sleigh swings, then stretches to half-time above the tower.
    m=Mix(18,462)
    step=.1875
    verse=[
      ('G2 D3 G3 B3 D4 E4','B4 D5 . G5 . . F#5 E5'),
      ('D2 A2 D3 F#3 A3 C4','D5 . B4 A4 . . A4 D5'),
      ('E2 B2 E3 G3 B3 D4','G5 . B5 . . G5 F#5 .'),
      ('B1 F#2 D3 F#3 B3 D4','D5 . B4 . . G4 B4 D5'),
      ('C2 G2 E3 G3 C4 E4','E5 . G5 . . B5 A5 .'),
      ('D2 A2 D3 F#3 A3 C4','F#5 G5 A5 . D6 . . D5'),
      ('G2 D3 G3 B3 D4 E4','B4 D5 . G5 . . A5 B5'),
      ('G2 D3 B3 D4 G4 A4','D6 . . . . . B5 .'),
      ('E2 B2 G3 B3 D4 F#4','G5 . . . . E5 D5 B4'),
      ('C2 G2 E3 G3 C4 E4','C5 . E5 G5 . E5 D5 .'),
      ('D2 A2 D3 F#3 A3 C4','A4 B4 C5 . D5 E5 F#5 .'),
      ('G2 D3 G3 B3 D4 G4','G5 . . . D5 . G5 .')]
    for bar,(c,mel) in enumerate(verse):
        t=1.5*bar+.018
        notes=tones(c)
        quiet=bar==7 or bar==8
        ending=bar==11
        if not quiet:
            # Upright bass, brushed backbeat, offbeat mandolins.
            for j in range(4 if not ending else 2):
                at=t+.375*j+.004*(j%2)
                n=notes[[0,2,1,2][j]]
                if j in [0,2]:
                    m.note('bass',at,n,.249,.41,.0,.106)
                    m.note('pizz',at+.004,n+12,.171,.254,.137,.206)
                    tap(m,at,'kick',.203)
                else:
                    m.chord('pizz',at,notes[2:6],.099,.133,.584,.238,.008)
                    m.chord('piano',at+.009,[n+12,notes[4]+12],.071,.167,.316,.22,.007)
                    tap(m,at+.012,'brush',.079,.054,.229)
                    if bar in (1,2,3,4,5,6,9,10):tap(m,at+.008,'clap',.046,-.135,.396)
                if bar<10:tap(m,at+.223,'hat',.019,-.298,.118)
                if j==2 or j==3 and bar in (2,5,9):
                    m.note('pizz',at+.218,notes[2]+12,.077,.144,-.29,.157)
            if bar in (1,3,4,5,6,9,10):
                m.chord('silk',t-.059,notes[2:5],.037,1.295,.923,.352)
            if bar in (2,4,5,6):
                for j in (1,3,5,7):
                    at=t+(j+.141)*step
                    m.chord('horn',at,[notes[2]+12,notes[4]+12],.035,.119,.473,.317,.005)
            if bar in (3,5,9):
                tap(m,t+1.303,'rim',.077,.238,.417)
            if bar==6:tap(m,9.981,'roll',.053,.204,.451)
        else:
            m.chord('choir',t-.059,notes[1:5],.062,1.47,.791,.59,.037)
            m.chord('silk',t-.106,[notes[1]+12,notes[3]+12],.069,1.447,.817,.473,.035)
            m.note('bass',t,notes[0],.202,1.409)
            m.chord('harp',t,notes[1:]+[notes[3]+12,notes[4]+12],.151,1.393,.732,.433,.099)
        for j,n in enumerate(mel.split()):
            if n=='.':continue
            at=t+(j+(.156 if j%2 and not quiet else 0))*step
            v=m.rand.uniform(.216,.252)*(.97 if j%2==0 else .863)
            if ending and j==6:v*=.53
            highlight(m,at,pitch(n),v,0 if quiet else 1,step)
            if j%2==0 and bar in (2,4,5,6,10):
                m.note('horn',at-.02,pitch(n)-12,.062,.23,.0,.267)
            if j==0 and bar in (0,2,4,6,7,9,11):
                m.note('glint',at+.003,pitch(n)+12,.059,1.25,.187,.31)
        if bar in (1,3,6):
            for i,n in enumerate('D5 G5 B5'.split()):
                m.note('glint',t+.686+i*.096,n,.065,.551,.39-.182*i,.363)
    m.chord('piano',16.862,'G2 D3 G3 B3 D4 G4',.124,.748,.776,.443,.012)
    m.chord('celesta',17.248,'B4 D5 G5 B5',.129,.692,.522,.342,.019)
    m.note('glint',17.49,'G6',.089,.618,.0,.38)
    return m.render(2.218,41)


def keepsake():
    # C / D - quarter = 90; the departure theme winds down on the desk.
    m=Mix(24,817)
    unit=1/3
    verse=[
        ('D3 A3 D4 F#4 A4','F#5 . A5 . E5 D5'),
        ('B2 F#3 D4 F#4 A4','C#5 D5 . . A4 .'),
        ('G2 D3 G3 B3 D4','B4 . D5 . F#5 .'),
        ('A2 E3 A3 C#4 E4','E5 . . . A4 C#5'),
        ('F#2 C#3 A3 C#4 E4','E5 . F#5 E5 C#5 .'),
        ('B2 F#3 B3 D4 F#4','D5 . . F#5 A5 .'),
        ('G2 D3 B3 D4 F#4','B5 . A5 . F#5 E5'),
        ('A2 E3 C#4 E4 G4','G5 . E5 . C#5 B4'),
        ('D3 A3 D4 F#4 A4','A4 . D5 . E5 .'),
        ('G2 D3 G3 B3 D4','F#5 . A5 . E5 D5'),
        ('A2 E3 A3 C#4 E4','C#5 D5 . . A4 .'),
        ('D3 A3 D4 F#4 B4','D5 . . . . .')]
    for bar,(c,mel) in enumerate(verse):
        t=bar*2+.019
        notes=tones(c)
        v=[.94,.836,.764,.834,.952,.886,1.15,1.04,.852,.81,.784,.68][bar]
        m.note('felt',t,notes[0],.226*v,1.826,-.119,.354)
        m.chord('frost',t-.05,notes[1:4],.052*v,1.806 if bar<11 else .88,.839,.471,.043)
        if bar in (0,1,3,4,5,6,7,8):
            m.note('cello',t-.045,notes[0],.048*v,1.712,.104,.442)
        if bar in (1,3,4,5,6,7,8,9):
            m.chord('silk',t+.086,[notes[1]+12,notes[3]],.052*v,1.616,.579,.48,.064)
        if bar>=9:
            m.chord('glass',t,notes[2:5],.042*v,1.393,.51,.541,.034)
        for j in (0,1,2):
            if (bar==11 and j>0) or (bar==8 and j==2):continue
            amp=[.15,.103,.077][j]*v
            if j==0:
                m.note('harp',t+.031,notes[1],amp,1.284,-.221,.32)
            else:
                m.chord('felt',t+j*unit*2+.011,notes[2:5],amp,.53,.473,.297,.019)
            if (2<bar<8 or bar==9) and (j<2 or bar==6):
                m.note('harp',t+j*unit*2+unit,notes[j+2],amp*.638,.86,-.215+j*.251,.32)
        for j,n in enumerate(mel.split()):
            if n=='.':continue
            at=t+j*unit+.031*(j%2)+m.rand.uniform(-.009,.009)
            if bar>=9:at+=j*.008
            amount=m.rand.uniform(.234,.287)*v*(.87 if j%2 else 1.)
            highlight(m,at,pitch(n),amount,2,unit)
            if (j==0 and bar in (0,3,5,6,8,9,11)) or (bar==6 and j==2):
                m.note('glint',at+.008,pitch(n)+12,.054*v,1.71,-.318,.459)
            if bar in (4,5,6,7,8) and j%2==0:
                m.note('violin',at-.049,pitch(n)-12,.046*v,.648,.122,.458)
        if bar in (6,7):
            m.chord('choir',t+.073,[notes[1]+12,notes[3],notes[4]],.051*v,1.78,.615,.528,.042)
            m.note('bass',t,notes[0],.104,1.68)
    m.chord('harp',12.521,'G2 D3 G3 B3 D4 G4 B4',.116,1.42,.78,.352,.018)
    m.chord('piano',17.573,'D3 A3 F#4 A4',.133,1.216,.644,.522,.024)
    m.chord('box',22.021,'D4 F#4 A4 D5 E5 A5',.122,1.494,.536,.478,.088)
    return m.render(3.016,49)

def carousel():
    # D / 120. A seven-bar round with the downbeats on the change of season.
    # Both the last chord and the room sends resolve over the loop point.
    m=Mix(14,1224,loop=True)
    bars=[
        ('A2 E3 G#3 B3 C#4 E4','E5 . C#5 B4 A4 . C#5 E5'),
        ('C#2 G#2 E3 B3 C#4 E4','G#5 . E5 . C#5 . B4 .'),
        ('D2 A2 F#3 A3 C#4 E4','F#5 E5 . C#5 D5 . E5 F#5'),
        ('F#2 C#3 E3 A3 C#4 F#4','A5 . . E5 C#5 . . .'),
        ('B2 F#3 A3 C#4 D4 F#4','F#5 . D5 C#5 B4 D5 F#5 A5'),
        ('E2 B2 E3 G#3 B3 D4','B5 . G#5 E5 D5 B4 . E5'),
        ('A2 E3 A3 C#4 E4 B4','A5 . . E5 . B4 C#5 .')]
    for bar,(chord,lead) in enumerate(bars):
        notes=tones(chord)
        t=2.*bar+1.012
        soft=bar==3
        w=.67 if soft else 1.
        m.chord('frost',t-.162,notes[2:5],.061*w,1.884,.71,.41,.037)
        m.chord('felt',t-.015,notes[2:],.099*w,1.121,.577,.326,.014)
        if not soft:
            for j in (0,1,2,3):
                beat=t+j*.5
                if j%2==0:
                    tap(m,beat,'kick',.388)
                    m.note('bass',beat,notes[j//2],.36,.384,.024,.106)
                    m.note('pizz',beat+.018,notes[0]+12,.11,.416,-.27,.139)
                else:
                    tap(m,beat+.005,'clap',.077,-.031,.216)
                    tap(m,beat,'rim',.047,.33)
                    m.note('bass',beat+.258,notes[0],.139,.183,.08,.125)
                tap(m,beat+.264,'hat',.051,.328*(-1)**j,.276)
                if bar!=6 or j<2:
                    m.chord('pizz',beat+.267,notes[2:5],.081,.132,.581,.211,.008)
            if bar in (0,2,4,5):tap(m,t+1.489,'roll',.034,.111,.296)
        for j,n in enumerate(lead.split()):
            if n=='.':continue
            at=t+j*.25+.011*(j%2)
            v=(.241 if j%2==0 else .187)*w
            m.note('celesta',at,pitch(n),v,1.099,-.141,.266)
            m.note('piano',at+.006,pitch(n)-12,.883*v,1.26,.147,.254)
            if j==0 or bar==3:m.note('glass',at-.019,pitch(n),.097,1.76,.317,.47)
            if j==0 or bar==4:m.note('box',at+.003,pitch(n)+12,.042*w,.804,-.322,.429)
    for at,scale in ((.542,'A3 E4 A4 B4'),(2.543,'C#4 E4 G#4 B4'),(4.53,'A3 D4 F#4 A4'),
                     (6.544,'F#3 C#4 F#4 A4'),(8.54,'B3 F#4 A4 C#5'),(10.55,'E3 B3 D4 G#4')):
        m.chord('harp',at,scale,.13,.97,.686,.424,.067)
    return m.render(1.954,39)

def measure(x):
    p=sp.run(['ffmpeg','-hide_banner','-nostats','-f','f32le','-ar',str(SR),'-ac','2','-i','pipe:0','-af',
              'loudnorm=I=-15:TP=-1.5:LRA=11:print_format=json','-f','null','-'],input=x.astype('<f4').tobytes(),
              stdout=sp.DEVNULL,stderr=sp.PIPE,check=True)
    data,_=json.JSONDecoder().raw_decode('{'+p.stderr.decode('utf8',errors='replace').rsplit('{',1)[-1])
    return tuple(float(data[k]) for k in ('input_i','input_tp','input_lra'))
def master(x,target,tail):
    t=time(len(x)/SR)
    x=x*shape(t,.006,t[-1]-tail,tail)[:,None]
    x-=x.mean(axis=0)
    # A linked look-ahead limiter. Preserve the quieter room tone between beats.
    x=np.tanh(x*.706)
    prior=measure(x)
    gain=10**((target-prior[0])/20)
    track=np.max(np.abs(x),axis=1)
    env=maximum_filter1d(track,int(.072*SR),origin=int(.019*SR))
    for i in range(3):
        g=uniform_filter1d(np.minimum(1.,.82/(gain*env+1.e-8)),int(.027*SR))
        y=x*(gain*g[:,None])
        loud,pk,lra=measure(y)
        if abs(loud-target)<.11:break
        gain*=10**((target-loud)/20.)
    if pk>-1.45:y*=10**((-1.45-pk)/20.)
    print('    LUFS / dBTP / range',measure(y),'gain %.2f; peak reduction %.2f dB'%(gain,-20*np.log10(g.min())),flush=True)
    return y
def record(letter):
    dest=ROOT/'Runs/NoelAudio'
    print('Score',letter,flush=True)
    score=dict(A=glow,B=express,C=keepsake,D=carousel)[letter]()
    key.cache_clear()
    span=len(score)/SR
    fx=foley(letter,span)
    tail={'A':.766,'B':.341,'C':.892,'D':.03}[letter]
    print('  score + sound design',flush=True)
    save(dest/(letter+'.wav'),master(score+fx*dict(A=1.156,B=1.138,C=1.041,D=1.15)[letter],dict(A=-14.6,B=-14.1,C=-15.1,D=-14.3)[letter],tail))
    print('  effects',flush=True)
    save(dest/(letter+'_fx.wav'),master(fx,-21.6,tail*.756))
    save(dest/(letter+'_music.wav'),normal(score*shape(time(span),.005,span-tail,tail)[:,None],.807,1.056))
if __name__=='__main__':
    for k in (sys.argv[1] if len(sys.argv)>1 else 'ABCD'):record(k)
