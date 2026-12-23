"""Snow, garden lights, dormitories, teaching courts and the athletic buildings.
Dimensions are measured from the campus meshes in metres. Front is local -Y.
"""
from sculpt import *
from evergreen import garland, wreath, present_cluster
from trim import icicles, snowline

sites=json.loads(Path(__file__).with_name('anchors.json').read_text('ascii'))

def sock(g,c,s):
    with g.at(c,(0,-12,0)):
        g.tube([Z*.025*s,-Z*.25*s,-Z*.63*s,loc3((.036,0,-.71))*s,
                loc3((.23,0,-.71))*s,loc3((.33,0,-.67))*s],
               V([.151,.167,.135,.133,.143,.08])*s,'velvet',8)
        g.cushion((0,0,0),V([.421,.342,.182])*s,'snow',.65,10)
        g.orb((.295*s,0,-.68*s),V([.128,.133,.138])*s,'snow',8)
        star(g,(0,-.178*s,-.289*s),.092*s)
        g.tube([(.02*s,0,0),(.016*s,0,.2*s),(.094*s,0,.263*s),(.162*s,0,.174*s)],.027*s,'silk',6)
        g.rod((.016*s,0,.112*s),(.016*s,0,.155*s),.031*s,'vanilla',6)

def balcony():
    g=Mesh('Bay')
    p=V([(x,-.078,1.088-.344*(1-abs(x/1.748)**2)) for x in np.linspace(-1.748,1.748,14)])
    g.tube(p,.096,'pine',5,False)
    g.orbs(p-Z*.029,(.205,.115,.098),'boxwood',4)
    g.orbs(p[1::2]-Y*.104,.054,'lacquer',5)
    g.orbs(p[2::2]-Y*.115,.046,'butter',4)
    g.tube([(-1.775,.004,1.217),(0,.004,1.221),(1.775,.004,1.217)],[.067,.11,.078],'powder',7)
    g.orbs([(-.85,-.03,1.232),(1.1,-.03,1.21)],(.6,.107,.125),'snow',6)
    g.write()

    g=Mesh('Boots')
    for a in (-1,1):
        for j in range(2):
            with g.at((a*.705,3.528+2.125*j,1.9),(0,0,-90*a)):
                x=.41*(-1)**j
                g.rod((x,0,0),(x,-.05,-.181),.009,'brass',6)
                sock(g,(x,-.064,-.178),.321)
    for a in (-1,1):
        with g.at((a*.97,6.417,2.74)):
            bow(g,(0,0,0),.267)
            garland(g,(-.64,0,0),(.64,0,0),.107,.057,1,1,False)
    wreath(g,(0,6.389,2.16),.307,0,1)
    g.write()

