"""Winter waters. Dimensions are in campus metres and Z is up.
Procedural lantern sculptures, snow-dressed belvederes and walks along the water.
"""
from sculpt import *
from evergreen import garland, lantern, wreath
from trim import snowline, icicles
from lakeprops import CANAL, LAKE, SALIX

finish('y_opal','7ACDFD',.17,.29,1,39.)
finish('y_glacier','276994',.33,.41,0,12.)
finish('y_amber','FFAC35',.22,.31,1,40.)
finish('y_alabaster','FFF0B3',.24,.21,1,97.)
WARM=('butter','light','honey')
COLD=('iceglow','pearls','iceglow','light')

def pier(g):
    # A floating plinth with bands of lights set into the ice edge.
    def rim(a,r,z):
        return (8.65*r*cos(a),3.51*r*sin(a),z)
    for mat,section in [('glacier',[(.96,-.12),(1,.31),(.971,.51)]),
                        ('snowcap',[(.971,.5),(.99,.57),(.98,.71)]),
                        ('powder',[(.98,.71),(.93,.772),(.001,.772)])]:
        g.grid([[rim(a,r,z) for a in np.linspace(0,tau,81)] for r,z in section],mat)
    for z in (.136,.444):
        g.tube([rim(a,.995,z) for a in np.linspace(0,tau,81)],.041,'pearls',7)
    for a in np.arange(0,tau-.01,tau/72):
        g.orb(rim(a,1,.286),(.048,.046,.123),'iceglow',4)
    for a in np.arange(0,tau-.01,tau/27):
        b=np.linspace(a,a+.185,9)
        g.tube([rim(v,1.002,.59) for v in b], [u(.058,.154) for v in b],'powder',6)
        g.tube([rim(a,1.006,.613),rim(a,1.006,u(.13,.4))],[.078,.003],'frost',5)
    # A few discontinuous concentric glints on the lake at water level.
    for i in range(53):
        a=i*2.399
        d=1.047+.163*sin(4.75*i)**2
        p=[rim(t,d,.029+.007*sin(t*69)) for t in np.linspace(a,a+u(.03,.143),7)]
        g.tube(p,[.001,.013,.016,.017,.016,.013,.001],
               'opal' if i%4 else 'stripe',4,False)
    for side in (-1,1):
        for j in range(26):
            c=loc3(rim(u(.36,pi-.36)*side,u(.71,.945),.691))
            g.orb(c,(u(.32,.69),.27,u(.132,.389)),'snow',8)
            if j%3==1:
                for a in (-.3,.05,.34):
                    b=c+Z*u(.46,1.079)+X*a
                    g.tube([c,b-.204*Z,b],[.126,.125,.002],'opal',5)
                    g.orb(b,.044,'iceglow',5)

def moon():
    g=Mesh('LakeLune')
    pier(g)
    with g.at((-2.59,.69,5.26),(0,0,0)):
        # Two circular arcs with common tips. Each side of the crescent gets
        # its own set of champlevé gold ribs and a field of small inlaid stars.
        r=4.69
        tip=.462
        dx=1.95
        half=acos(tip)
        inner=atan2(r*sin(half),r*tip-dx)
        ri=r*sin(half)/sin(inner)
        def p(t,s=0,y=0):
            a=half+(tau-2*half)*t
            b=inner+(tau-2*inner)*t
            return loc3(((1-s)*r*cos(a)+s*(dx+ri*cos(b)),y,
                         (1-s)*r*sin(a)+s*ri*sin(b)))
        tt=np.linspace(0,1,75)
        for sign in (-1,1):
            g.grid([[p(t,w,y*sign) for t in tt] for w,y in
                    [(0,0),(.02,.238),(.11,.361),(.89,.361),(.98,.238),(1,0)]],
                   'amber',flip=sign>0)
            for w in (.075,.925):
                path=[p(t,w,.374*sign) for t in tt]
                g.tube(path,.068,'stargold',7)
                bulbs(g,[x+Y*sign*.06 for x in path],.191,.052,colors=WARM)
            for i in range(22):
                a=i/22
                b=(i+1)/22
                t=.5*(a+b)
                r0=sin(t*pi)
                c=p(t,.5,.398*sign)
                star(g,c,.087+.213*r0)
                g.tube([p(s,.15+.7*abs(2*(s-t)*22),.377*sign)
                        for s in (a,t,b)],.026,'pearls',5)
                g.tube([p(s,.85-.7*abs(2*(s-t)*22),.377*sign)
                        for s in (a,t,b)],.026,'pearls',5)
                if r0>.42:
                    for w in (.232,.768):g.orb(p(t,w,.417*sign),.087,'rubygem',6)
            for t in (0,1):g.rod(p(t),p(t,.5,.377*sign),.064,'stargold',7)
        for t in (0,1):
            g.orb(p(t),.107,'light',8)
        for t,h,size in [(0,1.97,.82),(.069,1.33,.39),(.159,.741,.293)]:
            a=p(t,.48)
            b=a-Z*h
            bulbs(g,[a,b],.218,.043,.016,WARM)
            star(g,b-Z*(size*.96),size)
        # A pendant snowflake is suspended just inside the hollow of the arc.
        a=p(.111,1)
        b=a-Z*2.19
        bulbs(g,[a,b],.218,.037,.013,WARM)
        flake(g,b-Z*.738,.747,k='pearls')
        g.rod(b-Z*1.461,b-Z*1.987,.012,'brass',5)
        g.orb(b-Z*1.984,(.094,.109,.221),'iceglow',5)
    # A constellation cradled by a slender brass bow rises behind the stag.
    arc=curve([(6.593,1.184,.712),(7.191,1.173,3.621),(6.748,1.084,6.136),
               (5.141,.851,8.107),(2.774,.718,9.138),(-.427,.69,9.418)],71)
    g.tube(arc,.028,'gilt',6)
    bulbs(g,arc,.292,.038,colors=WARM,n=4)
    for j,h,r in ((65,1.173,.271),(48,.441,.493),(34,.613,.293),
                  (21,.656,.429),(39,2.204,.198),(55,.26,.169)):
        p=arc[j]
        c=p-Z*(h+r)
        g.rod(p,c,.012,'champagne',5)
        star(g,c,r,7)
    g.write()

