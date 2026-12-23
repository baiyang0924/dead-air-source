"""Christmas interiors. Coordinates are the source campus metres before the UE Y flip.
The festival banner, brass orrery and matching place settings share an eight-point star.
"""
from sculpt import *
from evergreen import garland
from souvenir import word

finish('y_hallNight','06333A',.78,0,0,2.4)
finish('y_hallVelour','741026',.81,0,0,3.1)
finish('y_hallThread','FFCB68',.42,.29,1,27)
finish('y_hallWax','FFDF9C',.63,0,1,16)
finish('y_hallCake','562318',.84,0,0,2.1)


def turned(g,c,profile,k,n=24):
    # A zero-radius row closes the top or bottom. Its azimuthal derivative
    # vanishes, so give these poles an axial normal for AO and specular light.
    rz=np.asarray(profile)
    rings=circle(1,0,n)
    grid=loc3(c)+rz[:,0,None,None]*rings+rz[:,1,None,None]*Z
    dr,dz=np.gradient(rz,axis=0).T
    normals=unit(dz[:,None,None]*rings-dr[:,None,None]*Z)
    if rz[0,0]==0:normals[0]=-Z
    if rz[-1,0]==0:normals[-1]=Z
    g.grid(grid,k,normals)


def compass(g,c,r,glow=True):
    """Eight alternately long and short star points, modelled on both faces."""
    with g.at(c):
        p=[r*(1 if i%4==0 else .66 if i%2==0 else .236) *
           loc3((cos(pi*i/8),0,sin(pi*i/8))) for i in range(16)]
        for d in (-1,1):
            for i in range(16):
                col=('stargold','starheart') if glow else ('gilt','hallThread')
                g.surfaces([p[i],p[(i+1)%16],Y*d*r*.255],
                           [(0,1,2) if d<0 else (1,0,2)],col[i%2])


def banner():
    # An embroidered book and stars in the recess of the library's festival screen.
    g=Mesh('HallBanner')
    g.box((0,0,4.657),(5.33,.069,9.314),'hallNight')
    for h in (.089,.207):
        for sign in (-1,1):
            for z in (h,9.314-h):
                g.box((0,-.041,z),(5.33-2*h,.012,.022 if h>.1 else .048),'hallThread')
            g.box((sign*(2.665-h),-.041,4.657),(.022 if h>.1 else .048,.012,9.314-2*h),'hallThread')
        for z in (.431,8.883):
            for x in (-2.234,2.234):
                g.box((x,-.062,z),(.324,.03,.324),'gilt',rot=(0,45,0))
                g.box((x,-.083,z),(.241,.024,.241),'hallNight',rot=(0,45,0))
                compass(g,(x,-.091,z),.131)
    word(g,'中侨',(0,-.075,4.94),.496,'hallThread',spacing=.46)
    word(g,'冬夜书会',(0,-.075,3.876),.814,'hallThread',spacing=.097)
    word(g,'MERRY CHRISTMAS',(0,-.075,2.954),.164,'champagne',spacing=.28)

    for x in (-1.65,1.65):
        g.box((x,-.079,4.94),(1.14,.022,.017),'gilt')
        compass(g,(x,-.083,4.94),.167,False)
    for r in (1.327,1.419):
        g.ring((0,-.072,7.026),Y,r,.014,'gilt',72)
    for a in np.linspace(0,tau,48,endpoint=False):
        g.orb((1.374*cos(a),-.081,7.026+1.374*sin(a)),.026,'hallThread',5)
    compass(g,(0,-.139,7.474),.807)
    for i in (-1,1):
        for x,z,r in [(1.967,7.009,.284),(1.797,6.39,.085),(.72,7.26,.153),(.575,7.78,.083),
                      (1.982,1.431,.145),(1.48,1.704,.109),(.859,1.133,.11)]:
            compass(g,(x*i,-.12,z),r,False)
        for j in range(4):
            # Fanned sheets on a book with a embossed cover.
            q=curve([(0,-.124,6.108),(.431*i,-.124,6.235+.084*j),
                     (1.013*i,-.124,6.208+.139*j),(1.388*i,-.124,6.335+.172*j)],17)
            g.tube(q,.039 if not j else .022,'hallThread' if j else 'gilt',6)
        g.tube([(0,-.13,6.108),(0,-.13,5.972),(1.405*i,-.13,6.178),(1.405*i,-.13,6.32)],.034,'gilt',8)
    for side in (-1,1):
        for j in range(4):
            x=(.276+j*.541)*side
            h=1.19-j*.227
            g.box((x,-.087,.488+h*.36),(.049,.027,h*.72),'gilt')
            for n in range(3):
                w=(.228-.046*n)*(1.-j*.081)
                z=.541+.24*h*n
                g.tube([(x-w,-.104,z),(x,-.104,z+.436*h),(x+w,-.104,z)],.021,'hallThread',5)
    compass(g,(0,-.111,2.113),.357)
    garland(g,(-2.998,-.216,9.394),(2.998,-.216,9.394),.494,.185,2)
    g.write()


