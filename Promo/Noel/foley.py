"""Field recordings imagined for the miniature campus. All signals generated locally."""
from orchestra import *

def air(m,start,span,v,pan=0.,low=136,high=2840,drift=.35):
    t=time(span)
    ch=[]
    for j in (0,1):
        wave=noise(t,m.rand,low,high)
        sh=.72+.18*osc(t,.411,j*.417)+.244*osc(t,.11,1.92)+.086*osc(t,2.88)
        ch.append(wave*sh*shape(t,min(.556,span*.264),span*.74,span*.258))
    x=np.array(ch).T
    x=x*(1.+np.array([1.,-1.])[None,:]*drift*osc(t[:,None],.341))
    m.add(start,x,v,pan,.12)

def flyby(m,at,span,v,d=1.,brilliance=1.):
    t=time(span);u=t/span
    e=np.exp(-((u-.517)/.194)**2)
    speed=.958-u*.28
    jet=noise(t,m.rand,74,536)*.75+noise(t,m.rand,175,1820)*.47
    jet+=noise(t,m.rand,2311,6280)*(.039+.11*e)*brilliance
    jet+=.456*osc(t*speed,178.9)+.22*osc(t*speed,554.6)
    a=np.stack((1.-.811*d*np.tanh((u-.471)*4.2),1.+.811*d*np.tanh((u-.563)*4.2)),axis=1)
    m.add(at-.517*span,a*(jet*e*shape(t,.05,span*.804,span*.192))[:,None],v,0,.327)

def jingle(m,start,v,pan=0.,scale=1.,rings=5,send=.292):
    p=m.rand
    for i in range(rings):
        t=time(.292)
        at=start+p.uniform(.0,.051)
        f=p.uniform(1256.,1710.)*scale
        x=t*0
        for ratio,weight in ((.582,.094),(1.,.353),(1.661,.61),(2.49,.629),(2.684,.338),(3.856,.907),(4.664,.491),(5.028,.39),(6.327,.396),(8.39,.142)):
            q=f*ratio*p.uniform(.982,1.018)
            if q>14500:continue
            a=p.uniform(.024,.079)*(1.-.31*ratio/8)
            x+=osc(t,q,p.uniform(0,tau))*np.exp(-t/a)*weight
        x+=noise(t,p,1726,12150)*.96*np.exp(-t/.015)
        x*=shape(t,.00091,.164,.123)
        m.add(at,x,v*p.uniform(.88,1.09)/np.sqrt(rings),pan+p.uniform(-.24,.24),send)

def knock(m,at,v,pitch=1.,pan=.0,wood=.45):
    t=time(.248)
    x=.427*noise(t,m.rand,242,2016)*np.exp(-t/.0261)
    for f,a,d in [(91,1.,.069),(162,.69,.045),(372,.49,.026),(912,.34,.03),(1601,.18,.017),(2817,.17,.021)]:
        x+=osc(t+.00068*(1.-np.exp(-t*326)),f*pitch)*np.exp(-t/d)*a*(wood if f>350 else 1.)
    x*=shape(t,.0023,.112,.135)
    m.add(at,x,v,pan,.18)

def powder(m,at,v,pan):
    p=m.rand
    t=time(.456)
    x=noise(t,p,424,3116)*np.exp(-t/.119)*.35+noise(t,p,133,473)*np.exp(-t/.209)*.77
    x*=shape(t,.017,.297,.15)
    m.add(at,x,v,pan,.25)
    for i in range(66):
        u=p.uniform()**2
        t=time(.04)
        x=noise(t,p,589,8382)*shape(t,.0004,.002,.019)
        m.add(at+u*.39,x,v*p.uniform(.134,.412)*(1.-u),pan+p.uniform(-.42,.42),.13)
