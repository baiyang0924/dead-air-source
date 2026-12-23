"""A hand-painted little campus on the dormitory desk. Local diameter is two units."""
from sculpt import *
import shapely as sh
from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen

# Convert the in-game typeface to actual brass lettering. Keep the counters
# inside the Chinese characters and curve the lower plate around the plinth.
class Outline(BasePen):
    def __init__(self,gs):
        super().__init__(gs)
        self.paths=[]
    def _moveTo(self,pt):self.paths.append([np.array(pt)])
    def _lineTo(self,pt):self.paths[-1].append(np.array(pt))
    def _qCurveToOne(self,p1,p2):
        p0=self.paths[-1][-1]
        for t in (.333,.667,1.):
            self._lineTo(p0*(1.-t)**2+2*t*(1.-t)*np.asarray(p1)+t*t*np.asarray(p2))
    def _curveToOne(self,p1,p2,p3):
        p0=self.paths[-1][-1]
        for t in (.25,.50,.75,1.):
            r=1.-t
            self._lineTo(p0*r**3+3*t*r*r*np.asarray(p1)+3*t*t*r*np.asarray(p2)+t**3*np.asarray(p3))
@functools.lru_cache(maxsize=2)
def font(name):
    f=TTFont(ROOT/f'Game/Content/Type/{name}.ttf')
    return f.getBestCmap(),f.getGlyphSet(),f['head'].unitsPerEm
def word(g,text,center,height,k='gilt',arc=False,name='Heading',spacing=.135):
    cmap,gs,em=font(name)
    pen=Outline(gs)
    glyphs=[gs[cmap[ord(c)]] for c in text]
    stride=[p.width+spacing*em for p in glyphs]
    x=-(sum(stride)-spacing*em)*.5
    chars=[]
    for i,p in enumerate(glyphs):
        pen.paths=[]
        p.draw(pen)
        path=sh.Polygon()
        loops=sorted((sh.Polygon(np.array(loop)+[x,0]) for loop in pen.paths if len(loop)>2),
                     key=lambda p:p.area,reverse=True)
        # These variable-font glyphs still have overlapping, same-winding
        # strokes. XOR would punch little holes through every intersection.
        for loop in loops:
            curve=loop.buffer(0)
            if loop.exterior.is_ccw==loops[0].exterior.is_ccw:path=path.union(curve)
            else:path=path.difference(curve)
        if path.area>0:chars.append(path)
        x+=stride[i]
    lo=min(p.bounds[1] for p in chars)
    hi=max(p.bounds[3] for p in chars)
    out=[]
    for p in chars:
        for t in sh.constrained_delaunay_triangles(p).geoms:
            a=np.array(t.exterior.coords)[:3]
            if not t.exterior.is_ccw:a=a[::-1]
            out.extend(a)
    vertices=(np.array(out)-np.array([0,(lo+hi)/2]))*(height/(hi-lo))
    x,z=vertices.T
    q=np.column_stack((x,0.*x,z))
    c=loc3(center)
    if arc:
        r=-c[1];a=x/r
        q[:,0]=r*np.sin(a);q[:,1]=r*(1.-np.cos(a))
    g.surfaces(q+c,np.arange(len(q)).reshape(-1,3),k)
    if arc:
        sides=[]
        for p in chars:
            for line in sh.get_parts(p.boundary):
                coords=(np.array(line.coords)-[0,(lo+hi)/2])*(height/(hi-lo))
                for xy0,xy1 in zip(coords,coords[1:]):
                    for t,scale in [(xy0,0.),(xy1,0.),(xy1,.015),(xy0,.015)]:
                        angle=t[0]/r
                        sides.append(((r-scale)*sin(angle),-(r-scale)*cos(angle),c[2]+t[1]))
        faces=np.arange(len(sides)).reshape(-1,4)[:,[0,1,2,0,2,3]]
        g.surfaces(sides,faces.reshape(-1,3),'brass')
def dial(g):
    g.rod((0,0,0),(0,-.016,0),.109,'champagne',40)
    g.ring((0,-.019,0),Y,.101,.006,'brass',36)
    g.rod((0,-.016,0),(0,-.019,0),.096,'butter',40)
    for j in range(12):
        a=tau*j/12
        r=by(a)[[0,2,1]]
        g.rod(r*.072-Y*.02,r*.09-Y*.02,.0049 if j%3==0 else .0032,'dark',6)
    for h,r in [(10.2,.054),(12.6,.081)]:
        a=tau*h/12
        g.rod((0,-.021,0),(.0+r*sin(a),-.021,r*cos(a)),.005,'lead',7)
    g.orb((0,-.023,0),.009,'claret',9)