def orrery():
    # Astrolabe with an equatorial dial, two tilted orbits and little moons.
    g=Mesh('HallOrrery')
    for z in (0,.135,-.135):
        g.ring(Z*z,Z,2.596,.027 if z else .07,'hallThread' if z else 'brass',96)
    for i in range(72):
        a=i*tau/72
        u=by(a)*2.596
        h=.138 if i%3==0 else .06
        g.rod(u-Z*h,u+Z*h,.022 if i%3==0 else .011,'champagne',6)
        if i%3==0:
            g.orb(u*1.027,.061,'honey',8)
        if i%6==0:
            z=.96 if i%12==0 else .546
            g.rod(u-Z*.1,u-Z*z,.012,'gilt',6)
            with g.at(u-Z*z,(0,0,degrees(a)+90)):
                compass(g,(0,0,0),.238 if z>.6 else .155)
                g.ring((0,0,0),Y,.258 if z>.6 else .171,.01,'champagne')
            g.orb(u+Z*.151,.1,'lacquer',8)
        if i%12==0:
            q=curve([u+Z*.149,u*.892+Z*1.261,u*.466+Z*2.282,Z*2.679],25)
            g.tube(q,.026,'brass',6)
            bulbs(g,q,.245,.032)
    for idx,(tilt,heading,r) in enumerate([(52,14,2.15),(-36,48,1.756),(65,-44,1.33)]):
        with g.at(rotation=(tilt,0,heading)):
            g.ring((0,0,0),Z,r,.036,'gilt',72)
            g.ring((0,0,0),Z,r-.091,.011,'stripe',72)
            angle=[.38,2.111,4.341][idx]
            for a in (angle,angle+pi):
                with g.at(by(a)*r,(0,29,0)):
                    g.orb((0,0,0),.205,('jade','lacquer','honey')[idx],16)
                    g.ring((0,0,0),Z,.288,.022,'hallThread')
                    g.ring((0,0,0),Z,.348,.008,'gilt')
                    g.orb((.284,0,0),.063,'pearls',8)
    for i in range(3):
        with g.at(rotation=(0,0,i*60)):
            compass(g,(0,0,0),1.137)
    g.orb((0,0,0),.318,'starheart',16)
    g.rod(Z*-2.222,Z*4.341,.041,'brass')
    for h in (2.66,-2.169):
        turned(g,(0,0,h),[(0,-.252),(.11,-.211),(.208,-.076),(.258,-.039),
                         (.259,.023),(.123,.079),(.072,.225),(0,.247)],'gilt')
        g.orb(Z*(h+.038),(.207,.207,.113),'honey')
    g.orb((0,0,-2.56),(.103,.103,.231),'stripe')
    g.write(True)


def candle(g,c,h=.333,r=.042,n=9):
    with g.at(c):
        turned(g,(0,0,0),[(0,0),(.91*r,0),(r,r*.15),(r,h-r*.11),(.89*r,h),(0,h-r*.15)],'hallWax',n)
        g.rod(Z*h,Z*(h+.53*r),.076*r,'dark',5)
        g.tube([Z*(h+.229*r),Z*(h+.82*r),Z*(h+1.62*r)+X*(r*.165),Z*(h+2.8*r)+X*(r*.42)],
               [r*.116,r*.46,r*.332,r*.046],'light',n,False)
        g.orb(Z*(h+.865*r),(r*.469,r*.469,r*.636),'butter',n)