def street():
    g=Mesh('Hedge')
    # Four interlocking domes keep the top uneven over changes in hedge width.
    g.cushion((0,0,.659),(3.127,1.073,.221),'snowcap',.49,10)
    g.orbs([(-.929,-.18,.693),(.117,.098,.699),(.95,-.084,.682)],
           [(.613,.437,.152),(.874,.493,.141),(.544,.465,.203)],'powder',8)
    for s in (-1,1):
        p=[(x,s*.564,.6-.156*cos(2.11*x)) for x in np.linspace(-1.535,1.535,11)]
        bulbs(g,p,.317,.036,.008,('butter','honey','light','sweet'),4)
    g.write()
    g=Mesh('Bench')
    g.cushion((0,.332,.901),(1.882,.18,.133),'powder',.49,14)
    g.cushion((0,-.024,.462),(1.84,.584,.096),'powder',.62,14)
    g.orbs([(-.64,.002,.488),(.487,.066,.48)],(.371,.232,.065),'snow',8)
    garland(g,(-.923,.35,.884),(.923,.35,.884),.21,.058,2,0,False)
    for s in (-1,1):bow(g,(s*.818,.217,.872),.204,0,'silk',False)
    gift(g,(.572,-.031,.497),.273,.221,10,'jade')
    gift(g,(.282,-.103,.512),.151,.15,-21,'velvet')
    g.write()
    g=Mesh('Snowbank')
    g.orbs([(0,0,.037),(.94,-.04,.048),(-.86,.312,.04),(-.459,-.51,0),(.412,.649,0)],
            [(1.243,.912,.291),(.824,.611,.157),(.766,.742,.239),(.839,.68,.22),(.909,.622,.215)],'snowcap',10)
    g.orb((-.323,-.094,.196),(.804,.667,.189),'powder',10)
    g.write()
    g=Mesh('Twist')
    p=[by(t)*(.196+.059*sin(t*.027))+.044*X+Z*(.204+t*.0415) for t in np.linspace(0,tau*7,58)]
    bulbs(g,p,.213,.045,.012,('light','honey','butter','butter'),4)
    g.write()
    g=Mesh('Wish')
    for i in range(9):
        a=tau*(i+.239)/9
        h=u(2.13,3.37)
        q=by(a)*u(1.065,2.06)+Z*h
        p=loc3((.028,0,2.013))
        g.tube([p,q+Z*.725,q],.009,'lead',4,False)
        g.orb(q+Z*.082,(.047,.047,.07),'gilt',5)
        if i%3==0:star(g,q,.171,degrees(a)+90)
        else:g.orb(q,u(.091,.152),['apple','honey','butter','sweet','gilt'][i%5],6)
        g.orb(q+.54*Z,.038,'light',4)
    g.write()
    g=Mesh('LampBow')
    p=[by(t)*.151+Z*(.317+t*.064) for t in np.linspace(0,tau*7,84)]
    bulbs(g,p,.156,.041,.018,('honey','butter','light'),5)
    g.tube(V(p)+Z*.083,.056,'velvet',5,False)
    wreath(g,(0,-.174,3.22),.504,0,0)
    bow(g,(0,.165,3.233),.637,180,'silk')
    g.orb((0,-.211,3.744),(.365,.148,.109),'snow',8)
    star(g,(0,-.319,3.176),.217)
    for s in (-1,1):
        g.rod((s*.422,-.185,2.928),(s*.422,-.185,2.38),.009,'champagne',5)
        g.orb((s*.422,-.185,2.38),.112,'apple',8)
    g.write()

