"""Three 9:16 miniatures on the playable map. Use a fresh directory for each take.
python winter.py A final_A --rate 60       python winter.py ABC boards --samples 4
All time values are seconds. Angles inside the campus use +X east, +Y north.
"""
import argparse,re
from pathlib import Path
import numpy as np
from math import sin,cos,radians,degrees,sqrt,atan2,exp,pi
from stage import cue,write,root
V=lambda *a:np.array(a,float)
clip=lambda u:min(1.,max(0.,u))
def lerp(a,b,t):
    return np.array(a)*(1-t)+np.array(b)*t
def s(x):
    u=clip(x)
    return u*u*(3-2*u)
def arc(u,k=.46):
    return (1-k)*u+k*s(u)
def coast(t):return 1-(1-t)**2
def mix(a,b,u,k=.32):return lerp(a,b,arc(u,k))
layout=(root/'Runtime/core/east_layout.inl').read_text('utf8')
floors=[float(v.strip().rstrip('f')) for v in re.search(r'levels\[\]\s*=\s*\{([^}]+)\}',layout)[1].split(',') if v.strip()]
def north(q):return V(286.27+1.5*3.635388889,354.4+1.12,floors[3]*.982)+np.asarray(q)*(1.,1.,.982)
orb=north((-1.352,4.326,.786))+V(0,0,.113*1.22)
def pole(point,eye,r):
    dx,dy,dz=np.asarray(point)-np.asarray(eye)
    return (atan2(dx,dy),atan2(dz,sqrt(dx**2+dy**2)),r)
def polar(c,r,th,z):
    a=radians(th)
    return np.array(c)+V(r*sin(a),-r*cos(a),z)
def home(eye,aim,*args,**kw):
    return cue(north(eye),north(aim),*args,**kw)
# A. Twelve chimes at the main gate. D major, 120 BPM.
A=[]
B=[]
C=[]
def shot(timeline,length):
    def make(callback):
        timeline.append((callback,length))
        return callback
    return make
@shot(A,2.50)
def firstsnow(u,t):
    v=arc(u,.33)
    eye=mix((.46,-41.84,2.179),(-.314,-29.212,2.926),u)
    aim=mix((.035,.3,11.051),(-.032,.313,8.762),u)
    return cue(eye,aim,38.72+9.17*v,moon=(.156,.573,.0515),t=1.36+t,aurora=1.53,ev=.201,bloom=.67,flurry=.84)
@shot(A,1.50)
def through(u,t):
    # A quick acceleration under the carved entrance, braking at the inscription.
    v=.38*u+.62*coast(u)
    eye=lerp((-.826,-11.8,2.648),(.06,6.141,1.628),v)
    aim=lerp((.12,20.66,4.39),(-.23,22.64,3.724),v)
    return cue(eye,aim,60.-13*v,roll=-1.85*(1.-v),moon=(.163,.463,.044),t=t+1.36,blur=.31,bloom=.574,flurry=.78)
@shot(A,2.)
def stone(u,t):
    v=arc(u,.351)
    eye=lerp((-1.47,9.823,1.324),(1.247,11.322,1.036),v)
    aim=lerp((.049,21.68,2.627),(-.498,21.69,3.39),v)
    return cue(eye,aim,49.,moon=(.156,.423,.047),orientation=-.107,t=t+1.36,ev=.362,bloom=.538,aurora=1.42,flurry=.71)
@shot(A,2.)
def garlands(u,t):
    v=arc(u,.14)
    eye=lerp((21.01,26.511,1.441),(21.811,51.8,3.555),v)
    aim=lerp((21.25,58.711,8.026),(21.441,93.53,14.649),v)
    return cue(eye,aim,53.,roll=1.47-2.59*v,moon=(-.106,.452,.047),orientation=.02,t=3.16+t,blur=.284,bloom=.77,ev=.167,flurry=.69)
@shot(A,1.50)
def midnight(u,t):
    eye=polar((-32.4,202.74,0),15.771-u*1.365,-13.91+21.88*arc(u,.23),44.351+2.056*u)
    aim=(-32.416,197.696,45.861)
    return cue(eye,aim,39.89-4.78*u,t=12.45+t,hour=11.977+.023*arc(u,.74),ev=.287,bloom=.534,flurry=.624)