def taper():
    g=Mesh('FloatTaper')
    candle(g,(0,0,0),.405,.043)
    for a,l in [(1.49,.079),(2.33,.049),(4.78,.129),(5.33,.08)]:
        g.orb(by(a)*.041+Z*(.401-l*.48),(.008,.008,l*.527),'hallWax',6)
    g.ring(Z*.017,Z,.043,.004,'champagne',10)
    g.write()


def wreath_path(g,p,r,step):
    g.tube(p,r*.733,'spruce',6,False)
    for i,c in enumerate(place_on_path(p,step)):
        d=unit(c*[1,1,0])
        t=degrees(atan2(d[1],d[0]))
        l=r*loc3((.761,1.491,.846))
        g.orb(c+d*r*.386,l,choose(('pine','boxwood','needles','cypress')),5,
              ((1 if i%2 else -1)*32,0,t))
        if i%3==0:
            g.orb(c+d*r*.986+Z*r*.11,r*.596,choose(('gilt','apple','lacquer')),6)
        else:
            g.orb(c+d*r*1.146-Z*.36*r,r*.272,'butter' if i%2 else 'light',5)


def greenery():
    g=Mesh('HallSpiral')
    def point(t):
        return .451*by(t*2.1*tau-pi*.5)+Z*t*2.53
    wreath_path(g,[point(t) for t in np.linspace(0,1,99)],.108,.087)
    for t in (.0,.498,1.):
        bow(g,point(t)*[1.181,1.181,1],.245,360*t*2.1)
    g.write()
    g=Mesh('HallCoronet')
    wreath_path(g,circle(1.358,0,92),.123,.084)
    for i in range(12):
        a=i*tau/12
        with g.at(by(a)*1.358,(0,0,degrees(a)+90)):
            h=.329+.124*cos(3*a)
            g.rod(-Z*.051,-Z*h,.006,'champagne',5)
            if i%3:
                g.orb(-Z*h,.096,'lacquer' if i%2 else 'gilt',8)
                g.ring(-Z*h,Z,.095,.005,'hallThread',12)
            else:
                bow(g,(0,-.106,0),.242)
                star(g,-Z*h,.164)
    g.write()

    g=Mesh('HallSwag')
    garland(g,(-2.5,0,0),(2.5,0,0),.455,.113,2)
    for i in (-1,1):
        with g.at((i*1.25,0,-.455)):
            g.rod(-Z*.094,-Z*.433,.009,'champagne',5)
            compass(g,-Z*.412,.179)
            for j in (-1,1):
                g.rod(X*.373*j,X*.373*j-Z*.252,.009,'champagne',5)
                g.orb(X*.373*j-Z*.249,.092,'lacquer',8)
    g.write()

    g=Mesh('HallDrape')
    for i in range(5):
        q=curve([(-2.5,0,0),(-1.25,0,-.411-i*.151),
                 (0,0,-.519-i*.191),(1.25,0,-.411-i*.151),(2.5,0,0)],33)
        if i in (0,4):
            bulbs(g,q,.19,.034,.013)
        elif i==2:
            for j,c in enumerate(place_on_path(q,.57)):
                h=.805+.131*sin(j*4)
                g.rod(c,c-Z*h,.007,'gilt',5)
                if j%2:compass(g,c-Z*h,.137)
                else:g.orb(c-Z*h,.109,'apple' if j%4 else 'champagne',8)
    g.write()