def finery():
    # A hanging textile with a folded valance, double piping and gold fringe.
    for winter,name in enumerate(('Scarlet','Peacock')):
        g=Mesh(name)
        cloth='duck' if winter else 'crimson'
        def point(x,t):
            return V([x,-.202-.061*cos(x*11.8)-.047*sin(t*8+x*4),-t*(5.97-1.03*abs(x))])
        p=V([[point(x,t) for x in np.linspace(-1,1,41)] for t in np.linspace(0,1,20)])
        g.grid(p,cloth,flip=True)
        g.grid(p+.016*Y,'claret' if not winter else 'spruce')
        for i in [0,2,38,40]:g.tube(p[:,i]-.018*Y,.023,'gilt',5,False)
        for i in [0,1,16,18,19]:g.tube(p[i]-.032*Y,.021,'champagne',6,False)
        for q in p[-1,::2]:
            g.rod(q,q-Z*.17,.016,'gilt',5)
            g.orb(q-Z*.17,.035,'butter',5)
        g.rod((-1.253,0,0),(1.253,0,0),.074,'brass')
        g.orbs([(-1.281,0,0),(1.281,0,0)],.133,'gilt',8)
        for q in (-.83,.83):g.box((q,0,-.141),(.166,.477,.33),cloth)
        for j in range(2):
            t=V([(sin(a)*(.696+j*.061),-.353,-2.103+cos(a)*(.983+j*.121)) for a in np.linspace(0,tau,45)])
            g.tube(t,.023,'stripe' if j==0 else 'champagne',5)
        if winter:flake(g,(0,-.39,-2.103),.661,0,'iceglow')
        else:star(g,(0,-.39,-2.103),.669)
        for s in (-1,1):
            g.tube([(s*.551,-.35,-3.2),(0,-.35,-4.31),(-s*.551,-.35,-3.2)],.021,'gilt',5)
            g.orb((s*.551,-.35,-3.2),.072,'pearls',7)
        star(g,(0,-.33,-4.78),.23)
        g.write()
    g=Mesh('Valance')
    garland(g,(-4,0,0),(4,0,0),.793,.228,1,1,False)
    q=V([(x,-.219,-.81*(1-(x/4)**2)) for x in np.linspace(-4,4,38)])
    g.tube(q+.183*Z+.162*Y,[u(.118,.167) for _ in q],'powder',6,False)
    g.tube(q-.112*Z,.049,'silk',6,False)
    bulbs(g,q-.248*Z,.294,.058,.018)
    bow(g,(0,-.279,-.736),.668)
    for i in (-1,1):
        for j,x in enumerate([.998,2.17,3.38]):
            z=-.81*(1-(x/4)**2)
            h=[.41,.616,.469][j]
            g.rod((x*i,-.213,z),(x*i,-.213,z-h),.016,'gilt',6)
            if j==1:star(g,(x*i,-.213,z-h),.24)
            else:g.orb((x*i,-.213,z-h),.145,'apple',8)
    g.write()
    g=Mesh('Rime')
    g.cushion((0,.047,.008),(8.08,.53,.311),'snowcap',.36,12)
    snowline(g,(-3.97,-.084,.092),(3.97,-.084,.092),.19,24)
    icicles(g,-3.95,3.98,-.195,0,.308,1.055)
    g.write()
    g=Mesh('Glint')
    q=V([(x,-.094,-.462*(1-(x/4)**2)) for x in np.linspace(-4,4,16)])
    bulbs(g,q,.241,.059,.021,('butter','honey','light','sweet'),4)
    for j in range(1,16,2):
        p=q[j]
        h=.424 if j%4==1 else .813
        g.rod(p,p-h*Z,.009,'brass',4)
        if j%4==1:g.orb(p-h*Z,.092,'apple',5)
        else:star(g,p-h*Z,.16)
    g.write()
    g=Mesh('Eaves')
    bulbs(g,[(0,0,0),(0,0,10)],.344,.076,.047,('honey','butter','light'),4)
    g.write()
    g=Mesh('Sill')
    g.cushion((0,0,0),(3.72,.425,.231),'powder',.432,10)
    g.orbs([(-1.014,-.105,.063),(.721,-.019,.082)],(.741,.185,.123),'snow',7)
    for x in [-1.477,-.31,.472,1.439]:
        g.tube([(x,-.147,0),(x,-.147,u(-.17,-.46))],[.058,.004],'frost',5,False)
    g.write()

def garden(put,lamp):
    for k,poses in sites.items():
        for x,y,z,a,s,t,h in poses:
            if k=='Seat_Ash':
                put('Bench',x,y,z,a,(s,t,h),78)
                put('Snowbank',x,y,z-.08,a,(.841,.969,.631),83)
            elif k.startswith('Lighting_'):
                r={'Lighting_Campus':1,'Lighting_Path':.806,'Lighting_Carriageway':1.16}[k]
                put('LampBow',x,y,z,a,r,96)
                put('Snowbank',x,y,z-.084,a,(.491,.521,.72),83)
                lamp(x,y,z+2.69*r,89,4.742,'FFAF56',78)
            elif k.startswith('Parterre_'):
                put('Hedge',x,y,z,a,(s,t,h),97)
            elif k.endswith('_Branch') and k!='Grove10_Branch':
                if k.startswith('CamphorAvenue'):continue
                put('Snowbank',x,y,z-.051,a,(s*.72,t*.72,.71*h),83)
                put('Twist',x,y,z,a,(s,t,h),89)
                if abs(x)>28 and (not k.startswith('Grove') or (int(x+y)%3)==0):
                    put('Wish',x,y,z,a,(s,t,h),87)