def deer(adult):
    """Elliptic body sections with luminous wire seams and branching antlers."""
    g=Mesh('LakeStag' if adult else 'LakeFawn')
    def loft(rows):
        tt=np.linspace(0,tau,17)
        def point(x,y,z,wy,h,t):
            return loc3((x,y+wy*sin(t),z+h*cos(t)))
        grid=np.array([[point(*row,t) for t in tt] for row in rows])
        g.grid(grid,'opal',flip=True)
        for row in grid[1:-1]:
            g.tube(row,.013,'pearls',5,False)
        for k in range(0,16,2):
            wire=grid[:,k]
            g.tube(wire,.015,'frost',5)
            bulbs(g,wire,.145,.027,colors=COLD,n=4)
    loft([(-1.42,0,1.93,.064,.16),(-1.32,0,1.94,.288,.409),
          (-1.14,0,1.91,.397,.53),(-.88,0,1.89,.412,.55),(-.53,0,1.937,.359,.448),
          (-.16,0,1.89,.382,.477),(.23,0,1.85,.414,.527),(.48,0,1.82,.426,.602),
          (.72,0,1.862,.403,.639),(.96,0,1.946,.29,.503),(1.056,0,2,.091,.289)])
    g.tube([(-1.266,0,2.196),(-1.527,0,2.017),(-1.593,0,1.814)],
           [.077,.141,.017],'pearls',8)
    # Neck leans forward into a narrow jaw, a black muzzle and turned-out ears.
    spine=[(.53,0,1.921),(.832,0,2.264),(1.035,0,2.605),(1.198,0,2.941),(1.256,0,3.155)]
    radii=[.48,.405,.31,.222,.186]
    g.tube(spine,radii,'opal',14)
    for a in np.linspace(0,tau,11)[:-1]:
        path=[loc3(v)+by(a)*r for v,r in zip(spine,radii)]
        bulbs(g,path,.145,.034,.014,COLD,n=4)
    with g.at((1.046,0,2.668),(0,23,0)):
        g.lathe((0,0,0),[(.283,-.12),(.335,-.098),(.335,.09),(.276,.11)],'crimson',15)
        for z in (-.092,.085):g.ring(Z*z,Z,.335,.019,'gilt',16)
        g.orb((.35,0,-.232),.146,'gilt',9)
        g.ring((.35,0,-.267),Z,.146,.016,'light',13)
    loft([(.97,0,3.185,.054,.081),(1.088,0,3.178,.187,.249),
          (1.263,0,3.139,.223,.26),(1.42,0,3.116,.212,.213),
          (1.55,0,3.064,.157,.175),(1.77,0,3.021,.121,.117),(1.806,0,3.015,.072,.052)])
    g.orb((1.784,0,3.094),(.093,.114,.078),'rubygem' if adult else 'boot',10)
    for d in (-1,1):
        g.orb((1.381,d*.211,3.182),(.057,.034,.063),'coal',8)
        g.orb((1.403,d*.242,3.205),.013,'light',6)
        e=loc3((1.11,d*.144,3.286))
        tip=e+loc3((-.276,d*.35,.262))
        g.tube([e,.5*(tip+e),tip],[.079,.122,.007],'opal',8)
        g.tube([e+X*.052,.5*(tip+e)+X*.102,tip],[.041,.066,.004],'pearls',6)
        # Staggered hind hocks and knees, tapering down to dark cloven hooves.
        def leg(coords,rad):
            q=[loc3((x,d*.241,z)) for x,z in coords]
            g.tube(q,rad,'opal',9)
            for phase in (-1,1):
                bulbs(g,[p+Y*r*d*.75+X*r*.6*phase for p,r in zip(q,rad)],
                      .143,.029,.011,COLD,n=4)
            foot=q[-1]
            g.orb(foot+X*.045-Z*.061,(.142,.087,.087),'brass',8,(0,12,0))
            g.ring(foot,Z,.076,.018,'light',9)
        dx=d*.261
        leg([(.687,1.837),(.653,1.472),(.716+dx*.51,.886),(.72+dx*.57,.774),
             (.784+dx,.258),(.794+dx,.146)],[.193,.134,.074,.078,.043,.071])
        leg([(-.977,1.952),(-.836,1.451),(-1.16-dx*.74,.923),(-1.21-dx*.78,.831),
             (-1.1-dx,.236),(-1.085-dx,.146)],[.267,.197,.08,.105,.046,.069])
        if adult:
            def tine(points,r):
                q=[loc3((x,d*y,z)) for x,y,z in points]
                g.tube(q,r,'stargold',8)
                bulbs(g,[p+Y*rr*d for p,rr in zip(q,r)],.119,.034,colors=WARM)
                g.orb(q[-1],.04,'light',6)
            tine([(1.26,.12,3.31),(1.22,.26,3.58),(.953,.404,3.842),
                  (.596,.61,4.082),(.388,.726,4.398),(.326,.72,4.646)],
                 [.078,.066,.071,.055,.037,.006])
            tine([(1.22,.26,3.57),(1.506,.329,3.739),(1.611,.361,3.928)],[.058,.033,.005])
            tine([(.962,.4,3.82),(.918,.492,4.15),(.971,.517,4.407)],[.047,.032,.005])
            tine([(.64,.593,4.048),(.296,.73,4.116),(.06,.756,4.294)],[.047,.029,.006])
            tine([(.476,.672,4.24),(.656,.74,4.547),(.636,.804,4.811)],[.044,.028,.005])
        else:
            for x in (-1.1,-.96,-.796,-.624,-.386):
                g.orb((x,d*.382,2.02+.083*sin(x*28)),.045,'pearls',5)
    g.write()