def tower(g):
    g.box((0,0,.398),(.219,.219,.796),'vanilla',.006)
    for z,d,k in [(.36,.271,'gilt'),(.676,.262,'cocoa'),(.697,.289,'snow'),(.813,.264,'champagne'),(.94,.292,'gilt'),(.953,.311,'powder')]:
        g.box((0,0,z),(d,d,.022),k,.006)
    g.box((0,0,.825),(.252,.252,.243),'cream',.009)
    for j in range(4):
        with g.at(rotation=(0,0,j*90)):
            for s in [-1,1]:
                g.box((s*.081,-.117,.491),(.028,.013,.352),'lacquer')
                g.box((s*.054,-.11,.443),(.012,.014,.47),'brass')
            for k in range(3):
                for i in range(4):
                    g.box(((k-1)*.035,-.111,.333+.089*i),(.024,.005,.064),'duck' if (j+k+i)%3 else 'honey',.001)
            with g.at((0,-.13,.819)):dial(g)
            bulbs(g,[(-.141,-.148,.958),(.141,-.148,.958)],.033,.0067,.003)
    g.lathe((0,0,0),[(.132,.954),(.132,1.085)],'cocoa',8)
    for i in range(8):
        with g.at(rotation=(0,0,45*i+22.5)):
            g.box((0,-.121,1.031),(.041,.011,.079),'honey',.002)
            g.box((-.047,-.121,1.019),(.011,.019,.13),'cream')
    g.lathe((0,0,0),[(.161,1.073),(.164,1.091),(.012,1.347)],'duck',8)
    for i in range(8):
        v=by(i*tau/8)
        g.rod(v*.162+Z*1.089,v*.009+Z*1.352,.0059,'champagne',5)
        g.orb(v*.162+Z*1.088,.008,'butter',5)
    g.ring((0,0,1.081),Z,.159,.009,'powder',8)
    star(g,(0,0,1.367),.057,0)
    star(g,(0,0,1.367),.051,90)
def arch(g):
    for s in [-1,1]:
        for x in (.214,.414):
            g.box((x*s,0,.152),(.095,.118,.304),'cream',.004)
            g.box((x*s,0,.018),(.111,.131,.036),'brass',.004)
            g.box((x*s,0,.248),(.105,.129,.027),'champagne',.003)
            g.box((x*s,-.06,.133),(.051,.007,.187),'vanilla',.001)
        g.box((.342*s,0,.276),(.216,.123,.066),'vanilla',.003)
        g.box((.343*s,0,.312),(.256,.132,.012),'snow',.003)
        g.ring((.214*s,-.073,.216),Y,.034,.011,'pine',15)
        bow(g,(.214*s,-.086,.188),.023,0,'apple',False)
    g.box((0,0,.323),(.5,.139,.113),'vanilla',.005)
    g.box((0,0,.382),(.529,.143,.021),'brass',.003)
    g.box((0,0,.397),(.539,.146,.017),'powder',.004)
    word(g,'中侨职业技术大学',(0,-.071,.344),.041,'cocoa',False,'Heading',.067)
    for side in [-1,1]:star(g,(side*.224,-.073,.344),.017,0)
    q=[]
    for x in np.linspace(-.176,.176,27):
        z=.257-.059*(x/.176)**2
        q.append([(x,-.058,z),(x,-.058,.275),(x,.058,.275),(x,.058,z),(x,-.058,z)])
    g.grid(q,'cream')
    bulbs(g,np.array(q)[:,0,:]-Y*.005,.019,.0069,.003)
    t=np.linspace(-.23,.23,37)
    q=[(v,-.075,.308-.026*abs(sin(v*27.32))) for v in t]
    g.tube(q,.009,'pine',6)
    for i,d in enumerate(q):g.orb(loc3(d)-Y*.008,.007,'apple' if i%3==0 else 'light',5)
