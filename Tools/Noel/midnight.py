"""Character miniatures for the campus scene. The sleigh and team face local +X."""
from sculpt import *
from evergreen import lantern

def frostband(g,c,r,h,k='snow',n=23):
    cx,cy,cz=c
    a=np.arange(n)*tau/n
    g.orbs([loc3(c)+by(t)*r for t in a],(h*.91,h*.91,h),k,8)
    g.ring(c,Z,r,h*.81,k,n)
def hat(g,p,r=1.,k='velvet',snowball=True):
    with g.at(p):
        q=curve([(0,0,0),(-.02,0,.51),(-.35,-.014,1.07),(-.964,-.087,1.28),(-1.406,-.12,.958),(-1.488,-.174,.483)],18)
        g.tube(q*r,np.interp(np.linspace(0,1,18),np.linspace(0,1,6),[1.,.86,.578,.333,.209,.058])*r,k,22)
        frostband(g,(0,0,.02*r),r,.216*r,'snow',25)
        if snowball:
            g.orb(r*q[-1],.324*r,'snow',14)
            for j in range(17):g.orb(q[-1]*r+.235*r*unit(loc3([u(-1,1),u(-1,1),u(-1,1)])),.145*r,'snow',8)
def snowman(g):
    g.orb((0,0,.188),(.87,.81,.29),'snowcap',24)
    g.orb((0,0,.674),(.743,.684,.739),'powder',30)
    g.orb((0,-.037,1.533),(.572,.559,.56),'snow',30)
    g.orbs([(s*.199,-.559,1.604) for s in [-1,1]],(.061,.05,.065),'coal',14)
    g.orbs([(s*.199-.011,-.604,1.625) for s in [-1,1]],.014,'pearls',8)
    for s in [-1,1]:
        g.orb((s*.33,-.476,1.454),(.098,.026,.048),'blush',14,(0,0,35*s))
        g.tube([(s*.489,0,.934),(s*.866,0,1.103),(s*1.159,-.146,1.388+s*.099)], [.063,.042,.024],'twine',9)
        g.tube([(s*.884,0,1.123),(s*.942,.038,1.347)],[.032,.015],'twine',7)
        # cable-knit mittens and contrasting ribbed cuffs
        with g.at((s*1.164,-.139,1.383+s*.095),(0,31*s,0)):
            g.orb((0,0,.05),(.137,.124,.184),'velvet',14)
            g.orb((-.128*s,-.01,.052),(.061,.088,.103),'crimson',10,(0,-s*41,0))
            frostband(g,(0,.0,-.094),.108,.049,'vanilla',13)
    for a in np.linspace(-.87,.87,7):
        x=.297*sin(a);z=1.532-.221*cos(a)
        g.orb((x,-.042-sqrt(.558**2-x*x-(z-1.533)**2),z),.024,'coal',8)
    for z in [.355,.661,.934]:g.orb((0,-sqrt(.69**2-(z-.67)**2),z),.079,'coal',12)
    g.tube([(0,-.543,1.505),(.018,-.724,1.527),(.065,-.93,1.547)],[.086,.062,.009],'carrot',16)
    with g.at((0,-.039,1.938),(0,0,-73)):hat(g,(0,0,0),.451)
    g.orb((0,-.051,1.149),(.619,.59,.148),'crimson',24)
    for j in range(2):
        p=curve([(-.18,-.511,1.186),(-.266,-.592,1.047),(-.394,-.573+j*.066,.853),(-.438-j*.14,-.633+j*.168,.574+j*.124)],13)
        g.tube(p,.119,'velvet',12)
        for i in [8,10]:g.tube(p[i:i+2],.121,'vanilla',12,False)
        for i in range(-2,3):
            a=p[-1]+.037*i*X
            g.tube([a,a-Z*u(.114,.18)],.015,'velvet',5)
    g.orb((-.211,-.594,1.13),(.149,.133,.153),'silk',12)