def boat():
    """Origami boat with two lit sails, a wind-blown pennant and glints."""
    g=Mesh('LakeWish')
    for side in (-1,1):
        arc=loc3([(-1.22,0,.621),(-.71,.416*side,.372),(-.16,.455*side,.451),
                  (.31,.419*side,.388),(.75,.281*side,.379),(1.26,0,.706)])
        foot=arc*(.72,.51,0)-.09*Z
        g.grid([foot,arc],'crimson',flip=side>0)
        g.grid([arc,foot],'claret',flip=side>0)
        g.tube(arc,.037,'pearls',6)
        bulbs(g,arc-.079*Z,.228,.041,.011,WARM,n=4)
        p=loc3([(-.106,0,.514),(side*(.891 if side<0 else 1.047),0,.6),
                (-.106,0,1.41 if side<0 else 1.786)])
        p[0,0]+=side*.082
        p[2,0]+=side*.043
        g.rod(p[0],(-.106,0,p[0,2]),.025,'gilt',5)
        g.rod(p[2],(-.106,0,p[2,2]),.025,'gilt',5)
        mid=p.mean(0)+Y*.237
        f=[[0,1,3],[1,2,3],[2,0,3]]
        g.surfaces([*p,mid],f+[q[::-1] for q in f],
                   'alabaster' if side>0 else 'stripe')
        g.tube([*p,p[0]],.022,'gilt',5)
        g.orb(mid+.006*Y,.05,'light',5)
        star(g,mid-.344*Y,.111)
    g.box((0,0,.144),(1.608,.479,.079),'gilt')
    g.rod((-.106,0,.12),(-.106,0,2.104),.031,'gilt',7)
    flag=[(-.106,0,2.089),(-.106,0,1.791),(-.588,.139,1.783),
          (-.763,0,1.912),(-.588,.139,2.03)]
    g.surfaces(flag,[[0,1,2],[0,2,4],[2,3,4],[0,2,1],[0,4,2],[2,4,3]],'apple')
    star(g,(-.106,0,2.134),.201)
    for j in range(10):
        a=tau*j/10
        p=np.linspace(a,a+u(.11,.36),6)
        q=[loc3((1.475*cos(t),.674*sin(t),.032)) for t in p]
        g.tube(q,[.003,.016,.019,.017,.013,.003],'opal' if j%3 else 'pearls',4,False)
    g.write()