def spruce(g,c,h,fancy):
    x,y,z=c
    with g.at(c):
        g.rod((0,0,0),(0,0,h*.4),.047*h,'twine',8)
        for j in range(4):
            bottom=h*(.095+.164*j)
            r=h*(.295-.046*j)
            high=h*(.534+.142*j)
            g.lathe((0,0,0),[(.002,bottom),(.99*r,bottom),(r,bottom+.033*h),(.01*r,high)],'spruce' if j%2 else 'pine',13)
            g.lathe((0,0,0),[(r*.87,bottom+.102*h),(r*.883,bottom+.126*h),(.01*r,high+.021*h)],'snowcap' if not fancy else 'needles',13)
            if fancy:
                for k in range(14):
                    a=tau*k/14+j*.719
                    g.orb(by(a)*r*.986+(bottom+.047*h+cos(a*4)*.01)*Z,.019*h,'apple' if (j+k)%3==1 else 'light',5)
        if fancy:star(g,(0,0,h*.994),.082*h)
def scene(g):
    g.lathe((0,0,0),[(.01,.018),(.687,.018),(.713,.046),(.713,.092),(.696,.11),(.642,.128),(.642,.151),(.679,.169),(.679,.354),(.642,.373),(.651,.385),(.719,.409),(.737,.448),(.729,.476),(.692,.49),(.688,.52),(.01,.52)],'claret',112)
    for z,r,w,k in [(.045,.712,.014,'gilt'),(.105,.703,.013,'champagne'),(.146,.655,.013,'gilt'),(.175,.681,.007,'champagne'),(.347,.681,.008,'champagne'),(.382,.665,.014,'gilt'),(.426,.728,.019,'champagne'),(.479,.726,.011,'gilt')]:
        g.ring((0,0,z),Z,r,w,k,96)
    for j in range(81):
        a=tau*j/81
        g.orb(.71*by(a)+.078*Z,.012,'champagne' if j%3 else 'honey',5)
    word(g,'圣诞中侨',(0,-.691,.26),.11,'champagne',True,'Heading',.165)
    for s in [-1,1]:
        with g.at((.365*s,-.574,.261),(0,0,32.*s)):
            flake(g,(0,-.006,0),.064,0,'champagne')
    g.orb((0,0,.511),(.769,.769,.097),'powder',64)
    for j in range(43):
        v=.644*by(tau*j/43)
        g.orb(v+.549*Z,(.094,.094,u(.041,.095)),'snow',12)
    with g.at((-.214,.206,.56),(0,0,-3)):tower(g)
    with g.at((0,-.411,.57)):arch(g)
    spruce(g,(.215,-.055,.591),.896,True)
    for x,y,h in [(-.581,-.068,.458),(.47,.233,.617),(-.415,.322,.468),(.572,-.166,.383),(.027,.428,.559),(-.48,-.298,.233)]:
        spruce(g,(x,y,.551),h,False)
    for j in range(7):
        x=.174-j*.067
        gift(g,(.391+x*.66,-.257+x,.594),.068+.032*cos(j),.07,j*23,['apple','jade','bluecard','champagne'][j%4])
    # Miniature street lamps beside a tiny snow-covered path.
    for s in (-1,1):
        for i in range(3):
            c=X*.112*s+Y*(.129*i-.296)+Z*.596
            g.rod(c,c+Z*.147,.006,'lead',6)
            g.orb(c+.162*Z,.024,'light',9)
def main():
    g=Mesh('Souvenir')
    scene(g)
    g.write(True)
    g=Mesh('Globe')
    g.orb((0,0,0),1.,'frost',112)
    g.write()
    g=Mesh('Drift')
    g.orb((0,0,0),1.,'pearls',5)
    g.write()
    # Pin lights under the shelf and on the wall, with a ribbon-wrapped box.
    g=Mesh('Nook')
    for j in range(3):
        t=np.linspace(-1.286,.143,49)
        path=[(x,.326-.091*j,.355-.064*abs(sin(x*9+j))+.016*j) for x in t]
        bulbs(g,path,.098,.009,.00195,('honey','light','sweet','butter','light'))
    for j in range(3):
        x=.143-.027*j
        path=[(x,.358-j*.074,z) for z in np.linspace(.017,.34,22)]
        bulbs(g,path,.048,.0063,.0027,('sweet','light','honey','butter'))
    gift(g,(.118,.204,0),.103,.097,15,'jade')
    gift(g,(.132,.101,0),.064,.057,-16,'lacquer')
    gift(g,(-.111,.213,0),.086,.071,-11,'champagne','crimson')
    for j in range(7):
        g.orb((-.187+j*.054,-.151+.013*sin(j*6.8),.0086),.0086,['jade','gilt','apple'][j%3],14)
    g.write(True)
if __name__=='__main__':main()