def build(put,lamp):
    # Refresh the two props shared with the original garden after the spiral fix.
    g=Mesh('Sweet')
    candy(g,(0,0,0))
    bow(g,(0,-.069,1.05),.31)
    g.write(True)
    g=Mesh('Parcel')
    present_cluster(g)
    g.write(True)
    balcony()
    street()
    finery()
    put('Boots',0,0,0,0,1,43,'Room')
    garden(put,lamp)
    architecture(put,lamp)

def architecture(put,lamp):
    # Local frames keep the swags, frost, lanterns and banners coincident across
    # mirrored blocks. The size of a crest is independent of the length of its bay.
    def face(x,y,z=0,a=0,w=1,d=1,h=1):
        u,v=by(radians(a)),by(radians(a)+pi/2)
        def world(X,Y,H):
            return loc3((x,y,z))+X*w*u+Y*d*v+Z*H*h
        def prop(k,X,Y,H,s=1,angle=0,reach=218,group='Wall'):
            scale=V([w,d,h])*s if not angle else s
            put(k,*world(X,Y,H),a+angle,scale,reach,group)
        def row(k,width,n,Y,H,X=0,size=1):
            unit=3.72 if k=='Sill' else 8.
            for j in range(n):
                t=X+width*((j+.5)/n-.5)
                prop(k,t,Y,H,(width/(unit*n),size,size),reach={'Sill':96,'Rime':334,'Glint':192}.get(k,218))
        def glow(X,Y,H,power=348,r=7.5,color='FFAF51'):
            lamp(*world(X,Y,H),power,r,color,112,'Wall')
        def fir(X,Y,s=1,H=.088,presents=True):
            prop('FirStreet',X,Y,H,s,reach=234,group='Park')
            glow(X,Y-1.38*s,H+2.01*s,257*s**2,5.8*s)
            if presents:prop('Parcel',X,Y-1.14*s,H+.02,.67*s,reach=97,group='Park')
            prop('Snowbank',X,Y,H-.045,(1.12*s,.872*s,.66*s),reach=83,group='Park')
        return prop,row,glow,fir

    # Set back each bay between the two projecting gables.
    for x,y,*_ in sites['Teaching_Masonry']:
        for a in (0,180):
            p,r,l,f=face(x,y,0,a)
            r('Rime',62.92,8,-10.91,19.492)
            for s in (-1,1):
                t=17.448*s
                p('Wreath',t,-11.413,17.32,1.42)
                p('Star',t,-11.297,20.427,.946)
                p('Valance',t,-11.403,4.356,(1.209,.95,.96))
                p('Rime',t,-11.292,4.416,(1.269,.851,.451))
                for i in (-1,1):
                    p('Scarlet',t+4.04*i,-11.184,16.613,.783)
                    p('Eaves',t+4.877*i,-11.23,4.15,(1,1,1.524))
                l(t,-12.714,4.662,623,8)
                f(t-3.649*s,-11.915,.777,presents=False)
            for centre,width,n in [(-26.87,8.17,1),(0,24.81,3),(26.87,8.17,1)]:
                r('Valance',width,n,-9.991,4.15,centre,.89)
                for j in range(4):
                    z=4.886+j*3.87
                    r('Sill',width,2*n,-9.712,z,centre,.866)
                    if j%2==0:r('Glint',width,n,-9.824,z+2.76,centre)
        for s in (-1,1):
            p,r,l,f=face(x+31.49*s,y,0,s*90)
            r('Rime',21.46,3,0,19.433)
            r('Valance',18.537,3,0,4.391)
            for t in [-7.44,7.44]:p('Scarlet',t,0,14.674,1.01)
            p('Crystal',0,-.3,9.16,1.4)

    for m in sites['Arts_CourtWindows']:
        p,r,l,f=face(*m)
        r('Rime',69.87,9,-10.33,21.089)
        r('Valance',20.978,3,-13.414,5.35)
        r('Rime',21.28,3,-13.39,21.024)
        p('Wreath',0,-13.555,18.225,2.125)
        for s in (-1,1):
            for t in [2.4,10.54]:p('Eaves',s*t,-13.45,4.45,(1,1,1.65))
            p('Scarlet',8.55*s,-13.345,16.15,1.05)
            p('Star',5.15*s,-13.38,21.923,1.09)
            r('Valance',23.894,3,-10.771,5.445,s*22.71)
            for h in (9.85,16.34):r('Glint',23.894,3,-10.802,h,s*22.71)
            f(11.618*s,-13.677,1.263)
            l(6.21*s,-15.179,7.466,1121,12)
        p,r,l,f=face(m[0],m[1],0,m[3]+180)
        r('Rime',69.91,9,-10.125,20.433)
        r('Valance',69.79,9,-10.927,5.367)
        for j in range(-4,5):
            t=7.745*j
            p('Star' if j%2 else 'Crystal',t,-10.956,15.89,1.168)
            p('Eaves',t,-10.778,16.63,(.712,.712,.381))
            if abs(j)%2==1:
                p('Scarlet',t,-10.801,13.91,.952)
                f(t,-12.455,1.058)
            else:p('Wreath',t,-10.88,10.343,1.407)
        r('Glint',69.73,9,-10.815,19.781)
        for s in [-1,1]:
            p,r,l,f=face(m[0]+s*35.44,m[1],0,90*s)
            r('Rime',20.004,3,0,20.619)
            r('Valance',19.3,3,0,4.908)
            p('Wreath',0,-.213,14.744,2.153)
            for t in [-7,7]:p('Scarlet',t,0,16.44,1.2)
    for x,a in [(132.93,90),(255.21,-90)]:
        p,r,l,f=face(x,66,0,a)
        r('Valance',27.844,4,0,5.5)
        r('Rime',27.649,4,0,19.728)
        p('Wreath',0,-.271,13.36,2.398)
        for t in [-9,9]:p('Scarlet',t,0,16.31,1.331)

    for typ,width in [('Technology_Wings37',59.51),('Technology_Wings39',55.51)]:
        for m in sites[typ]:
            for outward in [True,False]:
                p,r,l,f=face(m[0],m[1],0,m[3]+(0 if outward else 180))
                r('Rime',width,7,-10.847,20.966)
                r('Valance',width,7,-11.113,4.349,size=.895)
                if outward:
                    r('Valance',7.652,1,-13.732,4.319)
                    r('Rime',7.661,1,-13.576,4.461,size=.562)
                    p('Wreath',0,-11.213,15.572,2.331)
                    l(0,-15.214,4.696,682,9)
                for j in (-1,1):
                    p('Peacock',width*.287*j,-11.161,17.322,1.28)
                    p('Crystal',width*.412*j,-11.178,14.871,1.006)
                    p('Eaves',width*.487*j,-11.113,.912,(1,1,1.986))
                    r('Glint',width*.429,3,-11.117,19.148,width*.283*j)
                    r('Sill',width*.429,6,-11.074,10.126,width*.283*j)
                    if outward:f(j*5.425,-13.062,1.012)
            for s in (-1,1):
                p,r,l,f=face(m[0]+s*width*.5,m[1],0,90*s)
                r('Glint',21.17,3,0,9.619)
                r('Rime',21.17,3,0,20.892)
                p('Wreath',0,-.23,15.972,2.346)
                for t in [-7,7]:p('Peacock',t,0,17.142,1.144)
    for x,y,w in [(371.25,46.187,18.524),(371.46,133.588,26.624)]:
        for a in [0,180]:
            p,r,l,f=face(x,y,0,a)
            r('Rime',w,3,-4.018,9.565)
            for s in [-1,1]:
                r('Valance',w*.401,1,-4.176,9.219,s*w*.292)
                p('Star',s*w*.322,-4.401,6.653,.927)
                f(s*(w*.5-1),-5.393,1.253)
            r('Glint',w,3,-4.024,4.703)
            l(0,-8.134,5.517,618)
    residences(face)
    winter_sports(face)
    squares(face)


