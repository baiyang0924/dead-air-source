"""Four desks under four lofts, ensuite, loggia. +Y points to the loggia."""
from home_shell import *
import room_print as rp
import random
# Room-local coordinates. The face of the door is y=0, floor is z=0.
A=WIDTH-.059
L=6.78
D=EDGE-HALL
DOOR=-.436
PASS=1.014
BOTTOM=1.953

def between(g,a,b,k,**kw):
    assert min(T(b)-a)>1.e-6,(a,b)
    g.box((T(a)+b)*.5,T(b)-a,k,**kw)
def glyph(g,code,x,y,z,r,k='ink'):
    # Blank room identity in the build. These digits label personal storage only.
    for bar in ('abcdef','bc','abdeg','abcdg','bcfg','acdfg','acdefg','abc','abcdefg','abcdfg')[int(code)]:
        a,b,w,h={'a':(0,2,2,.29),'b':(1,1,.29,2),'c':(1,-1,.29,2),'d':(0,-2,2,.29),
                 'e':(-1,-1,.29,2),'f':(-1,1,.29,2),'g':(0,0,2,.29)}[bar]
        g.box((x+a*r,y,z+b*r),(r*w,.002,r*h),k)

def bank(g):
    for i in range(4):
        y=.11+(i+.5)*.549
        g.box((-A+.27,y,1.473),(.54,.548,2.931),'oak2')
        g.box((-A+.55,y,1.07),(.025,.542,2.106),'milk',.004)
        g.box((-A+.55,y,2.539),(.025,.542,.818),'white',.004)
        g.box((-A+.564,y-.216,1.243),(.009,.096,1.764),'maple',.002)
        for z in [1.05,2.36]:
            x=-A+.592
            g.tube([(x-.024,y-.121,z-.117),(x,y-.121,z-.117),(x,y-.121,z+.117),(x-.024,y-.121,z+.117)],.008,'nickel')
        with g.at((-A+.565,y+.193,2.047),(0,0,90)):glyph(g,4-i,0,0,0,.016)
    g.solid((-A+.287,1.19,1.49),(.574,2.24,2.98),0,3)
    for y in [.081,2.327]:g.box((-A+.285,y,1.49),(.57,.047,2.98),'maple',.008)
    g.box((-A+.496,1.197,.056),(.087,2.25,.11),'oak3')

def tap(g,x,y,z):
    g.rod((x,y,z),(x,y,z+.133),.023,'chrome',16)
    g.tube([(x,y,z+.07),(x,y,z+.10),(x,y+.036,z+.122),
            (x,y+.139,z+.127),(x,y+.152,z+.111)],.014,'chrome',13)
    g.rod((x,y,z+.12),(x,y,z+.155),.019,'chrome')
    g.box((x,y+.043,z+.16),(.036,.111,.012),'chrome',.005)
def sink(g,w,l=.512,z=.852):
    # Counter with a real open bowl, above an oak base.
    r=min(w*.313,.37)
    g.box((0,l*.485,(z-.165)*.5),(w-.054,l-.043,z-.165),'oak')
    for s in [-1,1]:
        g.box((s*(w*.5-.043),l*.49,z-.103),(.029,l-.044,.143),'oak')
    g.box((0,l-.04,z-.103),(w-.068,.012,.143),'oak')
    for s in [-1,1]:g.box((s*w*.237,l-.025,z*.524),(w*.469,.025,z-.125),'maple',.004)
    g.box((0,l-.038,z-.094),(w-.08,.034,.018),'rim')
    g.box((0,.05,z),(w,.115,.072),'quartz',.005)
    g.box((0,l-.023,z),(w,.058,.072),'quartz',.005)
    for s in [-1,1]:
        g.box((s*(w*.25+r*.5),l*.5+.029,z),(w*.5-r,l-.165,.072),'quartz',.004)
        g.box((s*(r-.003),l*.5+.029,z-.048),(.015,l-.166,.155),'basin',.004)
        g.box((s*(w*.5-.023),l*.49,z+.081),(.038,l,.114),'quartz',.005)
    for y in [.109,l-.053]:g.box((0,y,z-.05),(2*r,.012,.15),'basin')
    g.box((0,l*.5+.026,z-.119),(2*r,l-.154,.025),'basin',.011)
    g.rod((0,l*.5+.017,z-.12),(0,l*.5+.017,z-.098),.029,'chrome',16)
    g.box((0,.015,z+.076),(w,.037,.162),'quartz',.006)
    tap(g,0,.068,z+.038)
def bottle(g,c,h,k='teal',pump=True):
    x,y,z=c;r=.217*h
    g.rod(c,(x,y,z+h*.762),r,k,11)
    g.rod((x,y,z+h*.25),(x,y,z+h*.59),r*1.022,'milk',11)
    g.rod((x,y,z+h*.76),(x,y,z+h*.89),r*.59,'frame',10)
    if pump:
        g.rod((x,y,z+h*.85),(x,y,z+h),r*.245,'milk',8)
        g.box((x+r*.4,y,z+h),(r*2,r*.64,.012),'milk',.003)
def hairdryer(g):
    # Diffuser, wall shoe and hanging cable.
    g.box((.236,.29,1.763),(.083,.13,.16),'slate',.014)
    g.rod((.29,.22,1.795),(.29,.405,1.795),.055,'washgrey',16)
    g.rod((.29,.205,1.795),(.29,.22,1.795),.048,'nickel',16)
    g.rod((.29,.327,1.79),(.293,.347,1.574),.023,'nickel')
    g.tube([(.293,.347,1.58),(.301,.368,1.36),(.285,.436,1.09),
            (.264,.338,1.01),(.237,.326,1.175),(.218,.384,1.304)],.004,'seal')
    g.box((.214,.436,1.297),(.021,.218,.111),'frame',.008)
    for j in range(4):
        g.box((.228,.355+.051*j,1.301),(.013,.049,.091),'milk',.003)
        g.box((.237,.355+.051*j,1.317),(.004,.019,.017),'grey')
        g.box((.237,.355+.051*j,1.287),(.004,.011,.003),'led')