def santa(g):
    # Legs and the body inside the rolled rim.
    for s in [-1,1]:
        g.tube([(-.08,.24*s,1.06),(.554,.257*s,1.094),(.623,.263*s,.746)],[.22,.206,.163],'velvet',12)
        g.cushion((.751,.268*s,.731),(.494,.314,.326),'boot',.59,12)
        g.ring((.645,.261*s,.875),Z,.165,.033,'gilt',12)
    g.orb((.014,0,1.432),(.633,.607,.655),'velvet',28)
    frostband(g,(0,0,1.12),.523,.102)
    g.tube([(.02,0,1.31),(.02,0,1.475)],.632,'boot',36)
    g.box((.645,0,1.396),(.081,.294,.213),'gilt',.026)
    g.box((.692,0,1.396),(.031,.19,.124),'dark',.014)
    for j in range(2):g.orb((.651,0,1.571+.13*j),.054,'champagne',12)
    # Outstretched right sleeve is independently animated about this shoulder.
    g.tube(curve([(.103,.441,1.78),(.321,.684,1.62),(.666,.571,1.625),(.866,.39,1.799)],14),np.linspace(.232,.152,14),'crimson',15)
    g.orb((.816,.438,1.748),.193,'snow',15)
    g.orb((.967,.371,1.84),(.206,.149,.159),'lacquer',15)
    g.orb((1.026,.237,1.864),.079,'velvet',10)
    # Soft cheeks between the curls, brows, reading glasses and nose.
    g.orb((.11,0,2.249),(.51,.505,.529),'peach',34)
    for s in [-1,1]:
        g.orb((.085,.496*s,2.22),(.127,.095,.173),'peach',14)
        g.orb((.495,.267*s,2.183),(.094,.133,.087),'blush',16)
        g.orb((.559,.195*s,2.349),(.052,.049,.072),'dark',16)
        g.orb((.605,.193*s-.011,2.374),.017,'pearls',8)
        g.tube(curve([(.522,.092*s,2.453),(.532,.21*s,2.517),(.451,.309*s,2.475)],11),np.linspace(.046,.021,11),'snow',9)
        g.ring((.626,.204*s,2.315),X,.146,.0114,'champagne',26)
        g.tube([(.63,.348*s,2.318),(.291,.487*s,2.363),(.059,.522*s,2.342)],.0114,'gilt',6)
    g.tube([(.63,-.069,2.31),(.661,0,2.343),(.63,.069,2.31)],.014,'gilt',7)
    g.orb((.637,0,2.205),(.143,.139,.109),'blush',18)
    g.orb((.595,0,1.996),(.167,.189,.113),'boot',14)
    g.orb((.717,0,1.98),(.061,.096,.046),'silk',12)
    g.orb((.36,0,1.932),(.336,.477,.372),'vanilla',20)
    for j in range(11):
        th=(j-5)*.28
        p=(.245+.319*cos(th),.416*sin(th),1.747+.457*(1.-cos(th)))
        g.orb(p,(.176,.145,.216),'snow',14,(0,21,0),u(.9,1.))
    for s in [-1,1]:
        for j in range(4):
            g.orb((.11+j*.129,s*(.461-.036*j),2.334-.102*j),(.112,.096,.145),'snow',14)
        g.tube(curve([(.654,.002*s,2.109),(.712,.146*s,2.086),(.67,.296*s,2.034),(.55,.382*s,2.079)],12),np.linspace(.107,.022,12),'snow',10)
    with g.at((.079,0,2.608),(0,-7,8)):hat(g,(0,0,0),.486)

def wave(g):
    g.tube(curve([(0,0,0),(.067,-.294,.007),(.212,-.509,.25),(.228,-.57,.496)],13),np.linspace(.217,.153,13),'velvet',13)
    with g.at((.221,-.561,.468),(14,6,0)):
        frostband(g,(0,0,0),.152,.064,'snow',14)
        g.orb((.0,0,.209),(.174,.139,.236),'crimson',18)
        g.orb((.113,-.012,.11),(.146,.105,.099),'velvet',12,(0,-36,0))
        star(g,(.0,-.133,.209),.09,0,False)