def residences(face):
    for x,y,z,a,w,d,h in sites['Dormitory_Riverside']:
        for side in (0,180):
            p,r,l,f=face(x,y,z,a+side,w,d,h)
            r('Rime',60.61,8,-9.342,20.2)
            r('Valance',59.13,8,-9.665,4.075,size=.912)
            for floor in range(4):
                level=7.12+floor*3.281
                r('Sill',59.936,16,-(9.49 if side else 9.058),level,size=1.16)
                if side and floor%2==1:r('Glint',59.412,8,-9.51,level+.64)
            for s in (-1,1):
                p('Scarlet',s*12,-9.677,17.73,.862)
                p('Scarlet',s*27.395,-9.653,12.457,.924)
                p('Eaves',s*29.907,-9.434,1.32,(1,1,1.874))
                f(s*4.178,-11.464,.862)
                p('Snowbank',s*6.132,-10.483,.049,(1.486,1,.913),reach=83,group='Park')
            p('Rime',0,-10.849,4.04,(1.15,1,.631))
            p('Wreath',0,-9.741,9.126,1.522)
            l(0,-13.33,4.485,512)
        for s in (-1,1):
            p,r,l,f=face(x,y,z,a+s*90,1,w,h)
            r('Rime',18.8,3,-30.353,20.251)
            r('Valance',18.317,3,-30.68,16.29)
            p('Wreath',0,-30.757,11.818,1.782)
            for t in (-6,6):p('Star',t,-30.73,8.633,1.264)
    # 25 and the north towers have different roof heights. The east balcony
    # rail caps follow the running build's measured storey heights in Noel.cpp.
    towers=sites['Residence_East_Street']+[
        (x,y,z,a,w,d,1.075) for x,y,z,a,w,d,h in sites['Residence_North_Street']
    ]+[(-159.22,366.53,0,28.5,.784,1,1.087)]
    for x,y,z,a,w,d,h in towers:
        for side in (0,180):
            p,r,l,f=face(x,y,z,a+side,w,d,h)
            r('Valance',65,9,-11.11,7.087)
            r('Rime',65.142,9,-11.067,7.143,size=.771)
            for level in (13.565,26.61,36.47):
                r('Glint',65.036,9,-11.143,level,size=1.369)
            for s in (-1,1):
                for t in [9.44,25.891]:
                    p('Eaves',t*s,-11.203,7.14,(1.217,1.217,3.584))
                p('Scarlet',23.637*s,-11.285,31.66,1.836)
                p('Peacock',12.171*s,-11.287,23.85,1.375)
                p('Wreath',23.647*s,-11.433,15.275,1.69)
                p('Star',6.075*s,-11.37,10.436,1.002)
                f(10.441*s,-13.169,1.328)
                p('FirFrost',s*13.116,-12.781,.091,1.124,reach=184,group='Park')
                l(18.85*s,-14.015,6.66,782,11)
            if side or a:
                p('Wreath',0,-11.428,29.532,2.39)
                p('Scarlet',0,-11.29,20.68,1.302)
                f(23.17,-12.871,1.441)
                f(-23.17,-12.871,1.441)
            else:
                p('Wreath',0,-11.528,17.988,2.17)
                l(0,-14.468,7.21,773,9)
        for s in [-1,1]:
            p,r,l,f=face(x,y,z,a+s*90,1,w,h)
            r('Rime',21.65,3,-33.44,43.132)
            r('Valance',21.32,3,-33.69,33.653)
            r('Valance',20.61,3,-33.69,8.763)
            for t in [-7,7]:
                p('Scarlet',t,-33.628,25.68,1.417)
                p('Eaves',t,-33.441,26.17,(1,1,1.694))