def shelves():
    # Atop the semicircular Information Commons bookcases, with outward pleats.
    g=Mesh('HallShelf')
    arc=np.linspace(-1.288,1.288,87)
    wreath_path(g,[2.286*by(t) for t in arc],.096,.078)
    for i in range(5):
        t=(i-2)*.616
        with g.at(2.302*by(t),(0,0,90+degrees(t))):
            bow(g,(0,-.102,.023),.189)
            candle(g,Z*.077,.156,.035,7)
        if i<4:
            q=[2.473*by(t+.616*v)-Z*(.131+.184*sin(pi*v)) for v in np.linspace(0,1,19)]
            bulbs(g,q,.137,.017,.006)
            compass_at=t+.308
            with g.at(2.473*by(compass_at)-Z*.378,(0,0,90+degrees(compass_at))):
                compass(g,(0,0,0),.084)
    g.write()

    # Shorter drops above the canteen. Avoid stretching the glass balls
    # when spanning its wider column grid below a much lower ceiling.
    g=Mesh('HallFestoon')
    for i in range(2):
        q=curve([(-4.158,0,0),(-2.079,0,-.249-i*.279),(0,0,-.312-i*.394),
                 (2.079,0,-.249-i*.279),(4.158,0,0)],47)
        bulbs(g,q,.219,.022,.009)
    for j,c in enumerate(place_on_path(q,.678)):
        h=.319+.103*sin(j*4)
        g.rod(c,c-Z*h,.008,'gilt',5)
        if j%2:compass(g,c-Z*h,.125)
        else:g.orb(c-Z*h,.085,'lacquer' if j%4 else 'gilt',10)
    g.write()


def carpet():
    g=Mesh('HallRunner')
    g.box((0,0,.007),(20,1.702,.014),'hallVelour')
    for s in (-1,1):
        for y,w,k in [(.721,.121,'hallNight'),(.648,.013,'champagne'),(.798,.027,'gilt')]:
            g.box((0,s*y,.015),(20,w,.004),k)
        for j in range(49):
            g.box((j*.41-9.84,s*.726,.018),(.057,.057,.004),'champagne',rot=(0,0,45))
    for x in (-9.276,9.276):
        with g.at((x,0,.018),(90,0,0)):
            compass(g,(0,0,0),.38,False)
            g.ring((0,0,0),Y,.451,.007,'gilt')
    g.write()


def icing(g,c,scale=1):
    """Christmas pudding. Walnut-coloured sponge, scalloped cream, currants and holly."""
    with g.at(c):
        s=scale
        turned(g,(0,0,0),s*np.array([(0,.002),(.113,.002),(.145,.02),(.145,.027),
                                      (.11,.013),(0,.013)]),'vanilla',20)
        g.ring(Z*.027*s,Z,.142*s,.003*s,'gilt',20)
        turned(g,(0,0,0),s*np.array([(.104,.01),(.103,.093),(.094,.122),(.061,.141),
                                     (0,.14)]),'hallCake',20)
        g.orb(Z*.131*s,s*loc3((.101,.101,.024)),'snow',12)
        for j in range(12):
            a=tau*j/12
            g.orb((by(a)*.089+Z*.117)*s,loc3((.023,.027,.022+(.019 if j%3==0 else 0)))*s,
                  'vanilla',6,(0,0,degrees(a)))
            g.orb((by(a)*.108+Z*.033)*s,.011*s,'cream',5)
            if j%2:
                g.orb((by(a)*.071+Z*.156)*s,.018*s,'apple',6)
        for a in (0,120,240):
            with g.at(Z*.151*s,(0,0,a)):
                g.orb(loc3((.032,0,.014))*s,s*loc3((.044,.018,.009)),'boxwood',6,(0,-24,0))
                g.orb(loc3((.012,0,.031))*s,.017*s,'lacquer',7)


def mug(g,c):
    with g.at(c):
        turned(g,(0,0,0),[(0,.002),(.037,.002),(.044,.015),(.048,.098),
                         (.041,.098),(.041,.08)],'claret',14)
        g.ring((0,0,.099),Z,.045,.003,'gilt',14)
        g.ring((.045,0,.054),Y,.031,.006,'claret',10)
        g.rod(Z*.08,Z*.09,.043,'hallCake',12)
        g.orbs([(-.013,.014,.092),(.014,.001,.095),(-.009,-.018,.093)],.013,'vanilla',5)
        star(g,(0,-.046,.052),.024,lit=False)