def sled(g):
    for s in [-1,1]:
        y=.689*s
        q=curve([(-1.778,y,.31),(-1.572,y,.107),(-.836,y,.064),(.466,y,.056),(1.272,y,.088),(1.741,y,.257),(1.906,y,.62),(1.768,y,.815),(1.546,y,.743),(1.511,y,.611),(1.629,y,.521)],51)
        g.tube(q,.058,'gilt',10)
        g.tube(q+Y*.053*s,.018,'butter',6,False)
        for x in [-.887,.921]:
            g.tube(curve([(x-.182,y,.11),(x,y,.209),(x+.038,y,.384),(x+.159,y,.49)],8),.065,'brass',8)
        side=curve([(-1.633,y,1.743),(-1.27,y,1.525),(-.978,y,1.28),(-.551,y,1.227),(.14,y,1.059),(.76,y,.967),(1.334,y,1.193),(1.558,y,1.376)],34)
        wall=np.array([side,side*(1,.975,.86),side*(1,.974,.64)+[0,0,.041],np.column_stack([side[:,0]*.836,side[:,1]*.87,side[:,2]*.018+.462])])
        g.grid(wall,'crimson',flip=s<0)
        g.tube(side,.069,'gilt',10)
        g.tube(side*(1,.99,.913)+[0,s*.029,.0],.019,'stripe',6)
        g.tube(wall[-1],.054,'brass',9)
        for i in range(5):
            a=loc3((-1.126+.533*i,y*1.02,.822-.096*i/4))
            star(g,a,.174 if i==0 else .114,0,False)
        bulbs(g,wall[-1]+Y*s*.069,.147,.034,0,('butter','light'),5)
    g.cushion((-.06,0,.547),(2.728,1.24,.26),'claret',.33,20)
    g.cushion((-1.474,0,1.149),(.239,1.3,1.276),'claret',.47,16,(0,-12,0))
    g.cushion((1.375,0,.925),(.225,1.374,.934),'crimson',.54,16,(0,19,0))
    g.rod((1.55,-.69,1.383),(1.55,.69,1.383),.064,'champagne',12)
    g.rod((-1.633,-.69,1.743),(-1.633,.69,1.743),.067,'gilt',12)
    for s in (-1,1):
        g.orb((1.546,s*.687,1.391),.095,'light',10)
        g.orb((-1.63,s*.68,1.748),.086,'light',10)
    # Sacks, parcels and a candy cane peeking above the rail.
    g.orb((-1.024,.142,1.563),(.633,.572,.656),'claret',22)
    g.tube([(-1.051,.135,1.834),(-1.193,.161,2.092),(-1.104,.192,2.368)],[.393,.145,.316],'velvet',11)
    g.ring((-1.167,.16,2.103),Z,.174,.047,'gilt',16)
    for x,y,z,w,c in [(-1.296,-.394,1.527,.531,'jade'),(-1.043,-.341,1.949,.391,'crimson'),(-1.221,.279,2.217,.351,'duck')]:
        gift(g,(x,y,z),w,w*.782,18,c,'champagne')
    candy(g,(-.884,.498,1.773),.963,124)
    santa(g)

