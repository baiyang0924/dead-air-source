"""Timber kiosks and wares for the west street winter market."""
from sculpt import *
from evergreen import wreath,garland,lantern
from trim import snowline,icicles
from souvenir import word

def chalet(g):
    # Half-timbered booth, open to the pavement. Return windows face along the street.
    g.box((0,0,.10),(3.25,2.18,.22),'twine',.027)
    for i in range(15):
        g.box((0,1,.27+.15*i),(3.08,.11,.147),'cocoa' if i%3 else 'biscuit',shade=u(.74,.95))
    for x in (-1.48,1.48):
        for y in (-1,1):
            g.box((x,y,1.26),(.17,.18,2.51),'twine',.014)
            for z in (.18,.83,2.17):
                g.box((x,y,z),(.219,.226,.091),'brass',.008)
        for j in range(5):
            g.box((x,0,.22+j*.148),(.135,2,.145),'cocoa' if j%2 else 'biscuit')
        for z in (.95,2.29):
            g.box((x,0,z),(.22,2,.131),'twine',.012)
        g.box((x,0,1.615),(.036,1.9,1.27),'stripe')
        for y in (-.51,0,.51):
            g.box((x,y,1.6),(.094,.069,1.31),'twine')
        for z in (1.405,1.84):
            g.box((x,0,z),(.093,1.97,.065),'twine')
        s=copysign(1,x)
        with g.at((1.62*s,0,1.75),(0,0,s*90)):
            wreath(g,r=.431,detail=0)
        for j in range(4):
            g.orb((1.61*s,u(-1.1,1.1),.016),(u(.22,.43),.58,u(.14,.22)),'powder',8)
    for j in range(17):
        x=(j-8)*.164
        g.box((x,-1,.5),(.161,.131,.77),'cocoa' if j%2 else 'biscuit',shade=u(.77,1.))
    g.box((0,-1,.918),(3.24,.695,.126),'twine',.02)
    g.box((0,-1.348,.92),(3.19,.02,.036),'gilt')
    g.box((0,-1.078,.474),(2.83,.035,.46),'twine',.012)
    # Deep rear dresser for tins, letters and dolls.
    for z in (.98,1.405,1.849):
        g.box((0,.745,z),(2.9,.45,.064),'twine',.008)
        g.box((0,.507,z),(2.9,.03,.033),'gilt')
    for x in (-.8,.8):
        g.box((x,.791,1.463),(.058,.327,1.57),'twine')
    # Steep gable clad in individual planks. Good silhouette from behind the shop.
    for s in (-1,1):
        for j in range(9):
            g.box((0,s*1.024,2.32+j*.142),(3.26-j*.38,.162,.142),'cocoa',shade=u(.68,1.))
        g.box((0,s*1.135,2.342),(3.51,.18,.174),'twine',.011)
        g.box((0,s*1.135,2.862),(.13,.126,1.14),'twine')
        for d in (-1,1):
            g.box((d*.86,s*1.13,2.97),(2.23,.17,.192),'twine',.015,(0,d*36.87,0))
        pitch=(0,s*36.87,0)
        g.box((s*.897,0,2.97),(2.334,2.833,.162),'twine',.016,pitch)
        g.box((s*.976,0,3.092),(2.389,2.868,.188),'snowcap',.068,pitch)
        for y in (-1.399,1.399):
            a=(0,y,3.796)
            b=(s*1.955,y,2.35)
            snowline(g,a,b,.123,13)
            bulbs(g,[(0,y*1.025,3.6),(s*1.825,y*1.025,2.24)],.125,.036,.016)
        with g.at((s*1.962,0,2.376),(0,0,s*90)):
            snowline(g,(-1.426,0,0),(1.426,0,0),.128,21)
            icicles(g,-1.393,1.393,-.036,-.068,.162,.407)
    snowline(g,(0,-1.39,3.769),(0,1.39,3.769),.139)
    g.box((.99,.559,3.523),(.41,.413,1.158),'claret',.021)
    for h in (3.229,3.831,4.06):
        g.box((.99,.559,h),(.524,.517,.116),'cocoa',.018)
    g.cushion((.99,.558,4.166),(.621,.62,.191),'powder')
    # Light from two lanterns and a warm bulb under the crossbar.
    for x in (-1.298,1.298):
        lantern(g,(x,-1.176,1.633),.587)
        g.rod((x,-1.176,2.147),(x,-1.176,2.346),.019,'brass')
    g.rod((0,.241,2.105),(0,.241,3.53),.017,'brass')
    g.orb((0,.241,2.094),.109,'butter')
    g.lathe((0,.241,2.1),[(.252,.009),(.24,.049),(.045,.166),(.015,.17)],'lead',12)
    wreath(g,(0,1.293,2.168),.686,180,0)
    garland(g,(-1.518,-1.34,.927),(1.518,-1.34,.927),.199,.077,2,0)
    garland(g,(-1.61,-1.326,2.38),(1.61,-1.326,2.38),.175,.081,1,0)
    for d in (-1,1):
        star(g,(d*.929,-1.31,2.642),.157)
        for i in range(4):
            snowline(g,(d*.88,.973-i*.5,.059),(d*1.62,.954-i*.5,.069),.142,6)
    g.rod((0,-1.082,3.77),(0,-1.082,4.132),.04,'brass')
    star(g,(0,-1.082,4.08),.308)

def envelope(g,p,w,tilt=0):
    with g.at(p,(0,tilt,0)):
        h=.612*w
        g.box((0,0,0),(w,.073*w,h),'cream')
        g.tube([(-.49*w,-.045*w,.48*h),(0,-.045*w,-.085*h),(.49*w,-.045*w,.48*h)],.016*w,'brass',6)
        g.orb((0,-.073*w,-.025*h),(.072*w,.04*w,.072*w),'lacquer',10)