def riverside():
    # Short repeating trim fitted to each of the existing railing sections.
    g=Mesh('LakeSwag')
    g.tube([(-1.021,0,.014),(-.71,0,.026),(-.36,0,.026),(.05,0,.037),(.62,0,.018),(1.021,0,.014)],
           [.081,.097,.089,.118,.088,.081],'powder',6,False)
    cord=loc3([(t,0,-.096-.264*(1-t*t)) for t in np.linspace(-1,1,9)])
    g.tube(cord,.089,'spruce',6,False)
    for d in (-1,1):
        bulbs(g,cord+Y*d*.097,.26,.039,colors=WARM,n=4)
        g.orbs([p+Y*d*.076+Z*.039 for p in cord[1::3]],.063,'apple',5)
    for j,p in enumerate(cord[1:-1]):
        g.orb(p+.046*Z,(.182,.088,.071),'holly' if j%2 else 'pine',4,(0,(-1)**j*23,0))
    g.orb((0,0,-.497),(.068,.058,.129),'honey',4)
    g.write()
    g=Mesh('LakeLamplight')
    lantern(g,(0,0,.064),.856)
    g.orb((0,0,.143),(.274,.261,.108),'powder',8)
    for i in range(7):
        g.orb(by(tau*i/7)*.198+Z*.095,(.126,.102,.085),'holly',5)
    bow(g,(0,-.148,.031),.284,k='silk',trim=False)
    g.write()
    g=Mesh('LakeWillow')
    # Snow strands run up each bough and open into a spray of warm pendants.
    rng=random.Random(531)
    for i in range(11):
        a=i*2.4
        top=rng.uniform(5.42,6.51)
        d=by(a)
        p=curve([Z*3.45,Z*(top-.51)+d*.858,
                 Z*top+d*1.674,Z*(top-.578)+d*2.231,
                 Z*(top-1.771)+d*2.588,Z*rng.uniform(1.33,3.12)+d*2.711],16)
        g.tube(p,.013,'twine',4,False)
        g.tube(p[3:10]+Z*.041,[.048,.08,.099,.132,.091,.074,.036],'snowcap',5)
        bulbs(g,p[4:],rng.uniform(.309,.409),.049,colors=WARM if i%3 else COLD,n=4)
        if i%3:
            g.orb(p[-1],(.082,.082,.201),'stargold',5)
        else:
            star(g,p[-1],.194,degrees(a)+90)
    g.write()

def bridges():
    g=Mesh('LakeParapet')
    snowline(g,(-7.164,0,1.314),(7.164,0,1.314),.192,37)
    garland(g,(-7.002,-.224,1.251),(7.002,-.224,1.251),.393,.129,6,0,False)
    for i in range(-3,4):
        x=2.334*i
        bow(g,(x,-.369,1.137),.371,k='velvet',trim=False)
        if abs(i)==3:lantern(g,(x,0,1.377),1.221)
        if abs(i)<=1:
            g.orb((x,0,1.491),.146,'gilt',8)
            g.orb((x,0,1.591),.081,'light',6)
        if i<3:star(g,(x+1.167,-.337,.503),.197)
    # Rosettes hang above the central opening. The underside stays clear.
    path=[(x,-.319,.116-.427*(x/6.715)**2) for x in np.linspace(-6.715,6.715,34)]
    bulbs(g,path,.211,.052,.023,WARM)
    g.write()
    # The spans are uniformly scaled to meet the pair of posts at each bridge.
    g=Mesh('LakeArc')
    for d in (-1,1):
        p=loc3((d*2.5,0,0))
        g.rod(p,p+Z*2.741,.078,'brass',8)
        g.lathe(p,[(.16,0),(.159,.221),(.107,.334),(.109,.396),(.075,.45)],'gilt',9)
        vine=[by(a)*.098+p+Z*(.088+a*.085) for a in np.linspace(0,9*pi,51)]
        g.tube(vine,.059,'pine',6)
        bulbs(g,vine,.209,.043,colors=WARM)
        bow(g,p+Z*1.824,.398)
        bow(g,p+Z*1.824,.398,180)
    # Slightly pointed ogee, gilded inner arch and an icicle fringe.
    for d in (-1,1):
        q=curve([(d*2.5,0,2.383),(d*2.35,0,3.213),(d*1.809,0,3.894),
                 (d*.668,0,4.34),(0,0,4.714)],29)
        g.tube(q,.16,'spruce',9)
        g.tube(q[6:]+Z*.123,.102,'powder',7)
        for j in (-1,1):
            bulbs(g,q+Y*j*.159,.181,.057,.019,WARM)
            g.orbs([c+Y*j*.146 for c in q[2::4]],.091,'lacquer',6)
        g.rod(q[0]*.908,q[0],.056,'gilt',6)
        g.tube(q*.908,.043,'stargold',6)
        for x in range(4):
            a=q[6+x*6]
            b=a*.908
            g.rod(a,b,.039,'gilt',6)
            g.orb((a+b)*.5,.091,'honey',5)
        for k,(j,l) in enumerate(((12,.413),(15,.73),(20,.439))):
            p=q[j]*.908
            bulbs(g,[p,p-Z*l],.151,.032,.013)
            star(g,p-Z*l,.163 if k!=1 else .221,0)
    wreath(g,(0,0,4.019),.639,0,0)
    star(g,(0,0,3.975),.441)
    g.write()

