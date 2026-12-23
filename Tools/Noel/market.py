"""Winter market down the two west shopping rows, dining hall & exchange court."""
from sculpt import *
from evergreen import wreath,garland,lantern
from trim import snowline,icicles
from marketprops import chalet,pillarbox,stock

def candle(g,p,h):
    with g.at(p):
        g.lathe((0,0,0),np.array([(.011,0),(.29,.029),(.342,.113),(.18,.12),(.16,.163)])*h,'gilt',9)
        g.rod((0,0,.103*h),(0,0,.784*h),.14*h,'vanilla',8)
        g.ring((0,0,.736*h),Z,.143*h,.024*h,'champagne',9)
        for phi in (1.5,3.8,4.1,5.22):
            g.orb(by(phi)*.142*h+Z*.676*h,h*loc3([.033,.033,u(.087,.17)]),'cream',5)
        g.tube(np.array([(0,0,.769),(.01,0,.91),(.042,0,1.023),(.013,0,1.131)])*h,
               np.array([.038,.09,.052,.003])*h,'light',7)
        g.orb((0,0,.805*h),.063*h,'honey',6)

def shop_trim(g):
    # All 20 original signs remain in the clear band z 3.13 to 4.13.
    w=2.516
    g.box((0,-9.096,4.306),(5.032,1.226,.126),'snowcap',.034)
    snowline(g,(-w,-9.667,4.311),(w,-9.667,4.311),.134)
    icicles(g,-w,w,-9.732,4.246,.212,.21)
    snowline(g,(-w,-8.524,8.305),(w,-8.524,8.305),.162)
    icicles(g,-w,w,-8.609,8.217,.232,.497)
    snowline(g,(-1.256,-8.562,7.236),(1.256,-8.562,7.236),.092,12)
    snowline(g,(-1.227,-8.603,5.106),(1.227,-8.603,5.106),.078,12)
    garland(g,(-w,-8.724,8.035),(w,-8.724,8.035),.515,.14,1,0,False)
    garland(g,(-w,-9.064,3.056),(w,-9.064,3.056),.326,.096,1,0,False)
    for s in (-1,1):
        x=s*1.196
        bulbs(g,[(x,-8.637,5.143),(x,-8.637,7.123)],.197,.034,.012,n=4)
    for x,h in ((-1.668,.216),(-1.438,.299),(-1.199,.178),(1.537,.246),(1.811,.312)):
        g.rod((x,-9.183,2.914),(x,-9.183,2.877-h),.009,'brass',5)
        g.orb((x,-9.183,2.855-h),.084,'gilt' if h<.25 else 'apple',8)

def shop_pier(g):
    # Red and gold silk around the edge of the original pilaster.
    g.box((0,-8.806,1.701),(.224,.038,2.864),'claret')
    for x in (-.111,.111):
        g.box((x,-8.845,1.701),(.017,.023,2.87),'gilt')
    for j in range(7):
        g.box((0,-8.851,.519+.322*j),(.252,.036,.093),'silk',0,(0,-31,0))
    g.box((0,-9.073,2.306),(.034,.559,.048),'lead')
    g.rod((0,-8.81,2.064),(0,-9.209,2.303),.023,'brass')
    lantern(g,(0,-9.288,1.718),.596)
    bow(g,(0,-9.115,3.076),.386,0,'silk',False)
    bow(g,(0,-8.825,8.034),.42,0,'silk',False)
    wreath(g,(0,-8.874,6.25),.627,0,0)
    g.box((0,-8.868,4.982),(.229,.184,1.209),'velvet')
    g.box((0,-8.98,4.982),(.042,.041,1.211),'gilt')
    g.orb((0,-9.133,.153),(.294,.425,.206),'snowcap',9)