@shot(A,1.50)
def littleones(u,t):
    eye=mix((-4.611,96.08,1.712),(-3.686,96.745,1.245),u)
    aim=mix((-2.363,101.079,1.238),(-2.282,101.061,1.451),u)
    return cue(eye,aim,47.316,focus=np.linalg.norm(eye-aim)-.36,iris=1.75,t=t+2.644,kindle=-1.,bloom=.731,flurry=.42,ev=.312,hour=12.)
@shot(A,3.)
def rise(u,t):
    v=arc(u,.64)
    eye=polar((0,108,0),21.41+7.34*v,8.66-20.89*v,1.446+1.91*v)
    aim=lerp((-.184,108,5.662),(-.89,108,11.054),v)
    return cue(eye,aim,41.65-3.83*v,t=t+2.644,kindle=-.68+20.16*arc(clip((u-.025)/.733),.381),hour=12.,
               moon=(.077,.632,.0437),bloom=.88,ev=.196,flurry=.736,orientation=-.274)
@shot(A,2.)
def high(u,t):
    # Climb past the top star and read the illuminated avenue below it.
    eye=polar((0.,108.,0.),15.122+u*6.31,-25.12+u*25.5,16.11+u*12.24)
    aim=mix((-.031,108.,15.767),(-1.62,117.,9.864),u)
    return cue(eye,aim,36.+u*17.8,roll=-2.16+u*2.03,moon=(.264,.426,.037),t=t+2.64,bloom=.695,flurry=.716,ev=.167,hour=12.)
@shot(A,4.)
def miracle(u,t):
    eye=mix((-4.871,82.211,2.634),(-6.731,70.638,3.168),u,.641)
    aim=mix((-6.18,109.67,8.666),(-6.726,114.482,12.741),u)
    x=-42.96+75.14*u
    y=144.8+u*7.6
    z=37.117+8.860*u+1.33*sin(2.*pi*u)
    return cue(eye,aim,46.81-9.77*arc(u,.561),t=10.681+t,team=(x,y,z,8.,5.+2.6*sin(2*pi*u),-4.54,1.48),
               moon=(-.021,.562,.056),bloom=.761,ev=.21,flurry=.819,hour=12.,orientation=.091,aurora=1.591)


# B. The parcel for Residence 44. 160 BPM in six two-measure phrases.
def sight(u,t,eye,aim,lens,rig,**k):
    # camera and focus are defined relative to the sleigh on its heading
    x,y,z,heading,pitch,bank,size=rig
    a=radians(heading)
    def move(p):
        dx,dy,dz=p
        return V(x,y,z)+size*V(dx*cos(a)-dy*sin(a),dx*sin(a)+dy*cos(a),dz)
    at=move(eye);look=move(aim)
    if 'focus' in k and k['focus']=='rig':k['focus']=np.linalg.norm(at-look)
    return cue(at,look,lens,t=t,team=rig,**k)
@shot(B,1.50)
def pilot(u,t):
    # Open on the leading stag and lean out to find the rest of the team.
    v=arc(u,.49)
    rig=(-38.+v*17.,-11.+3.11*v,19.31+.598*sin(u*pi),9.,2.53,-1.3,1.294)
    eye=lerp((11.49,-2.112,2.68),(14.666,-6.891,3.479),v)
    aim=lerp((7.674,0,2.601),(6.448,.083,2.266),v)
    return sight(u,t*.784+.37,eye,aim,28.3+10.7*v,rig,roll=2.11-5.49*v,focus='rig',iris=3.2,
        aurora=1.77,orientation=1.241,moon=(-.842,.335,.064),flurry=.49,blur=.23,bloom=.673,ev=.34)
@shot(B,1.50)
def lanterns(u,t):
    v=arc(u,.12)
    eye=mix((-13.73,-32.75,2.013),(-11.534,-29.79,3.056),u)
    aim=lerp((-4.15,1.74,12.842),(3.884,2.986,12.988),v)
    team=(-15.27+32.811*v,-5.67+u*6.63,18.698+1.169*sin(u*pi),12.26,3.6,-3.3,1.396)
    return cue(eye,aim,54.+1.5*v,t=t+.5,team=team,roll=-2.36+2.06*v,moon=(.377,.62,.076),orientation=-.324,flurry=.717,ev=.32,bloom=.713)
