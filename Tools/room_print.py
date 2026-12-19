"""Small in-world type for the anonymous dorm. All titles and interfaces
are fictional. Use the OFL face already shipped by the game.
"""
from room_mesh import *
import random
from PIL import ImageDraw,ImageFont
from functools import lru_cache
finish('print','FFFFFF',.64,0,9)
finish('readout','FFFFFF',.39,0,9,1600)
N=2048
sheet=Image.new('RGB',(N,N),(191,188,171))
draw=ImageDraw.Draw(sheet)
state=[0,0,0]
paper='#F0EBDE'
black='#202A33'
lamp='#A1F4D5'
@lru_cache(None)
def label(text,fg,bg,vertical):
    words=list(text) if vertical else [text]
    font=ImageFont.truetype('Game/Content/Type/Interface.ttf',64)
    codes=[font.getbbox(ch) for ch in words]
    width=max(b[2]-b[0] for b in codes)
    step=max(68,max(b[3]-b[1] for b in codes)+7)
    w,h=width+27,step*len(codes)+7
    x,y,end=state
    if x+w+14>N:
        x=0;y=end
    assert y+h+14<=N,(text,x,y,h)
    state[:]=[x+w+14,y,max(end,y+h+14)]
    draw.rectangle((x,y,x+w+13,y+h+13),bg)
    x+=7;y+=7
    for i,(word,b) in enumerate(zip(words,codes)):
        xx=x+(w-b[2]-b[0])*.5;yy=y+3+(step-b[1]-b[3])*.5+i*step
        draw.text((xx,yy),word,fg,font=font)
    return np.array([[x,y+h],[x+w,y+h],[x+w,y],[x,y]],float)/N

def decal(g,c,d,right,up,text,fg=black,bg=paper,vertical=False,lit=False):
    if not text:return
    side=T(right)*d[0]*.5;high=T(up)*d[1]*.5;c=T(c)
    pts=np.array([c-side-high,c+side-high,c+side+high,c-side+high])
    n=unit(np.cross(side,high))
    g.surfaces(pts,[(0,1,2),(0,2,3)],'readout' if lit else 'print',np.tile(n,(4,1)),label(text,fg,bg,vertical))

def shelf(g,x,s):
    rng=random.Random(132+int(g.frame[-1]))
    titles=['建筑速写','数字媒体','色彩','电影语言','材料工艺','线性代数','版式设计','视听基础','英语']
    for j,text in enumerate(titles):
        h=rng.uniform(.19,.279)
        rng.choice(range(10))
        X0=x+s*(.314+.044*j)
        decal(g,(X0,-.2672,1.219+h*.46),(.022,.077),X,Z,text,black,paper,True)
        g.box((X0,-.2665,1.232),(.035,.003,.002),'gold')
        g.box((X0,-.2665,1.237),(.035,.003,.002),'warm')
        g.box((X0,-.2663,1.219+h-.015),(.032,.003,.002),'linen')
        g.box((X0,-.176,1.219+h+.0003),(.031,.167,.0014),'linen')
    # A real mouse seam, scroll wheel and cable socket on the desk.
    g.tube([(x+.153,-.552,.8338),(x+.153,-.531,.8356),(x+.153,-.493,.828)],.0012,'slate',6)
    g.rod((x+.149,-.513,.831),(x+.157,-.513,.831),.006,'rim',12)
    for t in [-.002,.002]:
        g.ring((x+.153+t,-.513,.831),X,.006,.0008,'grey',12)
    g.box((x,-.115,.887),(.038,.032,.042),'milk',.004)
    g.box((x,-.133,.882),(.023,.007,.012),'slate',.002)
    g.rod((x,-.136,.883),(x+.003,-.15,.875),.005,'nickel')
    # Edge stitching, switch and a shallow lip under the task light.
    for k in (-1,1):
        g.box((x+.329*k,-.491,.7937),(.0018,.273,.0017),'stripe')
        g.box((x,-.4865+.132*k,.7936),(.653,.0013,.0012),'stripe')
        g.box((x,-.166+k*.025,1.179),(.798,.007,.022),'nickel',.002)
    g.box((x+.359,-.198,1.18),(.038,.013,.014),'rim',.002)
    g.box((x+.359,-.205,1.18),(.026,.002,.003),'led')
    for i in range(7):
        g.box((x-.59+i*.015,-.281,1.207),(.006,.004,.007),'grain')
    for z in (1.185,1.524,1.863):
        for k in (-1,1):
            g.rod((x+.714*k,-.277,z),(x+.714*k,-.277,z+.016),.0064,'nickel',8)
    g.rod((x-.543,-.42,.989),(x-.543,-.42,.998),.031,'alloy',24)
    for h in (.797,.913,.952):
        g.ring((x-.543,-.42,h),Z,.052,.002,'nickel',20)