def dome():
    g=Mesh('LakeCupola')
    # Belvederes are octagons. Interpolate the tile courses along the
    # straight chords of the roof. The lower edge has an uneven snow lip.
    profile=loc3([(.01,19.938),(.944,19.771),(1.4,19.69),(1.845,19.578),
                  (2.276,19.436),(2.69,19.264),(3.084,19.064),(3.454,18.838),
                  (3.797,18.587),(4.113,18.313),(4.396,18.019),(4.647,17.706),
                  (4.862,17.377),(5.041,17.035),(5.181,16.681),(5.282,16.319),
                  (5.343,15.951),(5.363,15.581)])
    def pos(t,h,d=.117):
        f=t-floor(t)
        a=(floor(t)+.5)*pi/4
        q=(1-f)*by(a)+f*by(a+pi/4)
        r,z=[np.interp(h,np.arange(len(v)),v) for v in profile.T]
        return q*(r+d*h/17)+Z*(z+d)
    tt=np.linspace(0,8,257)
    lip=[9.947+.528*sin(t*8*pi)+.352*cos(t*13*pi)+.792*sin(t*2*pi) for t in tt]
    snow=[[pos(t,h*s,.179) for t,h in zip(tt,lip)] for s in np.linspace(0,1,14)]
    snow.append([pos(t,h+.13,.105) for t,h in zip(tt,lip)])
    snow.append([pos(t,h,-.068) for t,h in zip(tt,lip)])
    g.grid(snow,'powder',flip=True)
    g.tube(snow[-2],.114,'snowcap',7)
    # Soft overhanging clumps where snow gathers in the scalloped edge.
    for j in range(1,len(tt)-1):
        if lip[j]>lip[j-1] and lip[j]>lip[j+1]:
            p=snow[-2][j]
            g.orb(p,(.214,.214,.183),'powder',8)
    for i in range(8):
        q=[pos(i,h,.271 if h<13 else .154) for h in range(18)]
        g.tube(q,.051,'gilt',7)
        bulbs(g,q,.258,.072,colors=WARM)
        p=[pos(i+j,17,.133)+Z*.61*(2*j-1)**2 for j in np.linspace(0,1,17)]
        g.tube(p,.052,'gilt',6)
        bulbs(g,[v+by((i+1)*pi/4)*.058 for v in p],.188,.047,colors=WARM)
        star(g,p[8]+Z*.566,.455,(i+3)*45)
        for j in (4,12):
            a=p[j];b=a-Z*u(.529,.962)
            g.tube([a,b],.022,'gilt',5)
            g.orb(b,(.107,.106,.252),'pearls',5)
    g.lathe((0,0,19.962),[(.49,0),(.471,.151),(.292,.211),(.216,.535),(.11,.747)],'gilt',12)
    star(g,(0,0,21.531),1.326)
    star(g,(0,0,21.531),1.129,90)
    g.write()
    g=Mesh('LakeCupolaBay')
    snowline(g,(-2.24,-5.314,14.095),(2.24,-5.314,14.095),.206,12)
    icicles(g,-2.147,2.147,-5.495,13.973,.174,.872)
    snowline(g,(-2.157,-5.309,10.514),(2.157,-5.309,10.514),.133,11)
    garland(g,(-2.183,-5.416,10.316),(2.183,-5.416,10.316),.635,.186,1,1,False)
    bow(g,(0,-5.597,9.685),.582,k='silk')
    flake(g,(0,-5.411,11.972),.703)
    bulbs(g,[(0,-5.411,12.669),(0,-5.411,13.94)],.217,.044,.012)
    for z in (1.586,5.767):
        snowline(g,(-1.363,-5.076,z),(1.363,-5.076,z),.139,10)
        bulbs(g,[(-1.354,-5.2,z-.079),(1.354,-5.2,z-.079)],.201,.05,.021,WARM)
    g.write()