@shot(B,2.25)
def avenue(u,t):
    # Moving parallel to the first lecture halls. The whole team fits the portrait frame.
    v=arc(u,.24)
    rig=(-29.7+29.1*v,75.1+6.224*v,23.257+1.269*sin(pi*v),12.,3.35*cos(pi*v),-5.944,1.48)
    eye=mix((14.682,-7.52,2.273),(9.981,-13.626,3.411),u)
    aim=mix((5.726,0.,1.989),(4.438,0.,1.516),u)
    return sight(u,t*.887+.67,eye,aim,41.62+v*4.68,rig,roll=4.667-2.29*v,moon=(-.526,.245,.061),focus='rig',iris=4.6,
        flurry=.61,ev=.35,blur=.239,orientation=.316,bloom=.709)
@shot(B,1.50)
def mittens(u,t):
    v=arc(u,.522)
    rig=(-.6+14.*v,81.337+3.97*v,23.38+.413*sin(pi*u),15.831,1.4,-1.637,1.276)
    eye=mix((6.11,-6.31,2.528),(7.67,-4.611,2.254),u)
    aim=mix((.325,-.071,2.092),(.052,-.215,2.109),u)
    return sight(u,t*.717+.901,eye,aim,21.9-3.24*v,rig,roll=-2.2+v*3.797,focus='rig',iris=2.2,
        moon=(-.81,.133,.024),orientation=.366,flurry=.35,ev=.258,blur=.211,bloom=.731,aurora=1.62)
@shot(B,1.50)
def over(u,t):
    v=arc(u,.159)
    rig=(-7.126+4.131*v,80.433+28.39*v,26.77+7.46*v,82.,12.68,-7.08,1.591)
    eye=mix((-7.83,-2.74,11.277),(-9.16,-3.668,7.176),u)
    aim=mix((3.56,0,1.57),(3.833,.264,2.11),u)
    return sight(u,t,eye,aim,42.961+v*5.017,rig,roll=-7.571+v*3.26,flurry=.711,blur=.264,bloom=.638,ev=.24)
@shot(B,2.25)
def climb(u,t):
    v=arc(u,.23)
    rig=(-31.6+7.12*v,135.044+39.861*v,39.416+21.66*v,80.4,18.5+4.531*cos(pi*v),-4.86,1.45)
    eye=mix((-13.44,4.586,6.385),(-11.811,3.751,3.933),u)
    aim=mix((3.962,1.236,6.33),(3.98,1.449,5.761),u)
    return sight(u,t,eye,aim,41.92+6.51*v,rig,roll=4.22-6.79*v,moon=(.281,.403,.049),flurry=.64,blur=.24,orientation=-.141,ev=.229)
@shot(B,2.25)
def moondust(u,t):
    # Unhurried silhouette over the real tower. The chime follows the skids.
    v=arc(u,.315)
    eye=mix((-8.79,161.453,31.846),(-11.431,165.322,36.337),u)
    aim=mix((-34.14,201.64,55.384),(-31.75,204.1,57.1),u)
    rig=(-50.214+26.284*v,194.48+12.532*v,66.593+4.96*v+.377*sin(pi*v),23.37,4.14+1.679*v,3.04,1.42)
    return cue(eye,aim,32.27-2.19*v,t=10.5+(t-10.5)*.453,team=rig,roll=-1.91+1.826*v,moon=(-.48,.684,.0921),
               orientation=.135,flurry=.41,bloom=.903,aurora=1.784,hour=11.99,ev=.228)
gift_anchor=V(258.516,339.12,.085)
def toss(sec):
    # At twenty metres the box arcs away from the sled. The last few beats
    # settle on the snow in front of 44. Pivot is halfway up the parcel.
    r=sec-13.14
    if r<0:return (251.383+9.786*r-1.17,336.877+.648*r,19.476+1.08*r,.407,0.,7.,0.)
    q=clip(r/3.693)
    x=gift_anchor[0]-9.18*(1.-q)**2
    y=gift_anchor[1]-2.36*(1.-q)
    z=gift_anchor[2]+19.484*(1.-q*q)+2.2*sin(pi*q)
    a=1.-s((q-.53)/.48)
    swing=max(0.,r-3.693)
    if swing>0.:
        b=clip(swing/.413)
        z+=.216*sin(b*pi)*(1.-.427*b)
        b=clip((swing-.413)/.221)
        z+=.032*sin(pi*b)
    blend=s(r/.446)
    pos=lerp((251.383+9.786*r-1.17,336.877+.648*r,19.476+1.08*r),(x,y,z),blend)
    return (*pos,.407+.385*blend,31.5*sin(8.86*q)*a,376.*(1.-(1.-q)**2)+7.,-24.9*cos(6.18*q)*a*blend)
