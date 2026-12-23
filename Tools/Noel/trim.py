"""Architecture-specific ornaments. The arch, lettering, tower dials and door leaves stay clear."""
from evergreen import *
twinkle=('light','butter','light','honey','butter')
def snowline(g,a,b,r=.14,n=20):
    p=np.linspace(a,b,n)
    g.tube(p,[r*u(.87,1.14) for _ in p],'powder',7)
    for i in range(3,n-2,3):
        q=p[i]
        g.orb(q,(r*1.92,r*1.13,r*1.29),'snowcap',8)
def icicles(g,l,r,y,z,space=.266,maxh=.641):
    bulbs(g,[(l,y,z),(r,y,z)],space,.046 if maxh<1 else .068,.019,twinkle)
    for x in np.arange(l,r,space*1.12):
        a=loc3([x,y,z])
        h=u(.16,1.)*maxh
        g.tube([a,a-h*Z],[min(.068,space*.22),.004],choose(['frost','powder','frost']),5,False)
        if h>.37*maxh:g.orb(a-h*Z,.038 if maxh<.8 else .056,choose(['iceglow','light','pearls']),4)
def port(g):
    icicles(g,-10.837,10.837,-4.055,13.58,.211,.519)
    snowline(g,(-10.69,-3.787,14.111),(10.69,-3.787,14.111),.18,37)
    garland(g,(-10.586,-4.099,10.78),(10.586,-4.099,10.78),.91,.207,4)
    # The interior swag and the second string pick up the shallow stone arch.
    q=[(x,-3.628,8.805-1.096*(abs(x)/6.41)**1.523) for x in np.linspace(-6.23,6.23,39)]
    bulbs(g,q,.192,.057,.021)
    for s in (-1,1):
        x=s*8.431
        # Room for the narrow university name board on the east pillar.
        wreath(g,(x,-3.992,8.239),1.129 if s<0 else .939,0,1)
        for u0 in (-2.02,2.02):
            bulbs(g,[(x+u0,-3.958,1.41),(x+u0,-3.958,8.541)],.19,.047,.026)
        for j in range(4):
            v=.192+.9*j
            g.orb((x+s*1.31,-4.245,v+1.286),(.093,.09,.118),'lacquer',9)
        with g.at((21.46*s,0,0)):
            icicles(g,-5.83,5.83,-3.953,11.954,.23,.872)
            garland(g,(-5.59,-3.924,9.821),(5.59,-3.924,9.821),.84,.173,2,0)
            wreath(g,(0,-3.851,5.856),1.198,0,0)
            snowline(g,(-5.63,-3.55,12.41),(5.63,-3.55,12.41),.191)
            for j in [-1,1]:flake(g,(3.511*j,-3.707,6.31),.88)
        with g.at((13.225*s,0,0)):
            garland(g,(-2.766,-3.032,9.352),(2.766,-3.032,9.352),.88,.142,1,0)
            snowline(g,(-2.74,-2.82,10.329),(2.74,-2.82,10.329),.131)
        star(g,(s*9.34,-4.,12.021),.666)
    # A gold wreath inside the arch on the campus side.
    garland(g,(-6.275,3.66,9.88),(6.275,3.66,9.88),.747,.161,2,0)