def lodge():
    dome()
    # Reuse a window bay instead of baking the same mouldings dozens of times.
    g=Mesh('LakeWindow')
    w=2.118
    snowline(g,(-w,-9.926,13.994),(w,-9.926,13.994),.198,12)
    icicles(g,-w,w,-10.087,13.872,.21,.724)
    snowline(g,(-1.653,-10.108,10.49),(1.653,-10.108,10.49),.139,9)
    garland(g,(-w,-10.271,10.396),(w,-10.271,10.396),.739,.173,1,0,False)
    bow(g,(-w,-10.43,10.244),.487,k='silk',trim=False)
    star(g,(0,-10.398,9.372),.293)
    for z in (1.481,5.768):
        snowline(g,(-1.209,-9.932,z),(1.209,-9.932,z),.115,9)
        bulbs(g,[(-1.216,-10.03,z-.111),(1.216,-10.03,z-.111)],.19,.043,.012,WARM)
    g.write()
    g=Mesh('LakeEntry')
    snowline(g,(-5.615,-12.499,4.884),(5.615,-12.499,4.884),.209,25)
    garland(g,(-5.457,-12.604,4.733),(5.457,-12.604,4.733),.612,.212,3)
    icicles(g,-5.466,5.466,-12.615,4.147,.169,.491)
    for d in (-1,1):
        # Red winter pennants suspended between the timber window bays.
        x=d*4.229
        snowline(g,(d*5.549,-12.483,4.861),(d*5.549,-9.916,4.861),.161,10)
        garland(g,(x,-12.097,2.82),(x,-12.097,4.182),.021,.153,1,1,False)
        lantern(g,(x,-12.404,.513),1.187)
        garland(g,(x,-10.064,13.211),(x,-10.064,10.484),.054,.168,1,1,False)
        for j in range(2):
            pos=d*(8.47+8.474*j)
            g.rod((pos-.878,-10.101,8.686),(pos+.878,-10.101,8.686),.048,'gilt',7)
            p=np.linspace(-.745,.745,15)
            q=np.linspace(0,1,20)
            def drape(t,v):
                return loc3((pos+v,-10.109-.206*sin(t*2.6)-.054*cos(v*14+t*2),
                             8.686-t*(3.767-abs(v)*.731)))
            g.grid([[drape(t,v) for v in p] for t in q],'crimson',flip=True)
            for sign in (-1,1):
                g.tube([drape(t,sign*.68)-Y*.026 for t in q],.028,'gilt',5)
            g.tube([drape(.931,v)-Y*.031 for v in p],.024,'gilt',5)
            flake(g,(pos,-10.418,7.214),.585,k='starheart')
            star(g,(pos,-10.425,6.182),.182)
    wreath(g,(0,-10.258,6.888),1.596,0,1)
    star(g,(0,-10.495,6.871),.88)
    g.write()
    g=Mesh('LakeRoof')
    snowline(g,(-28.31,0,18.403),(28.31,0,18.403),.328,72)
    for d in (-1,1):
        bulbs(g,[(-28.31,.783*d,18.38),(28.31,.783*d,18.38)],.344,.081,.027,WARM)
        for j in range(-3,4):
            x=j*8.47
            q=loc3([(x,d*.66,18.378),(x,d*9.799,14.112)])
            g.tube(q,.092,'snowcap',6)
            bulbs(g,q+Z*.083,.282,.061,.021,WARM)
        for side in (-1,1):
            a=(side*28.31,0,18.378)
            b=(side*34.944,d*9.857,14.121)
            snowline(g,a,b,.149,22)
            bulbs(g,[loc3(a)+Z*.127,loc3(b)+Z*.127],.237,.083,.022,WARM)
    for j in range(-3,4):
        x=j*8.47
        g.rod((x,0,18.37),(x,0,19.464),.084,'brass',6)
        star(g,(x,0,19.761 if j==0 else 19.342),1.365 if j==0 else .857)
    g.write()

def auditorium():
    # A forest concert on the north garden steps. Keep both aisles passable.
    g=Mesh('LakeTiers')
    for j in range(5):
        r=12.21+1.32*j
        z=.562+.449*j
        def arc(th,dr,h):
            return by(radians(90-th))*(r+dr)+Z*(z+h)
        for l,h in ((-39.3,-14.65),(-8.77,10.77),(16.64,41.33)):
            q=[arc(t,.068,.012) for t in np.linspace(l,h,16)]
            snowline(g,q[0],q[1],.076,3)
            g.tube(q,[u(.071,.099) for p in q],'powder',6)
            bulbs(g,[arc(t,-.052,-.112) for t in np.linspace(l,h,10)],
                  .311,.046,.017,WARM if j%2==0 else COLD,n=4)
            for th in (l+.77,h-.77):
                p=arc(th,.291,0)
                g.tube([p,p+Z*.261],.087,'cream',8)
                g.orb(p+Z*.321,(.047,.048,.109),'light',6)
    # A line of tall brass standards behind the highest terrace supports
    # scalloped strings of stars above the seats.
    pts=[]
    for i,th in enumerate((-38,-26,-13,1,15,28,40)):
        a=by(radians(90-th))*18.484+Z*2.295
        b=a+Z*(4.216+1.783*cos(th*.04))
        pts.append(b)
        g.rod(a,b,.083,'gilt',8)
        g.orb(b,.174,'pearls',8)
        star(g,b+Z*.651,.711,180-th)
        bow(g,b-Z*.249,.569,-th,'silk',False)
    for a,b in zip(pts,pts[1:]):
        q=curve([a,.5*(a+b)-Z*1.034,b],19)
        g.tube(q,.096,'spruce',6)
        bulbs(g,q-Y*.092,.186,.052,.014,WARM)
        for i in (4,9,14):
            p=q[i]
            x=p-Z*(.413 if i!=9 else .847)
            g.rod(p,x,.019,'gilt',5)
            if i==9:flake(g,x,.416)
            else:star(g,x,.228)
    g.write()