def lantern_span(g,variant):
    # The brass spindle and far lantern stand just past the walking lane.
    # Put matching lines over the hut fronts so the street reads continuously.
    y0=-8.827
    y1=-17.296 if variant==3 else -15.75
    g.lathe((0,y1,.045),[(.17,0),(.184,.17),(.159,.22),(.089,.36),(.063,.46),(.053,4.989),(.127,5.061),(.162,5.115)],'lead',8)
    for h in (.45,.682,2.681,4.789,5.124):
        g.rod((0,y1,h),(0,y1,h+.073),.097,'brass',8)
    lantern(g,(0,y1,5.102),.714)
    g.orb((0,y1,.105),(.477,.445,.192),'powder',9)
    wire=[(0,y0+(y1-y0)*t,5.581-.589*t-.899*4*t*(1-t)) for t in np.linspace(0.,1.,21)]
    bulbs(g,wire,.191,.046,.021)
    for j in (3,17):
        x,y,z=wire[j]
        g.rod((0,y,z),(0,y,z-.319),.013,'gilt')
        star(g,(0,y,z-.466),.242,90)
    if variant in (0,3):
        for j in (7,10,13):
            x,y,z=wire[j]
            drop=(.683 if j==10 else .362)*(.49 if variant==3 else 1.)
            g.rod((0,y,z),(0,y,z-drop),.016,'brass')
            lantern(g,(0,y,z-drop-.704),.745)
    else:
        x,y,z=wire[10]
        g.rod((0,y,z),(0,y,z-.53),.015,'brass')
        if variant==1:
            flake(g,(0,y,z-1.0),.575,90)
            star(g,(0,y,z-1.0),.239,90)
        else:
            wreath(g,(0,y,z-1.0),.571,90,0)
            star(g,(0,y,z-1.0),.318,90)
    for j in range(6):
        x,y=u(.751,4.39),u(-14.884,-10.218)
        z0=4.032+.27*(y+10.218) if variant==3 else 2.898
        candle(g,(x,y,u(z0,4.911)),u(.214,.458))

def kiosk_span(g):
    p=[(x,0,4.989-.439*(1-(x/2.516)**2)) for x in np.linspace(-2.516,2.516,19)]
    bulbs(g,p,.163,.047,.018,('light','honey','sweet','light','butter'))
    for r in (-1,1):
        bow(g,(r*2.516,.11,4.914),.381,180,'silk',False)
        g.rod((r*1.873,0,4.817),(r*1.873,0,4.36),.013,'brass')
        star(g,(r*1.873,0,4.172),.303)

def pier_wrap(g):
    for j in (-1.132,1.132):
        g.box((0,-.04,1.971+j),(.924,.922,.222),'velvet',.047)
        for h in (-.106,.106):
            g.box((0,-.041,1.971+j+h),(.931,.93,.043),'gilt',.014)
    g.box((0,-.471,1.738),(.331,.035,3.405),'claret')
    for x in (-.137,.137):
        g.box((x,-.496,1.738),(.018,.016,3.394),'gilt')
    # Wrap a lit winter vine round the square section, keeping clear of the doorway.
    vine=[]
    for a in np.linspace(0,tau*2,63):
        d=by(a)
        vine.append(d*.561/max(abs(d))+Z*(.209+.237*a))
    bulbs(g,vine,.163,.048,.031)
    wreath(g,(0,-.637,2.121),.649,0,0)
    lantern(g,(0,-.712,.025),.707)

def feast_lights(g):
    # Small brass chandeliers suspended under the stone portico.
    g.rod((0,0,1.161),(0,0,2.192),.018,'brass',8)
    g.ring((0,0,.385),Z,.614,.041,'gilt',24)
    g.ring((0,0,.468),Z,.614,.021,'brass',24)
    for j in range(9):
        p=by(tau*j/9)*.617
        candle(g,p+.413*Z,.44)
        if j%3==0:g.rod(p+Z*.42,(0,0,1.186),.019,'brass',6)
        g.orb(p+Z*.31,(.041,.041,.092),'apple',7)
    lantern(g,(0,0,.023),1.283)



def ribbon(g,x,y,z,h,w):
    """Split velvet banner with two embroidered edges."""
    with g.at((x,y,z)):
        for sign in (-1,1):
            g.box((sign*w*.245,0,-h*.5),(.49*w,.07,h),'velvet')
            g.box((sign*w*.44,-.046,-h*.5),(.04*w,.047,h),'gilt')
            for i in range(2):
                g.quad((sign*w*.49,.03,-h+.03),(sign*w*.49,-.03,-h-.59*w),
                       (sign*.014*w,-.03,-h+.008),(sign*.011*w,.03,-h+.025),'silk',flip=bool(i))