def pillarbox(g):
    g.lathe((0,0,0),[(.004,0),(.411,0),(.415,.143),(.333,.207),(.319,.361)],'lead')
    g.lathe((0,0,0),[(.322,.345),(.32,1.318),(.379,1.354),(.397,1.436),(.375,1.472),(.173,1.555),(.001,1.571)],'lacquer')
    for z,r in [(1.366,.376),(1.22,.313),(.36,.318)]:
        g.ring((0,0,z),Z,r,.024,'gilt')
    g.orb((0,0,1.518),(.421,.419,.111),'powder')
    g.box((0,-.307,1.094),(.435,.153,.136),'claret',.019)
    g.box((0,-.392,1.094),(.394,.017,.082),'coal')
    g.box((0,-.36,1.186),(.518,.221,.066),'brass',.022)
    g.box((0,-.32,.782),(.399,.13,.364),'gilt',.035)
    g.box((0,-.394,.779),(.351,.016,.319),'spruce')
    envelope(g,(0,-.42,.802),.265)
    word(g,'POST',(0,-.415,.668),.048,'pearls')
    g.orb((0,0,.025),(.576,.494,.137),'snowcap',12)
    g.rod((0,0,1.573),(0,0,1.775),.025,'gilt')
    star(g,(0,0,1.825),.194)

def cocoa(g,x,y,z,i):
    color=('jade','crimson','paper')[i%3]
    with g.at((x,y,z),(0,0,u(-32.,19.))):
        g.lathe((0,0,0),[(.067,0),(.086,.041),(.089,.162),(.084,.17),(.078,.16),(.077,.126)],color,12)
        g.ring((.097,0,.092),Y,.049,.013,color,12)
        g.ring((0,0,.153),Z,.089,.006,'gilt',12)
        g.rod((0,0,.146),(0,0,.156),.081,'twine',12)
        for j in range(3):
            g.box((.034*cos(j*tau/3),.033*sin(j*tau/3),.165),(.044,.043,.04),'vanilla',.006,(0,j*9,j*32))
        g.rod((.036,.03,.137),(.084,.034,.269),.011,'cocoa',6)
        star(g,(0,-.089,.097),.043,lit=False)

def stock(g,shop):
    title,subtitle,key=[('中侨邮局','LETTERS TO SANTA','claret'),('热可可','HOT COCOA','spruce'),('星愿礼铺','MAKE A WISH','bluecard')][shop]
    g.box((0,-1.299,2.641),(1.535,.168,.44),'gilt',.036)
    g.box((0,-1.391,2.641),(1.485,.031,.398),key,.013)
    word(g,title,(0,-1.42,2.64),.278,'pearls')
    word(g,subtitle,(0,-1.109,.439),.143,'stripe')
    if shop==0:
        envelope(g,(0,-1.28,3.154),.614,-8)
    elif shop==1:
        with g.at((0,-1.289,3.089)):
            g.cushion((0,0,0),(.389,.105,.286),'lacquer')
            g.ring((.215,0,.027),Y,.08,.022,'gilt')
            for x in (-.093,0,.093):
                g.tube([(x,.0,.15),(x+.021,0,.225),(x-.022,0,.318)],.013,'pearls',6)
    else:
        flake(g,(0,-1.312,3.127),.27,k='butter')
    for i,z in enumerate((1.014,1.439,1.882)):
        for j,x in enumerate((-1.226,-.997,-.595,-.318,-.03,.283,.574,.965,1.231)):
            color=choose(['jade','crimson','paper','gilt','bluecard','vanilla'])
            if shop==0 and abs(x)<.79:
                envelope(g,(x,.619,z+.102),.247,u(-9,9))
            elif shop==1:
                h=u(.176,.31)
                g.rod((x,.693,z),(x,.693,z+h),.097,color,9)
                for k in (.069,h):
                    g.rod((x,.693,z+k-.01),(x,.693,z+k+.017),.101,'champagne',9)
            else:
                gift(g,(x,.704,z),.194,u(.125,.27),u(-11,11),color,'velvet' if color=='paper' else 'champagne',False)
    if shop==0:
        for i,x in enumerate((-.773,-.38,.022)):
            for j in range(4-i):
                with g.at((x,-1.141,.994+j*.033),(78,0,u(-12,12))):
                    envelope(g,(0,0,0),.316)
        g.box((.596,-1.022,1.064),(.651,.407,.16),'cocoa',.014)
        for r in range(3):
            envelope(g,(.596,-1.14+.11*r,1.192+.064*r),.477,u(-10,10))
        gift(g,(-1.189,-1.079,.982),.297,.256,17,'jade')
    if shop==1:
        for j in range(5):
            cocoa(g,-.932+.296*j,-1.176+.098*(j%2),.982,j)
        for j in range(2):
            x=.642+.389*j
            g.lathe((x,-1.092,.981),[(.148,0),(.159,.319),(.123,.37),(.119,.479)],'brass' if j else 'crimson',16)
            g.rod((x,-1.092,1.441),(x,-1.092,1.491),.146,'gilt',14)
            g.orb((x,-1.092,1.5),.043,'twine')
            flake(g,(x,-1.257,1.16),.115,k='pearls')
    if shop==2:
        for j,x in enumerate((-.992,-.648,.635,1.048)):
            gift(g,(x,-1.085,.982),.318,.23+.088*(j%2),(-1)**j*12,('jade','paper','crimson','bluecard')[j],'gilt')
        lantern(g,(0,-1.068,.982),.849)