def world(x,y,yaw,dx,dy):
    p=by(radians(yaw))*dx+by(radians(yaw)+pi/2)*dy
    return x+p[0],y+p[1]

def house(put,lamp):
    x,y,a=218.16,361.424,-57.02
    def at(dx,dy):return world(x,y,a,dx,dy)
    put('LakeRoof',x,y,0,a,1,575,'Wall')
    for d in (-1,1):
        yaw=a if d==-1 else a+180
        put('LakeEntry',x,y,0,yaw,1,412,'Wall')
        for j in range(-8,8):
            if d<0 and (j<-6 or j>=6):continue
            u=(j+.5)*4.236
            put('LakeWindow',*at(u,0),0,yaw,1,386,'Wall')
            if abs(u)>5 and j%2==0:
                put('Sprig',*at(u,10.057*d),3.595,yaw,.643,203,'Wall')
            if j%3==0:
                lamp(*at(u,11.74*d),10.198,913,8.37,'FFC988',217,'Wall')
        lamp(*at(0,12.511*d),6.963,1365,8.417,'FFB151',261,'Wall')
        for sign in (-1,1):
            lamp(*at(3.889*sign,13.116*d),2.923,563,6.169,'FFB151',171,'Wall')
            put('FirStreet',*at(6.099*sign,11.868*d),.08,a+sign*27,.845,257)
            put('Parcel',*at(6.187*sign,13.368*d),.08,a+sign*11,.567,179)
        # Short east and west elevations behind the turrets.
        for i in range(2):
            put('LakeWindow',*at(d*25.049,2.136+4.235*i),0,a+d*90,1,287,'Wall')
    for d,(cx,cy) in enumerate(((194.7638,384.191),(229.4212,330.7825))):
        put('LakeCupola',cx,cy,0,a,1,540,'Wall')
        lamp(cx,cy,21.531,2816,9.83,'FFBE67',357,'Wall')
        for i in ((6,7,0,1) if d==0 else (7,0,1,2)):
            yaw=a+i*45
            put('LakeCupolaBay',cx,cy,0,yaw,1,367,'Wall')
            put('Sprig',*world(cx,cy,yaw,0,-5.159),3.966,yaw,.788,212,'Wall')
            lamp(*world(cx,cy,yaw,0,-6.526),10.497,691,7.12,'FFBE67',181,'Wall')
            if i%2==0:lamp(*world(cx,cy,yaw,0,-6.211),4.31,376,5.861,'FFAE4C',155,'Wall')


SPANS=((-114.52,4.15,0,4.40),(-114.55,45.4,0,2.5305),
       (-114.58,90.2,0,2.13),(-114.9,135,0,2.7985),
       (-111.44,181.1,6.5,4.315),(-214.18,233.53,90,3.2715),
       (-298.6,241.7,55,2.15))

def walks(put,lamp):
    for edge,top in ((CANAL,1.332),(LAKE,1.278)):
        # Leave an uninterrupted sightline between lanterns at the two
        # public overlooks on the south shore. The canal posts are taller.
        phase=1 if edge is CANAL else 0
        height=1. if edge is CANAL else .746
        for i,(x,y,a,w) in enumerate(edge):
            put('LakeSwag',x,y,top,a,(w,1.,1.),171)
            if i%4==phase:
                px,py=world(x,y,a,-w,0)
                put('LakeLamplight',px,py,top,a+(180 if edge is CANAL else 0),height,164)
                if i%12==phase:lamp(px,py,top+.424*height,137,5.441,'FFAD50',118)
    for i,(x,y,s) in enumerate(SALIX):
        put('LakeWillow',x,y,.071,137*i,s,219)
        if i%4==1:lamp(x,y,3.572,278,6.816,'FFBC74',132)
    for i,(x,y,a,w) in enumerate(SPANS):
        for d in (-1,1):
            put('LakeParapet',*world(x,y,a,0,d*w),0,
                a+(180 if d==1 else 0),1.,284)
            # A pair of portals over each bridge. Highways have taller clearance.
            put('LakeArc',*world(x,y,a,d*4.668,0),1.329,a+90,
                (w/2.5,1.,1.21 if w>3 else 1.),312)
            lamp(*world(x,y,a,d*4.668,0),4.537,875,9.882,'FFBC62',185)
            lamp(*world(x,y,a,0,d*(w+.988)),.883,239,6.142,'FFB65F',157)
    boats=[(-114.62,15),(-116.41,21.89),(-112.07,28.8),(-114.1,32.6),
           (-116.39,56.83),(-112.38,59.46),(-113.14,62.65),(-115.81,68.6),
           (-117.21,73.14),(-112.16,75.68),(-114.82,81.89),(-115.1,97.4),
           (-112.03,104.39),(-117.05,107.8),(-114.79,116.27),(-117.96,120.73),
           (-113.43,125.94),(-114.26,144.3),(-116.5,149.68),(-111.23,156.09),
           (-112.34,163.82),(-108.48,168.11),(-112.37,192.11),(-116.12,196.74),
           (-114.38,202.31),(-120.42,207.77),(-122.56,216.48),(-131.62,221.82),
           (-141.72,230.89),(-147.4,229.62),(-157.1,235.68),(-172.23,231.09),
           (-181.39,235.62),(-188.73,232.25),(-199.67,236.17),(-204.91,232.36),
           (-223.15,232.88),(-232.24,235.39),(-242.63,230.55),(-253.71,235.08),
           (-269.34,231.78),(-276.31,235.72),(-285.41,236.49)]
    for i,(x,y) in enumerate(boats):
        put('LakeWish',x,y,-1.271,i*153+26,.461+.27*(.5+.5*cos(i*3.231)),188)
        if i%5==1:lamp(x,y,-.623,63,3.268,'FFCB73',98)