def bathroom(g,detail):
    if not detail:
        for y1,y2 in [(.065,.565),(1.47,2.44)]:
            between(g,(.106,y1,0),(.197,y2,3.06),'wall',solid=(0,5))
        between(g,(.106,.565,2.205),(.197,1.47,3.06),'wall',solid=(0,5))
        for y in [.554,1.486]:
            g.box((.15,y,1.111),(.12,.049,2.222),'milk',.005)
        g.box((.15,1.02,2.21),(.126,.963,.067),'milk',.004)
        g.box((.157,1.965,1.11),(.062,.917,2.17),'warm',.007)
        g.rod((.101,1.552,1.07),(.101,1.677,1.07),.011,'chrome')
        g.box(((A+.12)*.5,2.43,1.54),(A-.071,.098,3.08),'wall',solid=(0,5))
        g.box(((A+.12)*.5,1.248,.028),(A-.122,2.35,.054),'pave')
        g.box((A-.01,1.232,1.529),(.042,2.3,3.055),'oak')
        g.box((.962,1.557,2.593),(1.531,1.754,.14),'white')
        g.box((.97,.374,2.593),(1.561,.656,.14),'white')
        for y in [.643,1.942]:g.rod((.94,y,2.49),(.94,y,2.54),.078,'light',17)
        with g.at((.95,.091,.018)):
            sink(g,1.485,.435)
        g.solid((.953,.307,.465),(1.485,.441,.93),0,1)
        g.box((.954,.121,1.621),(1.479,.065,1.062),'ink',.009)
        g.box((.964,.157,1.622),(.976,.012,1.015),'mirror',.003)
        for x in [.341,1.57]:
            for h in (1.107,1.446,1.787,2.124):g.box((x,.203,h),(.241,.178,.023),'ink')
            for dx in [-.119,.119]:g.box((x+dx,.202,1.616),(.019,.173,1.036),'ink')
        # Shower enclosure, fixed panel and a partly slid door.
        g.box((.954,1.57,2.12),(1.543,.043,.044),'chrome')
        for x in (.216,1.697):g.box((x,1.575,1.105),(.028,.051,2.045),'alloy')
        g.box((1.288,1.563,1.086),(.841,.012,1.99),'glass')
        g.box((1.21,1.6,1.086),(.841,.013,1.99),'glass')
        g.rod((.795,1.607,.08),(.795,1.607,2.095),.011,'chrome')
        g.rod((.87,1.511,1.15),(1.297,1.511,1.15),.015,'chrome')
        g.solid((1.255,1.582,1.089),(.928,.034,2.04),1,2)
        # Porcelain and seat facing the doorway.
        g.cushion((1.36,1.137,.243),(.45,.339,.411),'basin',.59)
        g.cushion((1.346,1.137,.396),(.58,.409,.15),'basin',.79)
        g.cushion((1.348,1.137,.47),(.433,.289,.018),'pale',.77)
        g.box((1.612,1.137,.615),(.155,.424,.631),'basin',.055)
        g.cushion((1.526,1.137,.69),(.06,.392,.47),'basin',.81,rot=(0,4,0))
        g.solid((1.371,1.138,.314),(.593,.418,.52),0,1)
        g.rod((.94,2.308,.778),(.94,2.308,2.14),.013,'chrome')
        g.rod((.812,2.309,.947),(1.065,2.309,.947),.025,'chrome')
        g.tube([(.94,2.308,2.109),(.94,2.308,2.192),(.94,2.23,2.229),(.94,1.993,2.229),(.94,1.983,2.167)],.011,'chrome')
        g.rod((.94,1.987,2.162),(.94,1.987,2.185),.119,'chrome',21)
    else:
        hairdryer(g)
        for x in [.33,1.585]:
            for j in range(6):
                bottle(g,(x-.052+.1*(j%2),.216,1.12+(j//2)*.339),.146+(j%3)*.021,['rose','teal','milk','leaf','black','lemon'][j])
        g.rod((.944,2.301,1.458),(1.132,2.171,1.746),.015,'chrome')
        g.cushion((1.13,2.17,1.745),(.097,.039,.116),'chrome',.89,rot=(-34,14,0))
        t=np.linspace(0.,math.pi,25)
        g.tube(np.stack([1.058+.091*np.cos(t),2.19+.091*np.sin(2*t),1.105-.637*np.sin(t)+.352*t/math.pi],axis=1),.008,'chrome',7)
        for z in [1.142,1.475]:
            g.box((1.545,2.23,z),(.293,.248,.02),'enamel',.009)
            bottle(g,(1.502,2.221,z+.018),.185,'mint')
            bottle(g,(1.61,2.239,z+.018),.169,'ink')
        for y in [.848,1.366]:g.rod((A-.28,y,1.797),(A-.034,y,1.797),.015,'chrome')
        for j in range(5):g.rod((A-.281+j*.051,.848,1.797),(A-.281+j*.051,1.366,1.797),.01,'chrome')
        g.rod((1.693,.212,1.593),(1.693,.604,1.593),.018,'chrome')
        for i in range(5):
            y=.243+i*.083
            g.tube([(1.701,y,1.604),(1.625,y,1.627),(1.626,y,1.673)],.007,'chrome')


def chair(g,x,style,detail):
    with g.at((x,-.886,0),(0,0,(-3,4,-6,7)[style])):
        if not detail:
            g.rod((0,0,.087),(0,0,.461),.035,'nickel')
            g.cushion((0,0,.476),(.498,.451,.098),'mesh',.51)
            g.cushion((0,-.225,.784),(.478,.073,.55),'silvercloth',.71,rot=(13,0,0))
            g.cushion((0,-.29,1.142),(.394,.085,.203),'silvercloth',.69,rot=(20,0,0))
            for s in [-1,1]:
                g.tube([(s*.191,-.17,.412),(s*.247,-.135,.454),(s*.257,-.121,.665),
                        (s*.253,-.097,.699),(s*.252,.109,.704)],.017,'frame')
                g.cushion((s*.245,.014,.713),(.066,.24,.029),'slate',.52)
                g.tube([(s*.142,-.115,.451),(s*.214,-.183,.507),(s*.241,-.223,.763),
                        (s*.207,-.279,.977),(s*.173,-.272,1.011),(0,-.276,1.029)],.019,'frame')
            g.tube([(0,0,.361),(0,-.215,.404),(0,-.304,.477),(0,-.268,.706),
                    (0,-.309,1.082),(0,-.325,1.149)],.025,'frame')
        else:
            for angle in range(0,360,72):
                with g.at(rotation=(0,0,angle)):
                    g.tube([(0,0,.147),(.07,0,.156),(.259,0,.109),(.291,0,.078)],.018,'chrome')
                    g.rod((.29,-.028,.047),(.29,.028,.047),.039,'seal',10)
                    g.rod((.29,-.03,.047),(.29,.03,.047),.014,'alloy',10)
            for i in range(12):
                h=.587+i*.036
                g.tube([(-.209,-.222-(h-.58)*.19,h),(-.079,-.252-(h-.58)*.19,h),
                        (.079,-.252-(h-.58)*.19,h),(.209,-.222-(h-.58)*.19,h)],.0047,'mesh',5)
            g.cushion((0,-.292,.682),(.334,.067,.176),'mesh',.54)
            for s in [-1,1]:
                g.rod((s*.113,-.256,.684),(s*.212,-.252,.784),.022,'enamel')

def desktop(g,w,h,style,detail):
    # Hand-authored night sky and abstract tiles. No real filenames, icons,
    # screen captures, names or personal photos from the recording.
    if not detail:
        u,t=np.meshgrid(np.linspace(0,1,23),np.linspace(0,1,14))
        g.grid(np.stack([(u-.5)*w,u*0,(t-.5)*h],axis=2),'pixel')
        colour=g.parts[-1][2][:,8:11]
        ridge=.38+.035*np.cos(12*u)+.17*(1-u)
        haze=np.exp(-((t-ridge)/.25)**2-.87*(u-.16)**2)
        glow=np.exp(-((t-ridge)/.083)**2-9*(u-.26)**2)
        col=np.stack([.13+.71*haze+.16*glow,.09+.23*t+.14*haze+.34*glow,.31+.46*t+.25*haze],axis=2)
        if style==3:col=col[:,:,[1,2,0]]*.74
        colour[:]=np.minimum(1,col.reshape(-1,3))
        return
    rng=random.Random(693+style)
    def stripe(u,v,a,b,y,mat):
        x,z=(u-.5)*w,(v-.5)*h
        g.quad((x-a,y,z-b),(x+a,y,z-b),(x+a,y,z+b),(x-a,y,z+b),mat)
    stripe(.5,.027,w*.499,h*.027,-.0006,'navy')
    for j in range(11):stripe(.27+j*.045,.028,.003,.002,-.0012,rng.choice(['blue','enamel','key','gold']))
    for i in range(14):
        for j in range(8):
            if i>2 and rng.random()>(.23 if style==1 else .036):continue
            u=.035+i*.071
            v=.936-j*.108
            stripe(u,v,.0046,.0046,-.001,rng.choice(['ruby','mint','gold','key','stripe','teal','milk','peach']))
            stripe(u,v-.036,.0065,.00084,-.001,'frame')

def laptop(g,x,detail,style):
    with g.at((x,-.375,.787),(0,0,-14 if style==1 else 9)):
        if not detail:
            g.box((0,.018,.029),(.367,.242,.018),'nickel',.006,rot=(-5,0,0))
            g.box((0,-.098,.041),(.337,.012,.01),'slate',.003)
            g.box((0,.142,.036),(.278,.018,.026),'ink',.005)
            for k in [-1,1]:
                g.box((k*.135,-.055,.012),(.034,.167,.029),'slate')
                g.box((k*.132,-.109,.038),(.058,.004,.004),'key')
        with g.at((0,.153,.143),(-17,0,0)):
            if not detail:g.box((0,0,0),(.365,.014,.239),'ink',.004)
            with g.at((0,-.008,.004)):desktop(g,.348,.209,style,detail)
        if detail:
            with g.at((0,.018,.039),(-5,0,0)):
                g.box((0,-.064,0),(.111,.061,.002),'grey')
                rp.keyboard(g,(0,-.008,.00027),True)
                g.box((.146,-.066,.002),(.025,.022,.003),'blue')
                rp.decal(g,(.146,-.066,.00372),(.021,.018),X,Y,'04',rp.paper,'#236BA8')
                for n in (-1,1):
                    g.box((0,-.064+.03*n,.001),(.112,.001,.001),'rim')
                    g.box((.055*n,-.064,.001),(.001,.061,.001),'rim')

def study(g,style,x,s,detail):
    rng=random.Random(132+style)
    if not detail:
        # A continuous curved laminate and a radiused, unbroken leading edge.
        u=np.linspace(-.779,.779,35)
        front=-.624-.105*(u/.755)**2
        upper=np.stack([x+u,front,u*0+.785],axis=-1)
        lower=upper-.05*Z
        back=upper.copy();back[:,1]=0
        for dz in [0.,.05]:
            surface=np.stack([upper,back])-dz*Z
            g.grid(surface,'maple',flip=dz>0,uv=surface[:,:,[1,0]])
        angle=np.linspace(-math.pi/2,math.pi/2,9)
        band=np.array([upper-.025*Z+.025*(math.sin(a)*Z-math.cos(a)*Y) for a in angle])
        g.grid(band,'maple')
        g.grid(np.stack([back-.05*Z,back]),'oak',flip=True)
        for j in [0,-1]:
            g.quad(lower[j],back[j]-.05*Z,back[j],upper[j],'maple',flip=not j)
            f=np.array([[0,k,k+1] for k in range(1,len(angle)-1)])
            g.surfaces(band[:,j],f[:,::-1] if j else f,'maple')
        g.box((x,-.031,1.333),(1.559,.042,1.21),'oak')
        for j in range(3):
            g.box((x,-.152,1.204+.339*j),(1.553,.304,.025),'maple',.004)
        for j in range(4):
            g.box((x-.765+j*.51,-.15,1.524),(.023,.299,.67),'maple')
        if style==1:
            # One cupboard ajar. The contents are anonymous, as on the beds.
            with g.at((x-.75,-.307,1.696),(0,0,-57)):
                g.box((.239,0,0),(.478,.023,.294),'milk',.006)
                g.rod((.428,-.025,-.08),(.428,-.025,.029),.006,'nickel')
                for h in [-.085,.085]:g.box((.014,.019,h),(.034,.019,.04),'chrome')
            for i,k in enumerate(['wash','linen','rose']):
                g.cushion((x-.52,-.169,1.583+.059*i),(.332,.214,.074),k,.37,n=12,wave=.003)
        else:
            g.box((x-.511*s,-.306,1.696),(.486,.029,.295),'milk',.006)
            g.rod((x-.389*s,-.337,1.588),(x-.389*s,-.337,1.733),.006,'nickel')
        g.box((x,-.166,1.178),(.771,.044,.016),'light')
        g.box((x,-.075,.876),(.337,.035,.094),'white',.004)
        if style==0:
            g.box((x+.273,-.304,.815),(.379,.262,.027),'slate',.006,rot=(0,0,9))
            g.box((x+.273,-.304,.831),(.099,.009,.003),'alloy',rot=(0,0,9))
        elif style!=2:laptop(g,x+.33,False,style)
        else:
            g.box((x+.15,-.218,1.001),(.471,.048,.29),'black',.009)
            with g.at((x+.15,-.244,1.01)):desktop(g,.451,.244,style,False)
            g.box((x+.15,-.211,.865),(.036,.047,.163),'nickel')
        for j in range(9):
            h=rng.uniform(.19,.279)
            with g.at((x+s*(.314+j*.044),-.168,1.219+h*.5)):
                g.box((0,0,0),(.041,.194,h),rng.choice(['teal','milk','gold','rose','sapphire','ink','navy','ochre','mint','leaf']))
                g.box((0,-.099,h*.244),(.031,.003,.013),'white')
        g.box((x,-.206,1.682),(.398,.191,.202),'fabric',.014)
        g.box((x,-.306,1.692),(.122,.009,.042),'milk')
        g.box((x,-.313,1.692),(.06,.009,.011),'slate')
        g.box((x,-.4865,.789),(.669,.28,.008),'mat')
        g.box((x-.14,-.525,.804),(.336,.137,.021),'enamel',.004)
        g.cushion((x+.153,-.536,.816),(.062,.113,.037),'milk',.65,n=12)
        bottle(g,(x-.543,-.42,.78),.24,'teal' if style%2 else 'ink',False)
    else:
        rp.shelf(g,x,s)
        if style in (1,3):laptop(g,x+.33,True,style)
        if style==2:
            with g.at((x+.15,-.244,1.01)):desktop(g,.451,.244,style,True)
        if style==1:
            with g.at((x+.493,-.586,.791),(0,0,-9)):
                g.box((0,0,0),(.076,.142,.012),'seal',.005)
                for j in range(4):
                    for i in range(3):
                        g.box((-.022+i*.022,-.049+.021*j,.008),(.017,.015,.005),'slate' if i<2 else 'peach')
                        rp.decal(g,(-.022+i*.022,-.049+.021*j,.01073),(.011,.012),X,Y,str((j*3+i+1)%10),rp.paper,rp.black if i<2 else '#EA8969')
                g.box((0,.043,.006),(.067,.034,.002),'mesh')
                rp.decal(g,(0,.043,.00736),(.058,.023),X,Y,'2026',rp.black,'#B0C6AA')
            g.cushion((x+.598,-.596,.8055),(.061,.048,.041),'enamel',.6,n=12)
            g.box((x+.598,-.617,.8075),(.028,.001,.002),'grey')
            # Keep the wireless mouse clear of the stand.
            for i,k in enumerate(['milk','teal','linen','warm']):
                g.box((x-.47,-.146,1.23+i*.025),(.343,.201,.024),k,rot=(0,0,rng.uniform(-7,7)))
            g.rod((x-.395,-.156,1.329),(x-.395,-.156,1.405),.046,'navy',13)
            g.rod((x-.395,-.156,1.405),(x-.395,-.156,1.425),.035,'alloy',13)
        rp.keyboard(g,(x-.14,-.574,.81463))
        for i in range(3):
            g.box((x-.094+.097*i,-.095,.885),(.067,.012,.069),'frame')
            for a in [-1,1]:g.box((x-.094+.097*i+.012*a,-.103,.89),(.005,.004,.013),'ink')
        # Strain relief on the wall charger, with its lead running behind the screen.
        g.tube([(x+.003,-.148,.876),(x+.007,-.155,.868),(x+.015,-.159,.847),
                (x+.025,-.161,.821),(x+.047,-.162,.802),(x+.069,-.16,.792),
                (x+.10,-.153,.788),(x+.147,-.147,.788),(x+.194,-.149,.788),
                (x+.228,-.157,.792),(x+.246,-.18,.802),(x+.261,-.217,.805),
                (x+.274,-.253,.812),(x+.277,-.288,.814)],.003,'white',8)
        g.rod((x-.112,-.158,1.221),(x-.112,-.158,1.316),.041,'basin',14)
        g.ring((x-.149,-.161,1.27),Y,.026,.005,'basin',14)
        g.rod((x-.112,-.158,1.315),(x-.112,-.158,1.318),.034,'coffee',14)
        for j in range(7):
            h=.156+rng.random()*.084
            g.rod((x+.096+j*.011,-.148,1.233),(x+.091+j*.013,-.16+rng.uniform(-.03,.03),1.23+h),.004,rng.choice(['frame','ink','blue','teal']),6)
        g.rod((x+.125,-.149,1.225),(x+.125,-.149,1.343),.054,'quartz')
        for j in range(4):g.box((x-s*.391,-.182,1.239+.034*j),(.241,.191,.03),['rose','aqua','white','denim'][j],rot=(0,0,j*4))

def loft(g,sign,index,detail):
    style=(0 if sign<0 else 2)+index
    s=(1 if index else -1)*(-sign)
    y=3.528+index*2.125
    with g.at((A*sign,y,0),(0,0,-90*sign),'loft'+str(style)):
        if not detail:
            for z in [.11,1.84]:
                g.box((0,-.067,z),(2.079,.082,.067),'frame')
            g.box((0,-.492,1.903),(2.108,.979,.065),'oak',.011)
            for u in [-1,1]:
                for z in [-.927,-.075]:
                    g.rod((u*1.022,z,.02),(u*1.022,z,2.21),.027,'frame',12)
                g.tube([(u*1.02,-.929,1.8),(u*1.02,-.929,2.182),(u*1.02,-.901,2.256),
                        (u*1.02,-.856,2.289),(u*1.02,-.065,2.289),(u*1.02,-.063,2.135)],.026,'frame')
                g.box((u*1.019,-.48,2.105),(.038,.862,.325),'maple',.014)
            # Integrated wardrobe on the outer end; the two central ladders meet.
            g.box((s*.785,-.334,.933),(.473,.655,1.855),'oak',.01)
            g.box((s*.79,-.684,.96),(.462,.043,1.802),'white',.009)
            g.box((s*.78,-.707,.113),(.45,.019,.046),'maple')
            g.rod((s*.622,-.733,.891),(s*.622,-.733,1.089),.009,'alloy')
            g.box((-s*.984,-.41,.941),(.044,.757,1.839),'maple',.007)
            g.solid((0,-.487,1.932),(2.077,.954,.185),0,3)
            g.solid((s*.764,-.333,.922),(.521,.682,1.84),0,3)
            g.solid((-.205*s,-.336,.378),(1.56,.67,.751),0,3)
            # Pearl-coloured tubular frame with ash safety panel.
            for a in [-.966,-.908]:
                g.rod((-1.051,a,1.863),(1.051,a,1.863),.028,'frame')
            g.box((0,-.96,1.899),(2.071,.057,.078),'enamel',.022)
            g.box((.251*s,-.956,2.172),(1.48,.046,.391),'maple',.018)
            for z in (1.981,2.355):g.box((.251*s,-.959,z),(1.543,.067,.054),'frame',.017)
            for u in (-.493,.988):
                g.box((u*s,-.966,2.154),(.085,.084,.438),'frame',.026)
            g.box((s*.125,-.984,2.159),(.264,.041,.396),'frame',.021)
            g.box((s*.125,-1.007,2.186),(.119,.014,.119),'navy',.005,rot=(0,45,0))
            for a in [-1,1]:g.box((s*.125+.021*a,-1.016,2.186),(.021,.004,.088),'gold',rot=(0,21,0))
            g.cushion((0,-.487,1.988),(1.955,.863,.133),'linen',.32,n=20)
            g.cushion((.757*s,-.472,2.098),(.416,.736,.18),'pillow',.59,n=16,rot=(0,-7*s,-4*s))
            colors=['bed','flax','wash','quilt']
            g.cushion((-.173*s,-.476,2.115),(1.483,.853,.154),colors[style],.4,n=36,wave=.018)
            g.cushion((-.579*s,-.494,2.209),(.52,.733,.137),['denim','throw','midnight','rose'][style],.63,n=20,wave=.015)
            for u in [.583,.989]:
                g.tube([(-s*u,-1.181,.024),(-s*u,-.98,1.79),(-s*u,-.98,2.01),(-s*u,-.914,2.066),
                        (-s*u,-.823,2.073)],.024,'frame',9)
            for j in range(6):
                z=.235+.281*j
                g.box((-s*.784,-1.181+z*.111,z),(.415,.145,.044),'enamel',.009,rot=(0,0,0))
            g.solid((-s*.775,-1.046,.977),(.478,.273,1.941),0,4)
            g.solid((-.182*s,-.862,.547),(.459,.436,1.058),0,6)
        else:
            rp.bed_trim(g,s,style)
            for u in [-.912,-.574,-.189,.189,.574,.912]:
                g.box((u,-.461,1.857),(.029,.893,.038),'frame',.006)
                for z in [1.857,1.922]:g.rod((u,-.998,z),(u,-1.006,z),.009,'nickel',7)
            for j in range(6):
                z=.235+.281*j
                for l in [-1,1]:g.box((-s*.784,-1.181+z*.111+l*.026,z+.022),(.369,.008,.004),'grey')
                for side in [-1,1]:g.box((-s*.784+side*.144,-1.181+z*.111,z+.024),(.039,.029,.003),'mint')
            g.box((.695*s,-.98,2.063),(.312,.006,.007),'grain')
            for j in range(7):
                g.box((.695*s-.128+j*.04,-.98,2.03),(.016,.004,.009),'oak3')
        study(g,style,-.209*s,s,detail)
        chair(g,-.182*s,style,detail)


def drapes(g):
    for s in [-1,1]:
        t,z=np.meshgrid(np.linspace(0,1,46),np.linspace(.025,2.665,18))
        x=s*(.764+t*.49-.067*np.sin(z*3.1)-t**3*.015)
        y=L-.126+.047*np.sin(t*math.tau*5.+.47*z)+.011*np.sin(t*59-z*1.3)
        g.cloth(np.stack([x,y,z+.013*np.cos(t*26+s)],axis=2),'curtain')
        for u in np.linspace(.778,1.186,8):
            g.ring((s*u,L-.128,2.673),X,.029,.005,'frame',10)
    g.rod((-1.425,L-.116,2.722),(1.425,L-.116,2.722),.014,'oak2')
    for x in [-1.34,1.34]:g.rod((x,L-.11,2.722),(x,L+.017,2.722),.014,'oak2')
def washer(g):
    y=(L+D)/2
    g.box((-A+.052,y,1.19),(.082,D-L-.058,2.38),'washgrey',.012)
    for offset in [-.626,.604]:
        g.box((-A+.349,y+offset,1.19),(.685,.036,2.38),'washgrey',.009)
    g.box((-A+.34,y,2.383),(.675,1.252,.028),'oven',.006)
    for z in [.069,.944,1.583,2.374]:
        g.box((-A+.349,y+.305,z),(.685,.591,.03),'slate',.006)
    for q in (-.01,.30,.574):
        g.box((-A+.344,y+q,1.633),(.663,.022,1.506),'slate')
    g.box((-A+.333,y+.273,.452),(.619,.54,.831),'washgrey',.01)
    g.box((-A+.655,y+.273,.459),(.041,.538,.766),'oven',.014)
    g.box((-A+.676,y+.273,.709),(.029,.541,.018),'slate',.005)
    g.box((-A+.68,y+.462,.796),(.012,.078,.038),'enamel')
    for j in range(2):
        x=-A+.346;yy=y-.319;z=.037+.876*j
        g.box((x,yy,z+.441),(.637,.614,.869),'washgrey',.019)
        g.box((x+.305,yy,z+.709),(.046,.59,.148),'oven',.012)
        for dx,rad,k in [(.319,.263,'nickel'),(.341,.249,'seal'),(.35,.212,'rim'),(.356,.207,'black')]:
            g.rod((x+dx,yy,z+.385),(x+dx+.019,yy,z+.385),rad,k,36)
        g.ring((x+.358,yy,z+.385),X,.222,.009,'black',37)
        g.rod((x+.36,yy+.168,z+.777),(x+.369,yy+.168,z+.777),.029,'alloy',16)
        g.box((x+.37,yy-.219,z+.617),(.003,.071,.086),'milk')
        g.box((x+.373,yy-.219,z+.647),(.002,.071,.017),'aqua')
        for t in range(4):
            g.box((x+.374,yy-.219,z+.593+t*.011),(.002,.054,.003),'slate')
        g.box((x+.36,yy-.151,z+.771),(.017,.121,.028),'black')
        g.box((x+.372,yy-.148,z+.777),(.009,.027,.009),'led')
        rp.washer_trim(g,x,yy,z)
    g.box((-A+.68,y-.287,2.08),(.058,.642,.527),'washgrey',.014)
    g.solid((-A+.329,y,1.205),(.707,D-L-.07,2.41),0,4)
    for k,col in enumerate(('rose','aqua','mint')):
        x=-A+.588-.046*k
        g.tube([(x,y+.12,1.13),(x,y+.105,1.152),(x,y+.069,1.122),
        (x,y+.112,1.075),(x,y+.03,.991),(x,y+.254,.991),(x,y+.11,1.083)],.0048,col,6)
    g.box((-A+.446,y+.467,1.62),(.326,.219,.037),'milk',.009,rot=(0,0,3))
    g.box((-A+.328,y+.426,.922),(.631,.315,.044),'washgrey',.007)
    for j in range(3):
        g.rod((-A+.169,y+.104+.134*j,1.331),(-A+.226,y+.104+.134*j,1.331),.019,'chrome')
    g.tube([(-A+.216,y+.104,1.337),(-A+.269,y+.10,1.12),(-A+.449,y+.109,1.01),
            (-A+.437,y+.231,1.125),(-A+.237,y+.23,1.338)],.008,'rose')
def washing(g):
    # Laundry hangs above clear head height. The folds have real depth.
    for y in [L+.309,L+.861]:
        g.rod((-1.41,y,2.674),(1.41,y,2.674),.014,'alloy')
        for x in [-.816,.816]:g.rod((x,y,2.67),(x,y,3.11),.005,'alloy',6)
    for i,x in enumerate([-.703,-.539,-.277,.534,.708]):
        y=L+(.309 if i<3 else .861)
        width=.19 if i!=1 else .156;h=.469+(.09 if i%2 else 0)
        g.tube([(x,y+.025,2.633),(x,y+.023,2.69),(x,y-.017,2.7),(x,y-.035,2.67),
                (x,y,2.588),(x,y-width,2.506),(x,y+width,2.506),(x,y,2.588)],.006,'frame',6)
        v,u=np.meshgrid(np.linspace(-1,1,14),np.linspace(0,1,11))
        vv=v
        def towel(a):
            v=vv[:len(a)]
            return np.stack([x+.028*np.sin(7*v+3*a)+a*.043,y+width*v*(1.-.115*a),2.556-.046*abs(v)-h*a+.008*np.cos(9*v)],axis=2)
        g.cloth(towel(u),['midnight','bed','wash','rose','mint'][i])
        if i in [0,2]:
            for j in range(7):
                g.cloth(towel(u[:2]*.38+.031+j*.141)+[.002,0,0],'stripe')
    g.rod((1.014,D-.143,.02),(.935,D-.104,1.711),.012,'rose')
    for s in [-1,1]:
        g.tube([(.935,D-.104,1.711),(.935+.061*s,D-.104,1.764),(.935+.061*s,D-.104,1.882)],.009,'rose')
def loggia(g,detail):
    if detail:
        washing(g)
        for j in range(3):bottle(g,(A-.15,L+.211+j*.113,1.46),.187,['blue','rose','leaf'][j])
        return
    drapes(g)
    for m in range(6):
        for i in range(3):
            g.box((A*((m+.5)/3-1.),L+(i+.5)*(D-L)/3,.014),(A/3-.005,(D-L)/3-.005,.028),'pave')
    for s in [-1,1]:
        between(g,(1.09 if s>0 else -A,L-.027,0),(A if s>0 else -1.09,L+.062,3.12),'white',solid=(0,5))
        g.box((s*1.106,L,1.218),(.043,.112,2.439),'ink')
    g.box((0,L,2.782),(2.218,.113,.668),'soffit',solid=(0,5))
    for z in [.038,2.427]:g.box((0,L,z),(2.22,.119,.041),'ink')
    for x in [-1.072,-.012]:
        g.box((x,L,1.23),(.056,.079,2.366),'ink')
    g.box((-.551,L,1.237),(1.006,.018,2.341),'glass',solid=(1,2))
    g.box((-.551,L-.015,1.072),(1.003,.005,.061),'pale')
    for x in [-.667,-.624,-.581,-.538,-.495]:g.box((x,L-.019,1.071),(.022,.004,.021),'blue')
    # A short sleeve turns each existing window into a recessed opening.
    between(g,(-A,D-.164,0),(A,D-.021,SILL),'white',solid=(0,1))
    between(g,(-A,D-.164,HEAD),(A,D-.021,3.14),'wall',solid=(0,5))
    for a,b in [(-A,MID-B),(MID+B,A)]:
        between(g,(a,D-.161,SILL),(b,D-.011,HEAD),'milk',solid=(0,1))
    start=len(g.parts)
    g.box((MID,D+.195,SILL-.017),(B*2,.721,.047),'clay',.008)
    g.box((MID,D+.186,HEAD+.027),(B*2,.712,.056),'white')
    for s in [-1,1]:
        x=MID+s*(B+.013)
        g.box((x,D+.203,1.893),(.037,.713,1.558),'clay')
        for j in range(19):
            g.box((x-s*.019,D+.204,1.169+j*.078),(.005,.69,.005),'warm')
    g.sleeve=g.parts[start:];del g.parts[start:]
    # Condense the outer sleeve on non-projecting bays in the module placement.
    washer(g)
    cy=(D+L)/2
    with g.at((A-.019,cy,.022),(0,0,90)):
        sink(g,1.134,.538)
        g.box((0,.103,1.699),(1.08,.216,.863),'oak')
        g.box((0,.22,1.715),(1.051,.041,.822),'oak3')
        for j in range(4):
            x=(-.259 if j%2==0 else .259)
            z=1.496+(j//2)*.408
            g.box((x,.209,z),(.516,.164,.394),'maple',.003)
            if j%2:
                g.box((x,.297,z),(.513,.022,.398),'milk',.004)
                with g.at((x+.204,.311,z+.144),(0,0,180)):glyph(g,4-j//2*2,0,0,0,.013)
        for z in [1.193,1.297,1.708,2.112]:
            g.box((0,.149,z),(1.076,.331,.032),'oak')
    g.solid((A-.29,cy,.51),(.591,1.152,1.02),0,1)
    g.solid((A-.17,cy,1.67),(.343,1.13,.963),0,3)
    g.box((0,L-.081,2.949),(.972,.233,.281),'frame',.031)
    g.box((0,L-.201,2.862),(.833,.018,.045),'slate',.005)
    for j in range(3):g.box((0,L-.217,2.851+j*.012),(.827,.014,.003),'enamel')
    g.box((.343,L-.201,2.958),(.082,.007,.028),'led')
    g.tube([(.42,L-.13,2.955),(.56,L-.137,2.945),(.626,L-.071,2.851),(1.624,L-.071,2.851)],.022,'warm',8)


def smart_door():
    g=Geo('Lock')
    half=PASS*.5
    # Origin at the left hinge, swing into the room.
    g.box((half,0,1.10),(PASS-.011,.056,2.177),'maple',.007)
    for y in [-.029,.029]:
        for x in [.077,.123]:
            g.box((x,y,1.097),(.004,.003,2.162),'oak3')
        g.box((PASS-.102,y,1.137),(.094,.059,.446),'seal',.017)
        g.box((PASS-.102,y*2.025,1.192),(.082,.012,.29),'black',.004)
        g.rod((PASS-.102,y,1.061),(PASS-.102,y*3.43,1.061),.025,'oven')
        g.box((PASS-.171,y*3.54,1.061),(.174,.037,.03),'rim',.011)
        if y<0:
            g.rod((PASS-.102,y*2.31,1.291),(PASS-.102,y*2.4,1.291),.017,'washgrey',15)
            for j in range(3):
                for i in range(3):
                    rp.decal(g,(PASS-.124+.022*i,-.070,1.236-.026*j),(.012,.016),X,Z,str(1+i+j*3),rp.lamp,rp.black,lit=True)
            rp.decal(g,(PASS-.102,-.070,1.159),(.012,.016),X,Z,'0',rp.lamp,rp.black,lit=True)
            g.ring((PASS-.102,-.07,1.291),Y,.016,.0015,'nickel',24)
            for i in [-1,1]:g.rod((PASS-.102+.034*i,-.043,1.013),(PASS-.102+.034*i,-.061,1.013),.003,'nickel',8)
            g.box((PASS-.102,-.068,1.137),(.033,.003,.006),'led')
    for z in [.294,1.087,1.95]:
        g.rod((.008,0,z-.045),(.008,0,z+.045),.013,'nickel')
    return g
def suite(g,detail):
    if not detail:
        g.frame='floor'
        # Wood strips run the length of the room. The joints are geometry.
        g.box((0,L*.5,.002),(2*A,L,.015),'oak3')
        rng=random.Random(148)
        for i in range(23):
            w=A*2/23
            y=.05
            while y<L-.003:
                dy=min(rng.uniform(.69,1.61),L-y)
                g.box((-A+w*(i+.5),y+dy*.5,.014),(w-.0016,dy-.002,.012),rng.choice(['plank','plank2','plank3']),shade=rng.uniform(.92,1.07))
                y+=dy
        g.frame='shell'
        for a,b in [(-WIDTH,DOOR-PASS/2),(DOOR+PASS/2,WIDTH)]:
            between(g,(a,-.06,.002),(b,.066,3.088),'white',solid=(0,5))
        between(g,(DOOR-PASS/2,-.06,2.208),(DOOR+PASS/2,.066,3.088),'wall',solid=(0,5))
        g.box((DOOR,0,2.234),(PASS+.118,.184,.07),'trim',.003)
        for sign in [-1,1]:
            g.box((DOOR+sign*(PASS*.5+.031),0,1.109),(.066,.184,2.227),'trim',.004)
            g.box((sign*(A+.029),D/2,1.574),(.058,D,3.15),'wall',solid=(0,5))
            g.box((sign*(A-.009),D/2,.076),(.029,D,.115),'oak3')
        g.frame='ceiling'
        g.box((0,D/2,3.099),(2*A,D,.071),'soffit')
        g.frame='shell'
        g.box((DOOR,-.099,2.248),(.169,.019,.065),'enamel',.003)
        g.box((DOOR,-.11,2.248),(.038,.007,.033),'sapphire',rot=(0,45,0))
        g.frame='ceiling'
        for y in [1.47,4.48]:
            x=DOOR if y<2 else 0
            g.box((x,y,3.025),(.182,1.123,.087),'enamel',.008)
            g.box((x,y,2.977),(.157,1.085,.014),'light')
        g.frame='shell'
        # The corridor face has the reference's alternating blue and white diagonals.
        for a,b in [(-WIDTH,DOOR-PASS/2-.061),(DOOR+PASS/2+.061,WIDTH)]:
            g.quad((a,-.063,.132),(b,-.063,.132),(b,-.063,2.944),(a,-.063,2.944),'blue')
            g.box(((a+b)/2,-.069,.079),(b-a,.026,.142),'border')
        g.box((DOOR,-.064,2.618),(PASS+.132,.013,.776),'blue')
        g.quad((.207,-.076,.154),(WIDTH,-.076,.154),(WIDTH,-.076,1.921),(.207,-.076,.164),'white')
        g.box((.094,.419,1.334),(.018,.169,.119),'frame',.006)
        for j in range(2):g.box((.079,.383+j*.068,1.332),(.009,.06,.096),'milk')
        with g.at(tag='entry'):bank(g)
    else:
        g.frame='ceiling'
        # A canopy cable, ceiling detector and safety marking.
        for y in [3.2,5.85]:
            g.rod((0,y,2.971),(0,y,3.095),.041,'frame')
            g.rod((0,y,2.959),(0,y,2.971),.028,'slate')
        g.box((-.33,2.94,2.885),(.007,.007,.44),'warm')
    with g.at(tag='ensuite'):bathroom(g,detail)
    with g.at(tag='loggia'):loggia(g,detail)
    for s in [-1,1]:
        for i in [0,1]:loft(g,s,i,detail)
def roomset():
    r=Geo('Suite');fine=Geo('Personal')
    suite(r,False);suite(fine,True)
    reveal=Geo("Reveal");reveal.parts=r.sleeve
    for _,_,v,_ in reveal.parts:v[:,1]-=D
    mirror=Geo("Mirror")
    mirror.parts=[p for p in r.parts if p[1]=='mirror']
    r.parts=[p for p in r.parts if p[1]!='mirror']
    return r,fine,smart_door(),reveal,mirror
if __name__=='__main__':
    for g in roomset():g.save()
    texture()
    save_manifest()