def clock(g):
    for a in (0,90,180,270):
        with g.at(rotation=(0,0,a)):
            for x in (-5.42,5.42):
                bulbs(g,[(x,-5.793,16.15),(x,-5.793,41.581)],.267,.079,.029,twinkle)
            for s in [-1,1]:
                # Inset red fabric banners, with brass finials and a stitched star.
                x=3.669*s
                g.box((x,-5.739,36.432),(1.367,.071,9.856),'crimson')
                for off in (-.581,.581):g.box((x+off,-5.785,36.432),(.048,.042,9.854),'gilt')
                g.rod((x-.862,-5.762,41.377),(x+.862,-5.762,41.377),.077,'brass',7)
                star(g,(x,-5.865,38.782),.562)
                flake(g,(x,-5.828,34.463),.469,0,'butter')
                g.rod((x-.679,-5.77,31.481),(x+.679,-5.77,31.481),.051,'gilt',7)
            icicles(g,-5.373,5.373,-5.383,48.671,.23,.589)
            garland(g,(-5.49,-5.796,43.614),(5.49,-5.796,43.614),.665,.163,3,0,False)
            wreath(g,(0,-5.806,42.324),.991,0,0)
            for x in (-4.24,4.24):
                bulbs(g,[(x,-4.971,44.064),(x,-4.971,47.81)],.152,.041,.016)
                flake(g,(x,-5.034,45.886),.622,0,'butter')
            bulbs(g,[(-6.02,-6.137,15.654),(6.02,-6.137,15.654)],.197,.063,.021)
            snowline(g,(-5.903,-6.034,15.843),(5.903,-6.034,15.843),.117)
    for j in range(8):
        d=by(pi/8+pi/4*j)
        q=d*4.86+53.71*Z
        bulbs(g,[q,64.227*Z+d*.13],.292,.075,.042,twinkle)
        dest=by(pi/8+pi/4*(j+1))*4.86+53.71*Z
        bulbs(g,[q,dest],.246,.091,.048)
        with g.at(rotation=(0,0,45*j)):
            garland(g,(-1.758,-4.531,53.199),(1.758,-4.531,53.199),.437,.129,1,0,False)
    for j in range(2):star(g,(0,0,65.74),1.523,j*90)
    g.orb((0,0,65.74),.451,'light',12)

def forum(g):
    # Coordinates in this group are relative to the front of the portico, y=189.
    for x in (-11.73,-3.92,3.92,11.73):
        wreath(g,(x,.362,9.734),.971,0,0)
        for s in [-1,1]:
            bulbs(g,[(x+s*1.212,.556,2.329),(x+s*1.212,.556,11.197)],.223,.063,.026)
    for i in range(3):
        a=-11.729+7.819*i
        garland(g,(a,-.017,12.126),(a+7.819,-.017,12.126),.928,.181,1,0)
        flake(g,(a+3.9095,.053,10.23),.712,0,'butter')
    for s in (-1,1):
        bulbs(g,[(s*14.297,-.309,14.307),(0,-.309,19.113)],.197,.072,.037)
        icicles(g,(-35.39 if s<0 else 14.39),(-14.39 if s<0 else 35.39),6.643,18.967,.317,.828)
        for x in [17.49,24.66,31.706]:
            star(g,(x*s,6.67,16.989),.779)
    garland(g,(-13.92,.033,13.724),(13.92,.033,13.724),.589,.132,4,0,False)
    star(g,(0,-.32,19.634),1.081)
def roofline(g):
    # Repeated long sides of the eight classroom buildings, oriented out from the lawn.
    for a in [0,180]:
        with g.at(rotation=(0,0,a)):
            bulbs(g,[(-31.492,-10.95,19.49),(31.492,-10.95,19.49)],.381,.082,.031)
            bulbs(g,[(-31.501,-10.876,19.48),(-31.501,10.876,19.48)],.367,.086,.036)
            bulbs(g,[(-21.321,0,23.253),(21.321,0,23.253)],.439,.074,.049)
            for s in [-1,1]:
                bulbs(g,[(s*31.452,-10.857,19.521),(s*21.39,0,23.248)],.369,.072,.046)
                bulbs(g,[(s*31.34,-9.692,.45),(s*31.34,-9.692,19.35)],.423,.083,.037)
            with g.at((0,0,0),(0,0,-90)):
                for s in [-1,1]:
                    flake(g,(s*6.51,-31.369,16.361),1.09,0,'butter')
                garland(g,(-9.443,-31.623,19.47),(9.443,-31.623,19.47),.93,.135,3,0,False)
                wreath(g,(0,-31.518,15.84),1.617,0,0)