def stillwater(put,lamp):
    x,y,a=194.,318.,-7.
    put('LakeLune',x,y,-.833,a,1.,558)
    for key,dx,dy,s,r in [('LakeStag',3.156,-.312,1.371,198),
                          ('LakeFawn',-.998,-1.137,.817,-13),
                          ('LakeFawn',6.424,-.354,.547,193)]:
        put(key,*world(x,y,a,dx,dy),-.072,a+r,s,445)
    for dx,dy,h,p,c in [(-5.11,-1.518,2.736,1644,'FFC054'),
                         (.038,-2.463,3.632,1342,'FFB336'),
                         (3.624,-1.71,2.944,1017,'90DEFF'),
                         (-3.176,2.466,2.509,986,'FFC351')]:
        lamp(*world(x,y,a,dx,dy),h,p,9.264,c,269)
    boats=[(172,303),(177.65,300),(183.81,301.881),(181.95,304.821),
           (188.6,308.67),(198.71,305.412),(205.199,308.419),(208.41,303.476),
           (212.3,308.7),(215.31,301.4),(224.8,298.72),(231.17,300.88),
           (235.05,305.72),(227.32,309.41),(216.1,315.98),(211.72,318.22),
           (209.66,324.72),(201.76,328.43),(187.48,336.89),(189.27,331.28),
           (186.41,326.84),(179.92,320.98),(178.7,314.37),(173.04,315.06),
           (169.06,320.29),(170.96,330.92),(177.63,336.75),(181.5,340.21),
           (190.12,344.7),(183.57,349.75),(177.22,352.41),(168.98,350.33),
           (167.02,359.24),(173.9,363.29),(182.56,360.86),(179.61,367.85)]
    for i,(px,py) in enumerate(boats):
        s=.683+.287*sin(i*4.279)
        put('LakeWish',px,py,-.833,38+137*i,s,283)
        if i%4==2:lamp(px,py,-.41,54,3.162,'FFCA64',111)

def garden(put,lamp):
    x,y=180.27,410.31
    put('LakeTiers',x,y,0,0,1,310)
    for d in (-1,1):
        put('FirStreet',x+7.271*d,y+4.33,.081,61*d,1.383,264)
        put('FirFrost',x+9.774*d,y+3.271,.076,17*d,.892,244)
        put('Parcel',x+7.043*d,y+2.367,.081,14*d,.779,163)
        put('LakeStag',x+6.143*d,y+.233,.088,180 if d==1 else 9,1.08,278)
        put('LakeFawn',x+2.838*d,y-.681,.087,146 if d==1 else 21,.671,227)
        put('Post',x+9.059*d,y+1.448,.078,-18*d,.726,175)
        for i in range(5):
            put('Lantern',x+7.719*d,y-.849-2.536*i,.082,19*i,.792,144)
        lamp(x+7.271*d,y+1.748,2.918,778,8.4,'FFB654',161)
        lamp(x+7.719*d,y-7.62,.94,173,5.7,'FFB654',118)
    for alpha in (-27,1,29):
        p=by(radians(90-alpha))*14.213
        lamp(x+p[0],y+p[1],3.973,1041,9.23,'FFBA66',192)

def build(put,lamp):
    # Isolate the procedural details from other districts' build order.
    state=rnd.getstate()
    rnd.seed(122524)
    try:
        moon()
        deer(True)
        deer(False)
        boat()
        riverside()
        bridges()
        lodge()
        auditorium()
    finally:
        rnd.setstate(state)
    walks(put,lamp)
    stillwater(put,lamp)
    house(put,lamp)
    garden(put,lamp)