@shot(B,1.50)
def parcel(u,t):
    v=arc(u,.27)
    at=t-13.14
    rig=(251.383+9.786*at,337.25+.648*at,17.86+1.08*at,3.782,6.,-3.,1.02)
    target=V(rig[0]-.316,rig[1],rig[2]+1.882)
    eye=V(rig[0]-4.793,rig[1]-7.039,rig[2]+3.991)
    p=toss(t)
    if p:
        factor=s(at/.571)
        box=np.asarray(p[:3])+V(0,0,.5)
        target=lerp(target,box,factor)
        eye=lerp(eye,box+V(-3.186,-4.094,2.884),factor)
    return cue(eye,target,32.26-7.56*v,t=t,team=rig,box=p,roll=4.851-8.659*v,focus='subject',iris=2.2,
               moon=(.456,.164,.044),flurry=.517,blur=.197,bloom=.721,ev=.291)
@shot(B,2.25)
def down(u,t):
    p=toss(t)
    box=np.asarray(p[:3])+V(0,0,.475)
    v=arc(u,.563)
    eye=box+lerp((3.904,-3.797,1.438),(-1.827,-4.67,-.216),v)
    return cue(eye,box,23.91+6.233*v,t=t,box=p,roll=-4.2+5.586*v,focus='subject',iris=1.959,flurry=.58,blur=.236,bloom=.676,ev=.37)
@shot(B,1.50)
def delivered(u,t):
    eye=mix((257.672,333.813,.572),(257.261,335.079,.957),u)
    aim=mix((259.041,340.41,2.442),(259.164,340.146,1.373),u,.773)
    return cue(eye,aim,38.712+4.02*arc(u),t=t,box=toss(t),focus=5.589,iris=2.632,flurry=.764,blur=.163,bloom=.73,ev=.271)

# C. Snow globe, a waltz for room A11. 90 BPM, 3/4. Match the large gate to the miniature.
@shot(C,2)
def fortyfour(u,t):
    eye=mix((257.976,336.014,1.336),(258.767,335.021,1.523),u)
    aim=mix((259.127,339.983,1.192),(259.584,340.697,1.867),u,.643)
    return cue(eye,aim,37.591+vscale(u,10),t=18.+t,box=toss(18.84),focus=3.65+2.911*s(u),iris=2.91,
               flurry=.74,bloom=.74,ev=.222)
def vscale(u,n):return arc(u,.33)*n
@shot(C,2.)
def lights(u,t):
    eye=mix((300.551,387.429,orb[2]+9.966897),(292.893,375.443,orb[2]+2.902897),u,.3)
    return cue(eye,(291.712,363.196,orb[2]+1.106897),44.-vscale(u,16.64),roll=1.285-1.784*u,
               t=18.+t,flurry=.874,bloom=.736,ev=.26)
@shot(C,1.50)
def tinsel(u,t):
    eye=mix((-6.825,-1.144,1.69),(-1.838,-1.419,1.524),u)
    aim=mix((1.764,-.251,2.145),(.049,-.042,1.944),u,.276)
    return home(eye,aim,62.1,t=18.+t,blur=.312,bloom=.681,ev=.206)
@shot(C,1.50)
def openup(u,t):
    eye=mix((-1.01,-1.674,1.546),(-.417,-.306,1.583),u,.29)
    aim=mix((-.187,.001,1.712),(-.078,2.364,1.399),u)
    return home(eye,aim,61.66+2.66*u,t=18.+t,door=clip((u-.125)*2.493),blur=.236,bloom=.585,ev=.22)
@shot(C,2.5)
def beds(u,t):
    eye=mix((-.198,1.245,1.623),(-.011,3.569,1.027),u,.461)
    aim=mix((-.018,6.511,1.438),(-.072,6.226,.993),u,.665)
    return home(eye,aim,59.-vscale(u,9.414),roll=1.074-1.421*u,t=18.+t,door=1.,bloom=.698,ev=.177)