def dining(g):
    # The five columns sit on a raised granite step. Snow is confined to the
    # cornice and the flanking terrace faces, never across the top of the stairs.
    g.box((0,-33.113,6.39),(18.268,4.751,.12),'snowcap',.051)
    snowline(g,(-9.12,-35.484,6.43),(9.12,-35.484,6.43),.21,42)
    icicles(g,-9.064,9.064,-35.596,6.306,.186,.46)
    garland(g,(-8.886,-35.639,5.966),(8.886,-35.639,5.966),.673,.204,4,1,False)
    icicles(g,-8.91,8.91,-35.391,4.841,.306,.737)
    for x in (-8.886,-4.443,4.443,8.886):bow(g,(x,-35.862,5.966),.531,0,'silk',False)
    for j in (-2,-1,1,2):
        x=j*3.846
        g.rod((x,-35.655,5.74),(x,-35.655,5.141),.023,'brass')
        star(g,(x,-35.659,4.899),.339)
    # The large Christmas crest is mounted above the centre line of the door.
    wreath(g,(0,-35.832,5.722),1.072,0,1)
    flake(g,(0,-36.033,5.722),.706,0,'pearls')
    star(g,(0,-36.097,5.722),.325)
    garland(g,(-7.864,-30.833,13.456),(7.864,-30.833,13.456),.763,.204,4,0)
    icicles(g,-7.696,7.696,-30.988,15.12,.228,.73)
    snowline(g,(-7.47,-30.891,15.209),(7.47,-30.891,15.209),.185,31)
    for s in (-1,1):
        # Light follows the pediment, preserving the backlit fanlight.
        snowline(g,(0,-30.925,18.483),(s*7.872,-30.925,15.804),.217,22)
        bulbs(g,[(0,-31.094,18.306),(s*7.876,-31.094,15.624)],.212,.063,.025)
        snowline(g,(s*7.646,-31.509,15.89),(s*15.846,-31.509,15.89),.212,20)
        icicles(g,s*11.75-4.102,s*11.75+4.102,-31.67,15.785,.27,.956)
        snowline(g,(s*15.76,-30.064,14.235),(s*25.291,-30.064,14.235),.169)
        icicles(g,s*20.52-4.644,s*20.52+4.644,-30.216,14.062,.269,.919)
        for x,w,y,z in [(11.711,3.958,-31.742,14.833),(20.461,4.571,-30.284,13.215)]:
            garland(g,(s*x-w,y,z),(s*x+w,y,z),.771,.209,2,0)
            for j in (-1,1):
                q=s*x+j*w*.481
                g.rod((q,y,z-.701),(q,y,z-1.44),.023,'brass')
                star(g,(q,y,z-1.762),.451)
        x=4.124*s
        ribbon(g,x,-30.775,13.218,5.543,.819)
        wreath(g,(x,-30.943,10.715),.951,0,0)
        star(g,(x,-30.982,10.715),.488)
        for j in (-1,1):
            bulbs(g,[(x+j*.503,-30.826,7.511),(x+j*.503,-30.826,13.156)],.217,.053,.018)
        for x in (11.641,20.614):
            y=-31.848 if x<14 else -30.45
            flake(g,(x*s,y,9.469),1.243)
            star(g,(x*s,y-.029,9.469),.428)
        snowline(g,(s*9.13,-35.331,6.412),(s*9.13,-31.309,6.412),.169,15)
        with g.at((s*9.198,-33.356,6.26),(0,0,s*90)):
            icicles(g,-1.923,1.923,-.021,0,.195,.613)
            garland(g,(-1.923,-.041,-.252),(1.923,-.041,-.252),.617,.144,1,0)
        bulbs(g,[(s*7.722,-31.535,6.357),(s*7.722,-31.535,15.634)],.247,.051,.025)
    ribbon(g,0,-30.806,13.341,5.91,.877)
    flake(g,(0,-30.877,10.812),1.097)
    star(g,(0,-30.876,10.812),.422)
    star(g,(0,-30.965,18.723),.83)