def candlestick(g,c,scale=1):
    with g.at(c):
        s=scale
        turned(g,(0,0,0),s*np.array([(0,0),(.066,0),(.066,.013),(.039,.02),(.018,.051),
                         (.011,.133),(.03,.146),(.027,.165),(.012,.182),(.012,.218),
                         (.047,.223),(.048,.239),(.034,.247),(0,.236)]),'gilt',12)
        g.ring(Z*.238*s,Z,.049*s,.004*s,'brass',10)
        candle(g,Z*.241*s,.17*s,.022*s,7)


def serving(g,x,y,napkin=False):
    with g.at((x,y,0),(0,0,180 if y>0 else 0)):
        turned(g,(0,0,0),[(0,.003),(.083,.003),(.113,.018),(.113,.023),(.089,.012),(0,.012)],
                'vanilla',14)
        g.ring(Z*.021,Z,.11,.0035,'gilt',14)
        if napkin:
            g.box((0,0,.023),(.057,.149,.016),'velvet',rot=(0,0,21))
            g.box((0,0,.032),(.068,.029,.005),'gilt',rot=(0,0,21))
        else:
            g.orb((0,.012,.034),(.077,.056,.029),'biscuit',7)
            for p in (-1,1):
                g.orb((p*.044,-.022,.029),(.031,.031,.02),'cream',5)
            g.orb((0,-.039,.019),.015,'apple',5)
        for sign in (-1,1):
            g.box((.138*sign,0,.005),(.012,.158,.006),'champagne')
            if sign==1:g.orb((.138,.067,.007),(.018,.025,.006),'champagne',6)
            else:
                for i in (-1,0,1):
                    g.box((-.138+.008*i,.061,.006),(.004,.049,.006),'champagne')


def tables():
    # Keep the campus table's tissue holder in the opening between the two settings.
    g=Mesh('HallSupper')
    g.box((0,0,.003),(1.45,.253,.006),'hallVelour')
    for s in (-1,1):
        x=s*.722
        g.box((x,0,-.134),(.007,.253,.278),'hallVelour')
        for t in (-1,1):
            y=.099*t
            g.box((x+s*.004,y,-.134),(.005,.029,.278),'pine')
            g.box((x+s*.006,y,-.134),(.005,.005,.278),'gilt')
        g.box((0,s*.099,.007),(1.45,.029,.004),'pine')
        g.box((0,s*.099,.01),(1.45,.006,.003),'gilt')
        for d in np.arange(-.108,.118,.024):
            g.rod((x,d,-.273),(x,d,-.306),.005,'champagne',4)
        with g.at((x+s*.009,0,-.147),(0,0,s*90)):
            compass(g,(0,0,0),.078,False)
        for y in (-.259,.259):serving(g,.365*s,y,y<0)
        for x2 in (.159,.542):
            g.box((x2*s,0,.009),(.041,.25,.004),'pine')
            g.box((x2*s,0,.012),(.009,.25,.002),'champagne')
    icing(g,(.351,0,.007),.83)
    candlestick(g,(-.338,0,.007),1.06)
    mug(g,(-.524,0,.007))
    mug(g,(.588,0,.007))
    g.write(True)
    g=Mesh('HallFeast')
    g.rod(Z*.001,Z*.005,.683,'hallVelour',40)
    for d in (.65,.623,.319,.299):
        g.ring(Z*.006,Z,d,.004,'champagne',40)
    for j in range(18):
        with g.at(.636*by(tau*j/18)+Z*.009,(90,0,j*20)):
            compass(g,(0,0,0),.041,False)
    icing(g,(0,-.051,.006),1.461)
    for s in (-1,1):
        serving(g,s*.268,-.37,s<0)
        mug(g,(s*.451,-.21,.005))
        candlestick(g,(.343*s,.131,.005),1.214)
        gift(g,(.398*s,.312,.005),.121,.097,angle=s*13,paper='jade' if s<0 else 'crimson')
    g.write(True)