def latch(m,at,v):
    knock(m,at,v,1.62,-.196,.95)
    knock(m,at+.111,v*.86,2.11,-.122,1.51)
    knock(m,at+.461,v*.353,1.288,.067,.74)
    t=time(.312)
    x=sum(osc(t,f)*a*np.exp(-t/d) for f,a,d in [(1665,.211,.038),(2817,.116,.059),(713,.311,.026)])
    m.add(at+.012,x*shape(t,.0009,.254,.05),v,-.19,.18)
    t=time(.737)
    x=noise(t,m.rand,156,1413)*.085+.17*osc(t+.0013*osc(t,5.1),228)
    m.add(at+.119,x*shape(t,.141,.248,.451),v,.18,.14)
def twirl(m,at,unit,v,notes,swing=0.,kind='glint',left=-.64,right=.551,tail=1.08):
    tones=notes.split()
    for j,n in enumerate(tones):
        if n=='.':continue
        p=j/max(1,len(tones)-1)
        dt=unit*(j+swing*(j%2))
        m.note(kind,at+dt,n,v*m.rand.uniform(.87,1.096)*(.771+.296*sin(pi*p)),tail,left*(1.-p)+right*p,.51)
def clock(m,at,v,n='D4'):
    m.note('chime',at,n,v,3.856,.045,.681)
    m.note('chime',at+.016,pitch(n)-12,v*.76,3.654,-.061,.724)
    knock(m,at,v*.326,.71,.0,.78)