def winter_sports(face):
    # The red roof is a barrel vault. Hang the crest chains at the eave curve.
    vault=Mesh('Vault')
    def arch(x):return 22.43+sqrt(145**2-x*x)-145
    for j in range(-7,8):
        lo,hi=7.373*(j-.5),7.373*(j+.5)
        z=arch(7.373*j)
        garland(vault,(lo,-.221,arch(lo)-1.087),(hi,-.221,arch(hi)-1.087),.826,.261,1,0,False)
        bow(vault,(7.373*j,-.396,z-1.724),.911,0,'silk')
        pts=[(x,-.06,arch(x)) for x in np.linspace(lo,hi,22)]
        vault.tube(pts,[u(.207,.279) for _ in pts],'powder',8)
        bulbs(vault,V(pts)-Y*.219-Z*.184,.341,.089,.033)
        for x in np.linspace(lo+.112,hi-.067,21):
            a=V([x,-.172,arch(x)-.106])
            b=a-Z*u(.266,1.092)
            vault.tube([a,b],[u(.054,.109),.004],'frost',5,False)
            vault.orb(b,.041,'iceglow',4)
    vault.write()
    for s in [-1,1]:
        p,r,l,f=face(104.2+s*32.43,355.2,0,s*90)
        p('Vault',0,0,0,reach=451)
        for j in range(-7,8):
            x=7.373*j
            h=arch(x)
            p('Eaves',x,-.226,1.112,(1,1,(h-2.154)*.1))
            if j%2==0:
                p('Peacock' if j%4 else 'Scarlet',x,-.363,h-3.75,1.38)
                l(x,-3.2,h-7.644,1123,11,'FFB056' if j%4==0 else '76D4FF')
            else:
                p('Crystal',x,-.32,h-5.825,1.573)
        for t in [-45.56,-26.14,26.14,45.56]:
            p('Star',t,-.246,4.6,1.376)
        p,r,l,f=face(104.2,355.2+s*55.675,0,180 if s>0 else 0)
        r('Rime',64.731,8,0,11.422)
        for i in [-1,1]:
            r('Valance',25.394,3,-.143,9.434,i*19.432)
            r('Glint',25.224,4,.113,5.271,i*19.591)
            p('Wreath',i*21.47,-.258,6.058,1.671)
            l(i*21.458,-3.51,5.186,982,10)
            f(i*26.721,-3.179,1.516)
        r('Valance',12.928,2,-.193,5.236)
        l(0,-3.4,4.62,851,11)
    p,r,l,f=face(-110.662,344.52,0,90)
    r('Rime',64.631,8,0,9.666)
    r('Valance',63.987,8,-.132,9.33)
    r('Glint',63.772,8,.896,2.626)
    for x in range(-30,31,10):
        p('Star' if x%20 else 'Crystal',x,-.138,7.213,.916)
        l(x,-2.18,6.98,481)
    for s in [-1,1]:
        f(s*27.321,-.322,1.47)
        f(s*23.496,-.447,.922)
        p('Post',s*20.852,-1.417,.147,.953,reach=150,group='Park')
    # All four ends of the sports halls, away from the lanes and hoops.
    for y,a in [(372.5,0),(319.9,180)]:
        p,r,l,f=face(104.2,y,0,a)
        r('Valance',51.515,7,0,13.61)
        for j in (-1,1):
            p('Scarlet',j*15.234,-.34,12.766,1.079)
            p('Wreath',j*7.71,-.338,10.737,1.756)
            f(17.36*j,-.61,1.134,4.75,False)
            l(j*14.3,-2.16,9.461,579,8)
        for k in range(-3,4):p('Star',k*4.876,-.44,15.142,1.169)
    for x,a in [(74.89,90),(133.44,-90)]:
        p,r,l,f=face(x,391.78,0,a)
        r('Valance',31.335,5,0,8.953)
        p('Wreath',0,-.111,5.491,2.173)
        for j in [-1,1]:
            p('Peacock',j*7.51,-.16,7.857,.868)
            f(j*12.86,-2.01,.971,.325,False)
    for y,a in [(407.82,0),(374.56,180)]:
        p,r,l,f=face(104.2,y,0,a)
        r('Glint',54.212,8,0,7.45,size=1.23)
        for j in range(-3,4):p('Crystal',7.621*j,-.144,5.155,1.076)