def classroom():
    g=Mesh('HallBooks')
    for n,(a,k) in enumerate([(-8,'hallNight'),(8,'hallVelour'),(1,'jade')]):
        with g.at(Z*n*.042,(0,0,a)):
            g.box((0,0,.021),(.208,.153,.036),'paper')
            for h in (.002,.04):
                g.box((0,0,h),(.223,.16,.005),k)
            g.box((0,-.079,.021),(.223,.009,.041),k)
            for x in (-.088,-.076,.076,.088):
                g.box((x,-.084,.021),(.004,.005,.038),'gilt')
    gift(g,(0,0,.128),.145,.103,-12,'crimson')
    g.write(True)
    g=Mesh('HallCard')
    with g.at((-.01,0,.002),(0,0,-9)):
        g.box((0,0,.003),(.226,.145,.006),'paper')
        g.box((.081,.042,.007),(.039,.039,.004),'velvet')
        for n in range(3):
            g.box((-.028,-.015*n,.007),(.103,.003,.003),'brass')
    with g.at((0,.076,.091),(17,0,0)):
        g.box((0,0,0),(.139,.008,.188),'hallVelour',.003)
        for x in (-.062,.062):g.box((x,-.005,0),(.002,.002,.173),'gilt')
        for n in range(3):
            w=.049-.012*n
            z=n*.033-.057
            g.tube([(-w,-.007,z),(0,-.007,z+.06),(w,-.007,z)],.003,'hallThread',5)
        compass(g,(0,-.008,.07),.015)
    g.box((0,.128,.091),(.139,.008,.188),'velvet',rot=(-17,0,0))
    mug(g,(-.167,-.006,0))
    g.write(True)
    # Chalk trees, simple lettering and hand-drawn snow in the side blackboards.
    g=Mesh('HallChalk')
    for i in (-1,1):
        with g.at((2.378*i,0,0)):
            word(g,'圣诞快乐' if i<0 else '平安喜乐',(0,0,.355),.245,'paper',spacing=.096)
            for j in range(3):
                x=(j-1)*.369
                h=.668 if j==1 else .413
                for n in range(3):
                    w=.184-.038*n
                    z=-.548+.227*h*n
                    g.tube([(x-w,0,z),(x,0,z+.41*h),(x+w,0,z)],.013,'paper',5)
                star(g,(x,0,-.548+.855*h),.059,lit=False)
            for x,z in [(-.583,-.136),(.514,.044),(-.318,.077),(.58,-.269)]:
                flake(g,(x,0,z),.065,k='snowcap')
    g.write()