def library(g):
    # The Chinese title sits at z 17.6 to 19.04.
    for s in [-1,1]:
        x=s*25.33
        q=[(x-12.274,-43.896,22.231),(x,-43.896,27.26),(x+12.274,-43.896,22.231)]
        bulbs(g,q,.299,.087,.037)
        garland(g,(x-11.412,-43.766,21.804),(x+11.412,-43.766,21.804),1.054,.212,3,0)
        wreath(g,(x,-43.601,15.22),2.48,0,1)
        star(g,(x,-43.915,24.327),1.263)
        for j in (-1,1):
            xx=x+9.328*j
            bulbs(g,[(xx,-43.79,5.33),(xx,-43.79,21.63)],.281,.08,.031)
    bulbs(g,[(-13.113,-42.78,21.803),(13.113,-42.78,21.803)],.261,.084,.032)
    garland(g,(-13.041,-42.69,16.918),(13.041,-42.69,16.918),1.112,.222,4,0,False)
def lampwalk(g):
    # The fairy lights follow the inner edge of the two lines of camphor trees.
    for k in range(2):
        p=[(x,0,4.064+.192*k-(.985-.364*k)*sin(pi*x/7.61)) for x in np.linspace(0,7.61,19)]
        bulbs(g,p,.19,.045,.013,twinkle)
    for j,x in enumerate([.92,2.611,3.805,5.016,6.661]):
        a=(x,0,4.064-.985*sin(pi*x/7.61))
        h=.709 if j%2 else .423
        g.rod(a,loc3(a)-h*Z,.009,'lead',5)
        if j%2:star(g,loc3(a)-h*Z,.213,0,True)
        else:g.orb(loc3(a)-h*Z,.104,'apple',8)
    g.rod((0,0,.034),(0,0,4.297),.046,'brass',7)
    g.orb((0,0,4.311),.109,'butter',8)
def canopy(g):
    pts=[(0,y,4.811+1.148*(y/4.55)**2) for y in np.linspace(-4.55,4.55,26)]
    bulbs(g,pts,.142,.045,.012)
    for j in range(-4,5):
        y=j*.973;z=4.811+1.148*(y/4.55)**2
        q=np.array([(0,y,z),(0,y,z-(.65 if j%2 else .424))])
        g.tube(q,.014,'gilt',6)
        if j%3==0:flake(g,q[1],.288,90)
        else:star(g,q[1],.22,90)
def western(g):
    for s in [-1,1]:
        bulbs(g,[(-30.1,s*9.371,20.19),(30.1,s*9.371,20.19)],.326,.077,.031)
        bulbs(g,[(30.161*s,-9.371,20.19),(30.161*s,9.371,20.19)],.337,.082,.032)
        garland(g,(s*2.893,9.472,20.091),(s*28.349,9.472,20.091),1.231,.166,3,0,False)
        for x in [6.73,18.903,25.113]:
            flake(g,(s*x,-9.173,17.471),.834,0,'butter')
            for z in [6.52,12.413]:star(g,(s*x,-9.172,z),.448)
    for i,z in enumerate([5.05,8.32,11.592,14.852,18.12]):
        q=np.array([(x,-9.142,z-.294*abs(sin(pi*x/6.))) for x in np.linspace(-29.44,29.44,101)])
        bulbs(g,q,.342,.056,.021,twinkle)
def eastern(g):
    for a in [0,180]:
        with g.at(rotation=(0,0,a)):
            icicles(g,-32.73,32.73,-11.13,43.135,.513,1.497)
            bulbs(g,[(-33.476,-10.678,43.112),(-33.476,10.678,43.112)],.353,.094,.052)
            snowline(g,(-32.678,-10.91,43.142),(32.678,-10.91,43.142),.183,65)
            for s in [-1,1]:
                x=s*32.663
                bulbs(g,[(x,-11.032,3.29),(x,-11.032,42.91)],.391,.093,.026)
                for j in range(4):
                    x=s*(2.124+7.291*j)
                    z=[38.29,36.77,39.074,40.05][j]
                    g.rod((x,-11.237,43.206),(x,-11.237,z),.038,'stripe',6)
                    if j%2:flake(g,(x,-11.237,z),1.16)
                    else:star(g,(x,-11.237,z),.821)
            with g.at(rotation=(0,0,-90)):
                for h in (13.58,27.42,38.12):
                    flake(g,(0,-33.63,h),1.44,0,'butter')
                wreath(g,(0,-33.604,21.733),2.597,0,0)