@shot(C,1.5)
def twinkle(u,t):
    eye=mix((-.571,5.429,.231),(.236,5.077,.273),u)
    aim=mix((.494,6.114,.247),(.424,6.131,.294),u)
    return home(eye,aim,34.683,t=18.+t,focus=np.linalg.norm(eye-aim)-.071,iris=2.52,bloom=.836,ev=.29,door=1.)
@shot(C,1.50)
def smallstar(u,t):
    eye=mix((.367,5.164,.246),(-.172,5.147,.379),u)
    aim=mix((-.438,6.214,.379),(-.564,6.221,.684),u)
    return home(eye,aim,38.6-vscale(u,4.213),t=18.+t,focus=np.linalg.norm(eye-aim)-.059,iris=2.816,bloom=.817,ev=.309,door=1.)
@shot(C,2.)
def bigstar(u,t):
    eye=polar((0.,108.,0.),18.733+2.113*u,19.288-16.858*arc(u),9.447-4.695*arc(u))
    aim=mix((-.14,108.,12.61),(-1.54,108.,9.216),u)
    return cue(eye,aim,34.986+6.68*arc(u),t=14.333+t,moon=(-.168,.717,.038),orientation=-.33,
               flurry=.727,bloom=.928,ev=.19,team=None)
@shot(C,1.50)
def city(u,t):
    eye=mix((-47.171,-37.56,63.673),(-29.941,-27.74,46.933),u,.23)
    aim=mix((4.99,97.,10.112),(2.173,73.711,10.291),u)
    return cue(eye,aim,53.91-vscale(u,7.),t=t+14.333,roll=-1.455+u*2.224,
               focus=128.,iris=1.17,gate=94.,flurry=.47,bloom=.686,ev=.281)
@shot(C,1.50)
def fullsize(u,t):
    eye=mix((.424,-24.71,3.084),(.0,-33.113,4.988),u,.237)
    aim=mix((.08,-.016,6.627),(.0,-.043,7.178),u)
    return cue(eye,aim,43.296,t=14.333+t,moon=(.127,.558,.039),orientation=-.12,flurry=.631,bloom=.78,ev=.21)
@shot(C,6.50)
def souvenir(u,t):
    # The inscription, arch and centreline dissolve into the same parts
    # of the little campus. Slide around the glass as the key is released.
    v=s((u+.124)/.937)
    q=(v-s(.124/.937))/(1.-s(.124/.937))
    q=clip(q)
    a=radians(-9.+12.66*arc(u,.516)+6.416*sin(pi*u))
    aim=orb+lerp((.052,-.00823,-.05168),(0.,0.,-.0136),arc(q,.44))
    length=.109+.354*arc(q,.426)+.005*u
    elev=radians(5.481+3.696*arc(q,.61)+3.36*sin(pi*u))
    eye=aim+length*V(cos(a)*cos(elev),sin(a)*cos(elev),sin(elev))
    return cue(eye,aim,42.997-9.496*arc(q,.263),t=t+5.65,focus=length-.0141*q,iris=13.2-6.77*q,
               roll=-.645*sin(pi*u),bloom=.614,ev=.206,door=1.)

def run(letters,folder,fps=60,samples=0,limit=None):
    out=[]
    for letter in letters:
        print(letter)
        t=0
        for j,(fn,duration) in enumerate(dict(A=A,B=B,C=C)[letter]):
            n=round(fps*duration)
            if not limit or fn.__name__ in limit.split(','):
                print('%05.2f - %05.2f  %s'%(t,t+duration,fn.__name__))
                indices=np.round(np.linspace(0,n-1,samples)).astype(int) if samples else range(n)
                for k,i in enumerate(indices):
                    u=i/(n-1)
                    values=fn(u,t+i/fps)
                    if len(floors)==14 and fn in (parcel,down,delivered,fortyfour):
                        for axis in (0,3,16,29):values[axis]+=29.08311
                    name=('%s%02d_%s_%02d'%(letter,j,fn.__name__,k)) if samples else ('%s%05d'%(letter,round(t*fps)+i))
                    hold=133 if not out else (43 if samples else (41 if i==0 else 1))
                    out.append((name,hold,values))
            t+=duration
        print('Length',t)
    write(folder,out)
if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('letters')
    cli.add_argument('id')
    cli.add_argument('--samples',type=int,default=0)
    cli.add_argument('--rate',type=int,default=60)
    cli.add_argument('--only')
    flags=cli.parse_args()
    run(flags.letters,flags.id,flags.rate,flags.samples,flags.only)