def squares(face):
    p,r,l,f=face(191.2,147.2)
    f(0,0,1.997,.435)
    for j in range(16):
        a=2*pi*j/16
        x,y=cos(a),sin(a)
        p('Snowbank',x*5.14,y*5.14,.235,1.249,angle=j*22.5,reach=83,group='Park')
        p('Lantern',x*5.76,y*5.76,.441,.877,angle=j*22.5,group='Park')
        l(x*5.65,y*5.65,1.16,132,4.478)
        if not j%2:
            f(x*3.569,y*3.569,.723,.423)
            p('Sweet',x*4.372,y*4.372,.432,1.422,angle=j*22.5,group='Park')
    p,r,l,f=face(194.35,66)
    for s in (-1,1):
        for t in (-1,1):
            f(7.931*s,7.942*t,1.734)
            p('FirFrost',5.166*s,8.418*t,.1,1.112,group='Park')
            p('Post',8.511*s,5.96*t,.095,1.09,angle=-s*90,group='Park')
    p,r,l,f=face(121.16,159.477,.094,-32)
    for s in [-1,1]:
        f(s*3.716,.466,.872,0)
        p('Sweet',s*2.883,0,0,.959,group='Park')
        p('Snowbank',1.405*s,0,-.043,(1.13,.527,.428),reach=83,group='Park')
    p('Post',-2.579,-.937,.017,.536,angle=-15,group='Park')
    l(0,-2.181,1.165,114,4.176)
    p,r,l,f=face(172.9,124.877,0,180)
    r('Valance',12.297,3,0,3.033,size=.579)
    r('Rime',12.381,3,0,3.088,size=.584)
    for t in (-1,1):f(6.533*t,-.464,.722)

    # The central red brick doorway projects 3.5 metres beyond the shopfronts.
    p,r,l,f=face(315.88,228.21)
    for s in [-1,1]:
        r('Valance',26.15,3,-22.784,5.529,s*17.276)
        r('Rime',26.225,3,-22.749,5.618,s*17.276,.612)
        r('Glint',26.11,3,-22.774,11.978,s*17.276)
        p('Scarlet',s*18.966,-22.921,15.567,1.071)
        p('Eaves',s*4.159,-25.948,.841,(1,1,.567))
        f(6.227*s,-25.118,1.226,.136)
        p('Post',s*4.765,-26.751,.134,.824,group='Park')
        l(s*3.6,-27.321,4.049,539)
    p('Wreath',0,-22.85,12.922,2.103)
    r('Rime',8.214,1,-25.775,6.353,size=.481)
    r('Valance',8.184,2,-25.943,5.049,size=.547)
    for a in (-90,90,180):
        p,r,l,f=face(315.88,228.21,0,a)
        w,y=(44.512,-30.923) if a!=180 else (60.878,-22.946)
        n=6 if a!=180 else 8
        r('Valance',w,n,y,5.197)
        r('Rime',w,n,y,17.942)
        r('Glint',w,n,y,11.678)
        for t in (-1,1):
            p('Wreath',t*w*.29,y-.165,8.75,1.485)
            p('Scarlet',t*w*.19,y,16.342,.927)
        if a==-90:
            r('Valance',36.471,6,y,.503,size=.641)
            for t in (-1,1):
                f(t*11.234,-33.81,.826,-3.28)
                l(t*5.143,-34.116,.092,287,6)
    for x,y,w,a,z in [(0,243.12,70.33,180,21.66),(52.51,234.716,35.78,180,12.752),
                      (52.51,203.43,35.78,0,12.752),(193.35,192.921,84.541,0,22.151),
                      (193.35,270.12,84.541,180,22.151),(236.06,231.51,74.558,90,22.151)]:
        p,r,l,f=face(x,y,0,a)
        r('Rime',w,round(w/8),0,z)
        r('Valance',w,round(w/8),-.16,z-1.13)
        r('Glint',w,round(w/8),-.04,5.253)
        for t in [-1,1]:
            p('Scarlet',t*w*.369,-.179,z-3.141,1.146 if z>14 else .765)
            p('Wreath',t*w*.186,-.386,z*.582,1.867 if z>14 else 1.097)
            f(t*w*.401,-2.377,1.308)
            l(t*w*.186,-3.548,z*.55,987,12)