def foley(letter,span):
    m=Mix(span,145+ord(letter))
    if letter=='A':
        air(m,-.39,10.1,.0168)
        air(m,10.51,10.1,.0121,high=3704)
        # Answer the gate bells on the dolly through the inscription.
        jingle(m,.025,.029,-.364)
        jingle(m,.289,.017,.39,.842)
        jingle(m,1.783,.021,-.27,1.16)
        flyby(m,2.646,1.61,.053,0.)
        flyby(m,6.24,1.55,.039,-1.)
        for i in range(4):
            jingle(m,6.177+.441*i,.019*(-.16*i+1),.527*(-1)**i,1.08)
        for i in range(3):knock(m,8.011+i*.5,.047,3.718 if i%2 else 3.17,-.3+.27*i)
        clock(m,9.513,.229,'A3')
        flyby(m,11.26,1.46,.026,.33)
        twirl(m,11.586,.103,.037,'A4 D5 E5 F#5 A5 D6 E6 F#6 A6 D7',kind='glass')
        jingle(m,13.008,.059,.022,1.091,9)
        twirl(m,13.039,.089,.065,'D6 A6 D7 F#7 A7',kind='glint',left=-.03,right=.494)
        flyby(m,14.26,2.2,.035,.38)
        for i in range(9):
            jingle(m,16.43+.281*i,.022+.027*sin(pi*i/8),-.82+.21*i,.951)
        flyby(m,17.557,3.77,.021,.98)
    elif letter=='D':
        # A real key press has two transients, then the slider springs back.
        air(m,-.82,8.,.012,-.19)
        air(m,7.04,7.68,.009,.133)
        moments=[(.487,'A5 B5 C#6 E6 A6'),(2.981,'E5 G#5 B5 C#6 E6'),(4.987,'D5 F#5 A5 C#6 E6'),
                 (6.99,'F#5 A5 C#6 E6 F#6'),(8.99,'B5 D6 F#6 A6 B6')]
        for j,(at,scale) in enumerate(moments):
            side=-.236*(-1)**j
            knock(m,at-.091,.091,2.1,side,1.12)
            knock(m,at-.048,.064,3.816,side,1.216)
            powder(m,at,.074,-side)
            flyby(m,at+.137,.926,.045,.73*(-1)**j,1.24)
            jingle(m,at+.087,.028,side,1.062,4)
            twirl(m,at+.067,.073,.054,scale,kind='glint',left=side*2.77,right=-side*2.77)
        clock(m,3.055,.113,'E4')
        for j in range(7):
            jingle(m,11.02+j*.321,.022*(1.-.066*j),-.72+j*.23,.931+.032*j)
        flyby(m,12.392,2.076,.074,1.,.75)
        twirl(m,13.348,.077,.051,'A6 E6 C#6 B5 A5',left=.71,right=-.686)
        powder(m,13.668,.049,-.28)
    elif letter=='B':
        air(m,-.31,11.51,.018,low=152,high=1666,drift=.69)
        air(m,11.14,7.09,.0154)
        jingle(m,0.,.047,-.09,.982,9)
        for i in range(35):
            if 27<=i<=33:continue
            jingle(m,.358+.375*i,.0214 if i%2 else .032,.361*sin(i*.421),1.012 if i%2 else .94)
            if i<4 or 13<=i<=20:
                knock(m,.369+.375*i,.046,2.281,-.14)
                knock(m,.369+.375*i+.092,.033,2.716,.15)
        for at,v,d in [(1.77,.052,1),(3.139,.041,-1),(5.317,.029,1),(6.79,.063,-1),(8.471,.042,.55)]:
            flyby(m,at,1.53,v,d)
        jingle(m,5.597,.025,-.24,.889)
        jingle(m,6.045,.032,-.35,1.191)
        clock(m,10.541,.137,'G4')
        flyby(m,11.412,2.67,.03,.86,.62)
        twirl(m,10.948,.095,.038,'G5 B5 D6 E6 G6 B6 D7',kind='glass')
        jingle(m,12.783,.029,.08,1.25)
        knock(m,13.168,.082,1.796,-.073)
        jingle(m,13.261,.029,-.396,1.209,6)
        flyby(m,13.723,1.74,.047,1.)
        twirl(m,13.396,.074,.059,'D7 B6 G6 E6 D6 B5 G5 E5 D5',left=.778,right=-.52)
        flyby(m,15.51,2.91,.051,-1.)
        t=time(2.51)
        x=osc(t-.117*t**2,1062.5)*shape(t,.352,1.832,.46)
        m.add(14.329,x,.019,-.02,.322)
        for at,v,key0 in [(16.831,1.,1.),(17.248,.531,1.31),(17.471,.193,1.73)]:
            knock(m,at,.094*v,.83*key0,-.266,.34)
            powder(m,at+.021,.048*v,-.21)
            jingle(m,at+.02,.034*v,-.129,1.12)
            m.note('glass',at+.028,('D6' if v==1. else 'G6' if v>.4 else 'B6'),.112*v,.53,-.12,.31)
    else:
        air(m,-.38,4.76,.017)
        air(m,3.8,9.21,.0067,low=81,high=1109)
        air(m,12.128,5.92,.012,high=2471)
        air(m,17.68,6.498,.0072,low=68,high=763)
        jingle(m,.052,.026,-.29,1.13)
        jingle(m,.429,.013,.18,1.26)
        flyby(m,2.341,2.02,.025,-.33)
        for k in range(3):
            at=4.061+k*.467
            knock(m,at,.037,1.17+.124*(k%2),-.16*(-1)**k,.36)
        latch(m,5.713,.117)
        m.note('glass',6.162,'A5',.069,2.,.426,.454)
        jingle(m,9.622,.017,.297,.84)
        twirl(m,11.739,.086,.043,'A4 D5 E5 F#5 A5 D6 F#6 A6 D7',kind='glint')
        flyby(m,12.575,2.,.031,-.271)
        jingle(m,12.561,.022,.114,.92)
        flyby(m,14.622,1.86,.023,.259)
        clock(m,16.039,.078,'D4')
        m.note('glass',17.53,'A5',.085,2.8,-.227,.582)
        jingle(m,17.562,.027,.316,1.214)
        twirl(m,17.642,.119,.032,'F#6 E6 D6 A5 F#5 E5 D5',kind='glass')
        for j in range(22):
            knock(m,18.334+j*.201+.0012*j*j,.010+(j%4==0)*.003,5.33 if j%2 else 4.82,-.196)
        twirl(m,22.123,.129,.031,'D6 F#6 A6 D7',kind='glint')
    return m.render(2.343,58)