def exchange(g):
    # Two angled wings fold towards the canal. The strings turn with each
    # facet instead of projecting a flat strip across the recessed shop fronts.
    outline=[(9.141,-.417),(15.096,-.417),(22.303,-9.122),(32.338,-.976)]
    for side in (-1,1):
        for j,(a,b) in enumerate(zip(outline,outline[1:])):
            x,y=a
            dx,dy=b[0]-x,b[1]-y
            w=hypot(dx,dy)*.5
            angle=degrees(atan2(dy,dx))*side
            with g.at(((x+dx*.5)*side,y+dy*.5,0),(0,0,angle)):
                snowline(g,(-w,-.031,28.279),(w,-.031,28.279),.232,20)
                icicles(g,-w,w,-.199,27.948,.304,1.163)
                garland(g,(-w,-.15,26.962),(w,-.15,26.962),1.281,.268,1 if j==0 else 2,0)
                snowline(g,(-w,-.053,5.419),(w,-.053,5.419),.179,20)
                icicles(g,-w,w,-.165,5.354,.242,.39)
                garland(g,(-w,-.322,5.873),(w,-.322,5.873),.447,.144,2 if j==0 else 3,0)
                for h in (9.183,16.725,24.145):
                    bulbs(g,[(-w,-.212,h),(w,-.212,h)],.312,.069,.021)
                for k in (-1,1):
                    q=w*.47*k
                    d=21.76 if k==1 else 20.83
                    bulbs(g,[(q,-.262,25.881),(q,-.262,d+1.081)],.348,.061,.021)
                    flake(g,(q,-.266,d),.981 if j==0 else 1.212)
                if j:
                    ribbon(g,0,-.308,16.762,6.212,1.029)
                    wreath(g,(0,-.482,13.806),1.373,0,0)
                    star(g,(0,-.476,13.806),.704)
        for offset in (-.191,.191):
            q=(22.327+offset)*side
            bulbs(g,[(q,-9.146,4.754),(q,-9.146,27.92)],.289,.074,.033)
        snowline(g,(0,-3.541,29.619),(side*9.447,-3.541,28.058),.214,26)
        bulbs(g,[(0,-3.652,29.396),(side*9.384,-3.652,27.81)],.224,.075,.026)
        for x in (4.265,8.446):
            bulbs(g,[(x*side,-3.107,23.898),(x*side,-3.107,27.201)],.23,.055,.03)
        ribbon(g,side*8.331,-2.941,23.627,17.253,.827)
        for x in (7.829,8.843):
            bulbs(g,[(x*side,-3.02,5.35),(x*side,-3.02,23.627)],.29,.068,.023)
        for z in (8.361,14.909,21.319):
            flake(g,(side*8.354,-3.103,z),.946,0,'pearls')
        for x in (6.175,8.101):
            bulbs(g,[(side*x,-2.909,.601),(side*x,-2.909,4.451)],.18,.039,.042)
    icicles(g,-9.23,9.23,-3.27,27.764,.254,.714)
    snowline(g,(-9.24,-3.134,24.122),(9.24,-3.134,24.122),.187,32)
    garland(g,(-8.476,-3.263,27.162),(8.476,-3.263,27.162),.83,.221,4,0)
    garland(g,(-8.663,-3.284,23.94),(8.663,-3.284,23.94),1.854,.316,2,0)
    for x in (-6.368,-2.119,2.119,6.368):
        star(g,(x,-3.283,25.177),.73)
    # Tall red ribbons with a brass and ice rosette for the central bay.
    ribbon(g,0,-2.971,23.811,17.186,1.263)
    for x in (-.769,.769):
        bulbs(g,[(x,-3.096,6.016),(x,-3.096,23.948)],.267,.068,.024)
    for z in (9.024,12.191,20.721):
        star(g,(0,-3.219,z),.792)
    wreath(g,(0,-3.434,16.869),2.502,0,1)
    flake(g,(0,-3.57,16.869),1.68,0,'pearls')
    star(g,(0,-3.627,16.869),.82)
    garland(g,(-9.034,-3.346,5.24),(9.034,-3.346,5.24),.761,.211,4)
    snowline(g,(-9.11,-3.139,5.509),(9.11,-3.139,5.509),.196,44)
    icicles(g,-9.108,9.108,-3.315,5.427,.231,.466)
    # Eight seams on the lantern roof converge in a star above the tower.
    with g.at((0,14.12,0)):
        for i in range(8):
            a=by(i*pi/4+pi/8)*7.879
            b=by((i+1)*pi/4+pi/8)*7.879
            snowline(g,a+Z*34.536,b+Z*34.536,.213,12)
            bulbs(g,[a+Z*34.411,b+Z*34.411],.32,.089,.036)
            bulbs(g,[a+Z*34.594,Z*39.169],.37,.089,.048)
        g.rod((0,0,39.04),(0,0,40.459),.085,'gilt')
        star(g,(0,0,40.603),1.86)
        star(g,(0,0,40.603),1.86,90)