def railing(g):
    for s in [-1,1]:
        a=loc3([-1.758,0.,1.193])
        b=loc3([1.758,0.,1.193])
        q=np.array([a+(b-a)*i/16.-Z*(1.-cos(i*pi/4))*.092 for i in range(17)])
        if s<0:
            bulbs(g,q,.177,.037,.014,twinkle)
            bow(g,(0,-.019,1.112),.271,0,'silk',False)
        else:
            g.orbs([(-1.171,-.01,.884),(1.171,-.01,.884)],.088,'apple',5)
def corridor(g):
    # Coordinates relative to one 3.635 m bay. Keep all decorations above the door swing.
    w=3.63538889
    q=[(x,0,2.828-.225*abs(cos(pi*x/w))) for x in np.linspace(-w/2,w/2,17)]
    bulbs(g,q,.103,.022,.009)
    for i,x in enumerate([-1.35,-.811,0,.811,1.35]):
        z=2.828-.225*abs(cos(pi*x/w))
        g.rod((x,0,z),(x,0,z-.151),.005,'gilt',5)
        if i%2:star(g,(x,-.015,z-.193),.105)
        else:g.orb((x,0,z-.199),.059,'apple',7)
def portal(g):
    garland(g,(-4.382,0,3.344),(4.382,0,3.344),.324,.112,3,0)
    snowline(g,(-4.409,0,3.41),(4.409,0,3.41),.127,20)
    star(g,(0,-.136,3.672),.482)
def cubicle(g):
    # Inside a suite. The lower line follows the loft rails, upper line the curtain rod.
    for s in (-1,1):
        q=[(x*s,6.443,2.74-.192*abs(sin(x*4.284))) for x in np.linspace(0,1.542,23)]
        bulbs(g,q,.072,.018,.006,twinkle)
        for j,x in enumerate([.32,.773,1.21]):
            z=2.74-.192*abs(sin(x*4.284))
            b=Z*(z-u(.135,.251))+s*x*X+6.443*Y
            g.rod((x*s,6.443,z),b,.006,'gilt',5)
            if j==1:flake(g,b,.132,0,'butter')
            else:star(g,b,.106)
        for j in range(2):
            with g.at((s*.714,3.528+j*2.125,0),(0,0,-s*90)):
                garland(g,(-1.004,0,1.915),(1.004,0,1.915),.153,.039,2,0,False)
                bow(g,(.875*(-1)**j,-.024,1.897),.137)
                g.orb((-.624,-.035,1.746),.064,'apple',10)
        with g.at((s*1.322,6.452,.079)):
            gift(g,(0,0,0),.298,.26,11,'velvet' if s<0 else 'jade')
            gift(g,(-.169*s,-.19,0),.18,.173,-18,'vanilla','lacquer')
    q=[(0,y,2.854+.141*sin(y*1.973)) for y in np.linspace(.19,6.397,37)]
    bulbs(g,q,.144,.016,.005,twinkle)
    for y in [1.286,3.182,4.821,6.22]:
        h=2.854+.141*sin(y*1.973)
        g.tube([(0,y,h),(0,y,h-.22)],.004,'brass',5,False)
        star(g,(0,y,h-.266),.127,0)
def main():
    for k,fn in [('Gate',port),('Tower',clock),('Portico',forum),('Class',roofline),('Stacks',library),('Line',lampwalk),('Arch',canopy),('River',western),('House',eastern),('Balcony',railing),('Corridor',corridor),('Door',portal),('Loft',cubicle)]:
        g=Mesh(k);fn(g);g.write(k=='Loft')
if __name__=='__main__':main()