def library(place,light):
    # Keep the middle aisle, sightline to the festival screen and fire exits clear.
    mid=231.51
    floor=5.051
    place('HallRunner',171.658,mid,floor,0,[1,.91,1])
    place('HallBanner',184.976,mid,5.598,-90)
    place('HallOrrery',172.558,mid,11.848,-90)
    light(172.558,mid,11.487,515,7.4,'FFC871')
    light(182.728,mid,8.231,361,5.7,'FFD280')
    for sign in (-1,1):
        y=mid+sign*5.719
        place('FirStreet',181.894,y,floor,-90+sign*12,1.47)
        place('Parcel',180.28,y,floor,-90-sign*15,1.057)
        place('Parcel',181.586,y-sign*1.998,floor,-90+sign*44,.672)
        light(180.492,y,7.856,353,6.1,'FFAA4F')
        place('Wreath',185.067,y,13.59,-90,1.203)
        place('HallSwag',184.889,mid+sign*6.477,14.978,-90,[1.208,1,1.426])
        # Swags above the galleries, and a second lower row along the exhibition tables.
        facing=0 if sign>0 else 180
        for i in range(5):
            place('HallSwag',161.691+i*5,mid+sign*9.647,9.413,facing,[1,1.52,1.34])
            place('HallSwag',166.312+i*2.499,mid+sign*7.871,5.806,facing,.492)
            if i%2==0:
                light(166.312+i*2.499,mid+sign*6.927,7.349,170,4.9,'FFB962')
        for i in range(4):
            x=161.772+i*6.54
            place('HallDrape',x,mid+sign*8.317,15.994,facing,[1.31,1.357,1.57])
        place('FirStreet',161.19,mid+sign*7.223,floor,facing,.921)
        place('Parcel',161.401,mid+sign*6.136,floor,facing,.533)

        # Floating tapers keep a hollow around the orrery. The game offsets each one.
        for i in range(10):
            for j in range(5):
                x=163.363+1.763*i+u(-.34,.34)
                dy=2.117+1.444*j+u(-.369,.369)
                z=u(7.856,11.496)+.286*j
                if hypot(x-172.558,dy)<3.23:z=u(7.981,9.384)
                place('FloatTaper',x,mid+sign*dy,z,u(0,360),u(.728,1.352),54)
        for i in range(6):
            place('Lantern',164.518+i*2.458,mid+sign*.787,floor,0,.357,39)
        for i in range(2):
            light(166.53+10.174*i,mid+sign*2.772,7.326,257,5.475,'FFBD67')

    # Information Commons. The existing four ceiling discs have concentric rails.
    for sign in (-1,1):
        facing=0 if sign>0 else 180
        place('HallSwag',221.425,mid+sign*7.061,8.112,facing,[1.011,.876,.803])
        for x in (214.643,228.001):
            place('HallSpiral',x,mid+sign*2.512,5.537,-90 if x<221 else 90,[1.093,1.093,.981])
        for x in (217.787,225.047):
            place('HallCoronet',x,mid+sign*4.331,8.306,facing,[1.57,1.57,1.014])
        for x,angle in ((218.964,180),(223.983,0)):
            place('HallShelf',x,mid+sign*4.827,6.229,angle,1,37)
        for x,t in ((218.766,1),(224.186,-1)):
            tx=x-.253*t
            ty=mid+sign*4.827+.112*t
            place('FirDesk',tx,ty,5.749,facing,.817,31)
            place('HallBooks',x+.23*t,mid+sign*4.827-.206*t,5.749,facing,.892,28)
            light(tx,ty,6.486,89,3.144,'FFAB5D')
        x=215.417 if sign<0 else 227.514
        y=mid+sign*4.757
        place('FirStreet',x,y,floor,facing,.487)
        place('Parcel',x+.557*sign,y-sign*.381,floor,facing,.321)
        light(x,y-sign*.596,6.615,127,3.902,'FFC067')


def dining(place,light):
    # Building 13 has gaps for the two doors, service counters and banquettes.
    rows=(248.11,250.694,254.136,256.717,260.034,262.577,264.974,
          273.806,276.203,278.746,282.063,284.644,288.086,290.67)
    for i,x in enumerate((-190.182,-187.311,-181.419,-178.243,-174.356)):
        for j,y in enumerate(rows):
            if i==0 and j in (3,4,9,10) or i>=3 and j in (6,7):continue
            reverse=(i+j)%2
            place('HallSupper',x,y,1.242,90+180*reverse,1,31)
            if j in ((2,5,8,11) if i in (0,3) else (4,9)):
                light(x,y+(.226 if reverse else -.226),1.843,23,2.124,'FFBD68',16)

    for i,x in enumerate((-192.958,-184.599,-176.252)):
        for j in range(6):
            y=250.765+j*7.45
            place('HallSpiral',x,y,.937,90 if i<2 else -90,[.806,.806,1.107],49)
            place('HallCoronet',x,y,4.047,0,[1.352,1.352,.997],49)
            if j<5:
                place('HallSwag',x,y+3.725,3.831,90,[1.487,1.028,.838],51)
            if i<2:
                place('HallFestoon',x+4.164,y,4.032,0,1,48)
        for y in (252.938,262.958,275.822,285.842):
            light(x+1.251,y,2.57,209,5.413,'FFB255')
    for x,y,s in [(-184.599,269.39,.612),(-176.218,246.588,.527),(-176.218,292.192,.527)]:
        place('FirStreet',x,y,.479,90,s)
        place('Parcel',x+.799,y,.479,90,.548)
        light(x+.922,y,2.594,206,4.918,'FFBC6B')
    for y in (245.202,293.573):
        face=180 if y<250 else 0
        for i in range(4):
            place('HallSwag',-193.752+i*6.25,y,3.859,face,[1.25,1,1.171],52)
        place('Wreath',-184.599,y,2.437,face,.809,53)
    for i in range(8):
        place('HallSwag',-196.255,248.387+i*6,3.899,90,[1.2,.764,.759],51)

    # Building 40. The red mesh shades and white drums are deliberately offset.
    for x in (302.462,311.424,320.336,329.298):
        for j,y in enumerate((209.675,212.961,217.814,221.1)):
            place('HallFeast',x,y,1.532,180*(j%2),1,34)
        for y,t in ((211.318,1),(219.457,-1)):
            place('HallCoronet',x-.881*t,y+.112*t,3.238,0,[.821,.821,.776],47)
            place('HallCoronet',x+.938*t,y,3.298,90,[.976,.976,.796],47)
            light(x,y,2.488,198,4.336,'FFA95D')
            light(x,y-1.621,2.243,21,2.063,'FFC77D',16)
    for x in (306.959,324.801):
        for y in (209.947,217.97,225.996):
            place('HallSpiral',x,y,1.29,0,[1.238,1.238,1.185],51)
    for i in range(7):
        place('HallSwag',299.061+i*5.607,227.149,4.699,0,[1.119,.906,.788])
        place('HallSwag',299.061+i*5.607,207.16,4.398,180,[1.119,.906,1.285])
    for sign in (-1,1):
        x=315.88+sign*17.916
        for i,y in enumerate((210.21,214.217,218.225,222.233)):
            place('FirDesk',x-.362,y,1.539,0,.754,28)
            place('HallSwag',315.88+sign*19.371,y,4.142,-sign*90,.802,48)
            if i%2==0:
                place('Sprig',315.88+sign*19.371,y,2.963,-sign*90,.551,38)
        x=315.88+sign*17.171
        place('FirStreet',x,225.328,.774,0,.58)
        place('Parcel',x-.43*sign,224.663,.774,0,.438)
        light(x,224.751,2.579,194,5.109,'FFB356')