def frame(put,lamp,x,y,yaw,xy=1,height=1):
    angle=radians(yaw)
    axis=xy*by(angle)
    left=xy*by(angle+pi/2)
    def point(a,b,z):
        return loc3((x,y,height*z))+axis*a+left*b
    def place(key,a,b,z=.083,rotation=0,scale=1,reach=222,group='Park'):
        put(key,*point(a,b,z),yaw+rotation,loc3((xy,xy,height))*scale,reach,group)
    def light(a,b,z,power=195,reach=7,color='FFAD50',cull=134,group='Park'):
        lamp(*point(a,b,z),power,reach,color,cull,group)
    return place,light

def street(put,lamp,second):
    origin=(-282.84,102.74) if second else (-317.92,161.83)
    place,light=frame(put,lamp,*origin,122)
    step=5.053 if second else 5.032
    y=.21 if second else 0
    stretch=[step/5.032,1,1]
    # The street facing the noodle counter also has an existing camera marker.
    # Tuck this support beside the planter, then follow the jog in the cable.
    def edge(i):return y-17.296 if i==-1 and not second else y-15.75
    for i in range(-5,6):
        x=i*step
        place('MarketPier',x,y,0,0,1,199,'Wall')
        if i<5:
            place('MarketTrim',x+step*.5,y,0,0,stretch,293,'Wall')
        if i>-5:
            kind=3 if i==-1 and not second else (i+second)%3
            place('MarketSpan'+str(kind),x,y,0,0,stretch,232)
            if i<5:
                dy=edge(i+1)-edge(i)
                tilt=degrees(atan2(dy,step))
                place('MarketLine',x+step*.5,edge(i)+.5*dy,0,tilt,[hypot(dy,step)/5.032,1,1],232)
            light(x,y-10.059,2.453,181 if i%2 else 216,5.41,'FFC07A',109,'Wall')
            if kind==0:
                light(x,y-12.879,3.412,229,5.441,'FFBA65',118)
            if i%2:
                light(x,y-10.101,6.454,131,4.674,'FFB961',119,'Wall')
    # Allow for the existing bicycle racks, raised planters and camera at the
    # mouth of the first lane. The unobstructed walk runs between y -12 and -15.
    for j,slot in enumerate((-2.5,1.5,4.5)):
        x=slot*step
        k=(j+second)%3
        place('MarketBooth',x,y-17.344,.078,180,1,271)
        place(('MarketLetters','MarketCocoa','MarketWishes')[k],x,y-17.344,.078,180,1,158)
        light(x,y-16.577,1.748,106,3.125,'FFBE70',97)
        light(x,y-14.934,2.666,259,5.63,'FFB45F',113)
        if k==0:
            place('MarketPost',x+1.696,y-15.562,.077,167,.94,159)
        elif k==1:
            place('Sweet',x+1.877,y-15.986,.084,167,.956,167)
            place('Post',x-1.864,y-15.303,.083,139,.813,172)
        else:
            place('Parcel',x+1.713,y-15.842,.081,183,.441,156)
    for j,x in enumerate((-8.907,3.638,19.363)):
        h=(.865,.941,.693)[(j+second)%3]
        place('FirStreet',x,y-17.42,.08,147+j*35,h,261)
        place('Parcel',x,y-16.355,.086,177+j*6,.441*h,141)
        light(x,y-15.41,1.812,194,5.722)
    for x in (-21.922,.584,16.822):
        place('Sweet',x,y-15.851,.083,174,.936,172)
        place('Lantern',x-.438,y-15.846,.083,165,.647,136)
    for j,x in enumerate((-24.627,-10.531,1.277,15.467,24.56)):
        place('FirFrost',x,y-9.869,.086,j*41,.448 if j!=4 else .624,157)
        place('Gift',x+.518,y-9.879,.082,j*21,.322,118)