def bed_trim(g,s,style):
    for x in [-.493,.988]:
        for z in [1.999,2.334]:
            q=s*x
            g.rod((q,-1.003,z),(q,-1.013,z),.012,'nickel',12)
            g.rod((q,-1.013,z),(q,-1.015,z),.005,'seal',6)
    for u in (.583,.989):
        for j in range(6):
            z=.235+.281*j;y=-1.181+z*.111
            g.rod((-s*u,y-.019,z),(-s*u,y-.031,z),.009,'alloy',10)
    for z in [.891,1.089]:
        g.rod((s*.622,-.704,z),(s*.622,-.734,z),.009,'nickel',11)
    decal(g,(.698*s,-.984,2.111),(.198,.041),X,Z,'公寓生活',black,paper)
    for y in [-.796,-.738]:
        g.tube([(s*.757+.171*math.cos(t),y,2.098+.072*math.sin(t)) for t in np.linspace(0,TAU,29)],.003,'linen',6)

TAU=math.tau
# Both boards use a 61-key ANSI layout. Fractional units keep the letter
# rows staggered and place the space bar under both hands.
LAYOUT=[
    [('Ctrl',1.25),('Sys',1.25),('Alt',1.25),('',6.25),
     ('Alt',1.25),('Fn',1.25),('Menu',1.25),('Ctrl',1.25)],
    [('Shift',2.25),*'ZXCVBNM,./',('Shift',2.75)],
    [('Caps',1.75),*"ASDFGHJKL;'",('Enter',2.25)],
    [('Tab',1.5),*'QWERTYUIOP[]',('\\',1.5)],
    ['Esc',*'1234567890-=',('Back',2.)]
]

@lru_cache(None)
def legend(code,units,fg,bg):
    # Paint the whole top, including the margin under the cap bevel.
    # This avoids a separate rectangular card on each key.
    if not code:units=1.
    w=round(units*72);h=76
    x,y,end=state
    if x+w+12>N:x,y=0,end
    assert y+h+12<=N,('key',code,x,y,h)
    state[:]=[x+w+12,y,max(end,y+h+12)]
    draw.rectangle((x,y,x+w+11,y+h+11),bg)
    x+=6;y+=6
    if code:
        font=ImageFont.truetype('Game/Content/Type/Interface.ttf',32 if len(code)==1 else 24)
        l,u,r,b=font.getbbox(code)
        assert r-l < w-5,(code,r-l,w)
        draw.text((x+(w-l-r)*.5,y+(h-u-b)*.5-2),code,fg,font=font)
    return T((x+.5,y+h-.5))/N,T((w-1,1-h))/N