def lecture(place,light):
    place('HallChalk',132.535,95.254,6.129,-90,1,29)
    place('HallSwag',132.49,95.254,7.636,-90,[1.343,.919,.802],34)
    for sign in (-1,1):
        place('Sprig',120.48,95.254+sign*1.582,7.089,90,.429,33)
    place('HallSwag',120.518,95.254,6.614,90,[.925,.715,.563],32)
    for i in range(4):
        x=122.188+2.983*i
        place('HallSwag',x,99.318,7.769,0,[.596,.782,.933],33)
        place('Crystal',x,99.355,6.818,0,.273,28)
        for t in (-1,1):
            place('FloatTaper',x+.494*t,99.217,u(5.756,6.52),0,u(.749,.968),27)
    for j,y in enumerate((92.882,94.301,96.825,98.246)):
        for i in range(7):
            x=122.071+1.228*i
            if (i+j)%3==0:
                place('HallBooks',x,y-.28,5.099,-90+u(-14,14),1,24)
            if (i+2*j)%4==0:
                place('FirDesk',x,y+.288,5.099,-90,.479,28)
            elif (i+j)%3==1:
                place('HallCard',x,y+.22,5.099,-90+u(-8,8),1,24)
    for x,y in ((131.514,98.646),(121.192,92.357)):
        place('FirStreet',x,y,4.332,-90,.53 if x>125 else .443,39)
        place('Parcel',x,y+(-.741 if x>125 else .74),4.332,-90,.427,31)
        light(x,y,6.082,165,4.031,'FFB55E')
    for x in (123.196,128.551):
        light(x,98.489,6.321,96,3.531,'FFBF68')


def build(put,lamp):
    # Never advance the outdoor decorators' random stream.
    saved=rnd.getstate()
    rnd.seed(35134010)
    def place(key,x,y,z,yaw=0,s=1,reach=67):
        put(key,x,y,z,yaw,s,reach,'Wall')
    def light(x,y,z,power,reach,color,cull=53):
        lamp(x,y,z,power,reach,color,cull,'Wall')
    try:
        banner()
        orrery()
        taper()
        greenery()
        carpet()
        tables()
        classroom()
        seed=rnd.getstate()
        shelves()
        rnd.setstate(seed)
        library(place,light)
        dining(place,light)
        lecture(place,light)
    finally:
        rnd.setstate(saved)