def hall(put,lamp):
    place,light=frame(put,lamp,-201.,269.39,90)
    place('MarketFeast',0,0,0,0,1,481,'Wall')
    for j in range(-2,3):
        x=j*3.848
        place('MarketVine',x,-34.237,.49,0,1,208,'Wall')
        if j<2:
            x+=1.924
            place('MarketChandelier',x,-33.983,2.67,0,1,169,'Wall')
            light(x,-34.286,3.264,242,5.261,'FFC27B',124,'Wall')
    for side in (-1,1):
        for x,y,z,pow0 in ((4.118,-32.713,11.443,457),(11.713,-33.619,12.852,372),(7.518,-37.261,5.842,391)):
            light(side*x,y,z,pow0,7.712,'FFAE52',197,'Wall')
    # Leave the University's original red tent and notice board visible.
    for x,y,scale in ((-6.201,-38.699,1.018),(8.531,-38.204,1.249)):
        place('FirStreet',x,y,.083,28*x,scale,324)
        place('Parcel',x+.312,y-1.289,.079,x,.694*scale,159)
        place('Sweet',x-1.135,y-.964,.075,-26,.936*scale,152)
        light(x,y-2.181,2.296,467,6.841)
    place('Post',7.117,-39.656,.081,-18,1.031,156)
    place('Post',6.181,-39.861,.084,12,.569,139)
    light(0,-37.51,5.721,512,8.868,'FFBA66',181,'Wall')
    light(0,-32.917,16.18,479,7.911,'FFC675',179,'Wall')

def court(put,lamp):
    place,light=frame(put,lamp,-349.2,240.,75,.978,.98)
    place('MarketCourt',0,0,0,0,1,615,'Wall')
    for side in (-1,1):
        for x,y,z,pow0 in ((4.73,-4.838,24.964,1172),(7.344,-5.621,5.034,628),
                            (20.376,-10.849,23.173,1049),(16.39,-5.611,14.116,594),
                            (19.634,-8.052,5.721,391)):
            light(x*side,y,z,pow0,10.191,'FFBA65',214,'Wall')
        for x in (6.191,8.103):
            place('Sprig',x*side,-2.974,2.817,0,.721,182,'Wall')
            place('Lantern',x*side,-3.108,.556,0,.914,169,'Wall')
        place('FirStreet',side*10.613,-8.188,.077,side*22,2.263,443)
        place('FirFrost',side*13.907,-7.041,.079,side*11,1.661,351)
        place('FirStreet',side*7.827,-9.736,.086,side*53,.883,286)
        place('Parcel',side*10.462,-10.887,.083,side*14,.998,224)
        place('Sweet',side*8.277,-11.194,.083,side*37,1.427,201)
        place('Post',side*6.853,-11.142,.083,-side*31,1.046,195)
        for j in range(5):
            x=5.331+j*.728
            y=-5.327-j*2.728
            place('Lantern',side*x,y,.087,side*18,.894,152)
            light(side*x,y,.723,71,3.376)
        light(side*10.663,-11.858,4.146,1188,10.268)
        light(side*10.613,-10.535,8.59,498,6.722)
    light(0,-6.018,16.872,1146,10.811,'FFC472',274,'Wall')
    light(0,-5.291,4.483,438,8.092,'FFBA6B',159,'Wall')
    light(0,4.463,34.492,1032,11.649,'FFBD64',328,'Wall')

def build(put,lamp):
    saved=rnd.getstate()
    try:
        rnd.seed(261329)
        for key,maker,args in [
            ('Booth',chalet,()),('Post',pillarbox,()),('Letters',stock,(0,)),
            ('Cocoa',stock,(1,)),('Wishes',stock,(2,)),('Trim',shop_trim,()),
            ('Pier',shop_pier,()),('Span0',lantern_span,(0,)),('Span1',lantern_span,(1,)),
            ('Span2',lantern_span,(2,)),('Span3',lantern_span,(3,)),
            ('Line',kiosk_span,()),('Vine',pier_wrap,()),
            ('Chandelier',feast_lights,()),('Feast',dining,()),('Court',exchange,())
        ]:
            g=Mesh('Market'+key)
            maker(g,*args)
            g.write()
        street(put,lamp,0)
        street(put,lamp,1)
        hall(put,lamp)
        court(put,lamp)
    finally:
        rnd.setstate(saved)