def keyboard(g,centre,small=False):
    dx,dy,depth=(.02135,.024,.00275) if small else (.02045,.02236,.009)
    cx,cy,cz=centre
    # A continuous dark recess under the rows, not a solid block of white.
    g.box((cx,cy+2*dy,cz-.00026),(dx*15+.002,dy*5+.001,.0011),'ink',.00028)
    count=0
    for j,row in enumerate(LAYOUT):
        cursor=-7.5
        for entry in row:
            code,units=(entry,1.) if type(entry) is str else entry
            x=cx+(cursor+units*.5)*dx;y=cy+j*dy
            cursor+=units
            accent=code in ['Esc','Enter','Back','Shift','Tab','Caps']
            style='ink' if small else 'aqua' if accent else 'mint' if not code else 'frame'
            fg=paper if small else '#18232F'
            bg='#202933' if small else '#61C4B9' if accent else '#A1D2C7' if not code else '#F1F2EE'
            origin,delta=legend(code,units,fg,bg)
            height=depth if small else depth+[.0003,0.,0.,.00036,.00114][j]
            def ring(gap,h):
                a=dx*units/2-gap;b=dy/2-gap
                e=min(.0013,min(a,b)*.35)
                return T([(-a+e,-b,0.),(a-e,-b,0.),(a,-b+e,0.),(a,b-e,0.),
                          (a-e,b,0.),(-a+e,b,0.),(-a,b-e,0.),(-a,-b+e,0.)])+[x,y,cz+h]
            inset=.00115 if small else .00189
            base=ring(.00065,0.)
            edge=ring(inset,height-(.00035 if small else .00084))
            top=ring(inset+(.00035 if small else .00083),height)
            sides=[]
            for i in range(8):
                nxt=(i+1)%8
                for n in (0,8):
                    sides.extend([(i+n,nxt+n,nxt+n+8),(i+n,nxt+n+8,i+n+8)])
            g.surfaces(np.vstack([base,edge,top]),sides,style,shade=.93)
            uv=(top[:,:2]-top[:,:2].min(0))/np.ptp(top[:,:2],axis=0)
            g.surfaces(top,[(0,n,n+1) for n in range(1,7)],'print',np.tile(Z,(8,1)),origin+uv*delta)
            if code in ('F','J'):
                g.box((x,y-.0058,cz+height+.00014),(.0054,.00065,.00047),style,.00017)
            count+=1
        assert cursor==7.5,(row,cursor)
    assert count==61
    if not small:
        for j,k in enumerate(['teal','led','teal']):
            g.box((cx+.131+j*.008,cy+dy*4.773,cz+.00036),(.004,.0017,.0012),k,.00042)
        g.box((cx+.066,cy+.116,cz-.007),(.015,.009,.007),'slate',.0013)
        # The rear edge of the pad is 227 mm from the first row. The lead
        # clears the stitched edge, bends onto the wood and ends in the dock.
        def desk(u,v,z):
            return (cx+u,cy+v,cz+z-.81463)
        for y in (.119,.121,.123):
            g.rod(desk(.066,y,.8076),desk(.066,y+.0013,.8076),.0033,'ink',10)
        g.tube([desk(*p) for p in [
            (.066,.120,.8076),(.066,.129,.8076),(.065,.141,.8031),
            (.061,.154,.7980),(.055,.168,.7955),(.044,.191,.7953),
            (.036,.212,.7969),(.034,.222,.7971),(.032,.227,.7968),
            (.030,.232,.7930),(.027,.238,.7896),(.024,.247,.7876),
            (.022,.258,.7873),(.022,.270,.7877),(.023,.280,.7901),
            (.023,.288,.7941),(.023,.299,.7953)]],.0021,'grey',10)
        g.box(desk(.023,.301,.795),(.0144,.022,.0076),'ink',.0018)
        g.box(desk(.023,.302,.7991),(.007,.002,.0009),'nickel')
        g.box(desk(.023,.322,.7939),(.127,.032,.0176),'slate',.003)
        g.box(desk(.023,.322,.8021),(.122,.026,.002),'nickel',.00085)
        for i in range(4):
            x=.023+.028*(i-1)
            g.box(desk(x,.305,.795),(.016,.003,.006),'ink',.0007)
            if i!=1:g.box(desk(x,.303,.794),(.012,.001,.0019),'blue')
            g.box(desk(x,.314,.8033),(.004,.0014,.0007),'led' if i==1 else 'grey')
        g.tube([desk(*p) for p in [
            (.063,.334,.795),(.064,.346,.7942),(.067,.359,.789),
            (.072,.377,.7876),(.08,.398,.7876),(.092,.421,.7905),
            (.10,.438,.806),(.103,.453,.837),(.103,.47,.859),
            (.103,.484,.859)]],.0027,'ink',8)

def washer_trim(g,x,y,z):
    # Bevels, a recessed gasket, control legends and mode indicator.
    for r,k in [(.243,'nickel'),(.234,'oven'),(.193,'rim'),(.181,'black')]:
        g.ring((x+.375,y,z+.385),X,r,.005 if r>.2 else .003,k,48)
    g.box((x+.361,y,z+.771),(.071,.548,.103),'oven',.008)
    g.rod((x+.393,y,z+.774),(x+.413,y,z+.774),.032,'nickel',32)
    g.rod((x+.412,y,z+.774),(x+.417,y,z+.774),.026,'washgrey',24)
    g.box((x+.419,y,z+.794),(.004,.004,.013),'key')
    decal(g,(x+.3973,y-.161,z+.772),(.092,.043),Y,Z,'00:45',lamp,black,lit=True)
    decal(g,(x+.3973,y+.144,z+.774),(.148,.033),Y,Z,'预约 洗涤 漂洗',paper,black)
    for i in range(14):
        t=(i-6.5)*.361
        g.rod((x+.397,y+.043*math.sin(t),z+.774+.043*math.cos(t)),
              (x+.4,y+.043*math.sin(t),z+.774+.043*math.cos(t)),.00189,'led' if i==6 else 'enamel',5)
    for c in (-1,1):
        for j in range(3):
            x1=x+.331;y1=y-.223+.014*j
            g.box((x1,y1+c*.024,z+.073),(.003,.006,.029),'rim')
    g.box((x+.353,y+.233,z+.379),(.052,.046,.161),'nickel',.012)
    g.box((x+.383,y+.235,z+.379),(.019,.033,.131),'rim',.009)

def store_prints():sheet.save(BUR/'T_HomePrint.png',compress_level=3)