def deer(g,lead=False):
    # Barrel, haunch, brisket, raised neck. Each of the four hooves has an independent stride.
    g.orb((0,0,1.151),(.797,.285,.354),'biscuit',22)
    g.orb((-.49,0,1.129),(.331,.312,.373),'biscuit',18)
    g.orb((.434,0,1.189),(.333,.325,.442),'biscuit',20)
    g.orb((-.806,0,1.305),(.218,.093,.106),'cream',14,(0,28,0))
    g.orb((-.843,0,1.352),(.198,.096,.069),'cocoa',12,(0,28,0))
    g.tube(curve([(.406,0,1.134),(.638,0,1.453),(.764,0,1.834)],12),np.linspace(.304,.193,12),'biscuit',18)
    g.orb((.689,0,1.441),(.203,.243,.415),'cream',18,(0,28,0))
    g.orb((.868,0,1.954),(.364,.251,.316),'biscuit',24,(0,12,0))
    g.orb((1.17,0,1.85),(.264,.205,.162),'cream',20)
    g.orb((1.381,0,1.902),(.123,.126,.105),'sweet' if lead else 'coal',16)
    for s in [-1,1]:
        g.orb((1.024,s*.217,2.022),(.058,.041,.081),'coal',12,(0,0,-s*22))
        g.orb((1.045,s*.252,2.051),.015,'pearls',8)
        g.orb((.661,s*.255,2.138),(.107,.121,.219),'biscuit',12,(-39*s,-32,0))
        g.orb((.679,s*.304,2.158),(.087,.11,.176),'cream',10,(-39*s,-34,0))
        for j in range(5):
            g.orb((-.496+j*.141,s*(.275-.021*(j%2)),1.243+.076*(j%2)),.037-.004*j,'cream',7)
        # Three tines per beam plus a brow tine, with tapered tips.
        pts=[(.735,.102,2.114),(.631,.167,2.332),(.402,.322,2.542),(.263,.451,2.822),(.321,.489,3.045)]
        base=curve(pts,19)*[1,s,1]
        g.tube(base,np.linspace(.066,.016,19),'cocoa',8)
        for p in [
            [pts[1],(.771,.211,2.52),(.832,.231,2.66)],
            [pts[2],(.561,.332,2.748),(.572,.376,2.936)],
            [pts[3],(.062,.512,2.934),(-.012,.548,3.112)]]:
            g.tube(curve(p,8)*[1,s,1],np.linspace(.045,.011,8),'cocoa',7)
        for j in [5,11,17]:g.orb(base[j],.028,'butter',5)
        g.orb((.636,.275*s,1.475),.072,'gilt',10)
        g.orb((.433,.32*s,1.196),.064,'brass',10)
    g.tube([(.583,0,1.439),(.635,0,1.536)],[.307,.296],'velvet',22,False)
    g.ring((.614,0,1.522),(.39,0,1),.31,.018,'champagne',21)
    for j in range(5):
        g.orb((.636+.291*cos(1.22*j),.308*sin(1.22*j),1.465-.094*cos(1.22*j)),.062,'gilt',10)
    g.tube([(-.053,0,1.149),(.074,0,1.149)],.341,'claret',18,False)
    g.ring((.037,0,1.161),X,.341,.021,'gilt',23)
def leg(g,front):
    # Upper pivot is at the shoulder or hip. Below the knee the bones converge to the fetlock.
    if front:
        p=[(0,0,.051),(.016,0,-.15),(.069,0,-.404),(.042,0,-.52),(.25,0,-.788),(.345,0,-.924)]
    else:
        p=[(0,0,.067),(.079,0,-.149),(.025,0,-.376),(-.264,0,-.591),(-.294,0,-.795),(-.331,0,-.951)]
    g.tube(curve(p,17),np.interp(np.linspace(0,1,17),np.linspace(0,1,6),[.131,.159 if not front else .117,.092,.073,.052,.046]),'biscuit',11)
    g.tube(p[-2:], [.063,.059],'cream',9)
    g.tube([p[-1],loc3(p[-1])+[.024,0,-.11]], [.073,.093],'boot',10)
def main():
    for name,fn in [('Post',snowman),('Sleigh',sled),('Mitten',wave),('Stag',deer),('Guide',lambda m:deer(m,True)),
                    ('Fore',lambda m:leg(m,True)),('Hind',lambda m:leg(m,False))]:
        g=Mesh(name);fn(g);g.write(True)
    g=Mesh('Dust');g.orb((0,0,0),1.,'spark',5);g.write()
    g=Mesh('Cable');g.tube([(0,0,0),(1,0,0)],.014,'stripe',6,False);g.write()
    g=Mesh('Gift');gift(g,(0,0,0),1.1);g.write(True)
if __name__=='__main__':main()
