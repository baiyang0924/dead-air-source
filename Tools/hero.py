"""Close-range player art for DEAD AIR. Generated geometry is part of the
skinned body or its existing equipment sockets. The campus remains untouched.
To rebuild this pass, run Tools/hero.py then Tools/bake.ps1 Hero.
"""
import math, json
from functools import lru_cache
import numpy as np
import trimesh
from PIL import Image,ImageDraw,ImageFont
from scipy import ndimage as nd
from fieldart import spec, cache, finish, tex
from detail import Rig
TAU=math.tau
VIS,SEAL,STEEL,FOG,NYL,TAN,IND,EDGE,VENT,MARK,BRONZE=['I_H_'+n for n in (
    'Glass','Rubber','Gunmetal','Porcelain','Webbing','Strap','Signal','Edge','Vents','Stencil','Copper')]
@lru_cache(None)
def paint(key):
    colours={
        VIS:((41,89,100),.144,.52),
        SEAL:((36,38,37),.673,.03),STEEL:((62,66,65),.414,.67),
        FOG:((203,202,175),.46,.19),NYL:((88,91,74),.81,.01),
        TAN:((137,126,93),.76,.02),IND:((232,100,29),.57,.05),
        EDGE:((142,139,126),.371,.83),VENT:((36,38,38),.51,.39),
        MARK:((46,50,47),.61,.15),BRONZE:((155,117,69),.406,.67)}
    col,r,m=colours[key]
    size=512
    state=np.random.default_rng(1731+sum(map(ord,key)))
    xy=np.indices((size,size),dtype='f4')
    y,x=xy
    def field(rad):
        t=state.normal(0.,1.,x.shape).astype('f4')
        if rad:t=nd.gaussian_filter(t,rad,mode='wrap')
        return t/t.std()
    grain=field(0);small=field(.84);large=field(8)
    thread=(np.sin(.25*np.pi*x+.25*np.pi*y)*np.cos(.5*np.pi*y)+.43*np.sin(.5*np.pi*x))
    w=.032*grain+.055*small+.047*large
    relief=.019*grain+.056*small+.12*large
    if key in (NYL,TAN):
        w+=.09*thread+.047*np.sin(.5*np.pi*x)
        relief+=.122*thread
    if key in (STEEL,EDGE,BRONZE):
        scratches=nd.gaussian_filter(field(0),(.72,9.31),mode='wrap')
        lines=scratches>2.45*scratches.std()
        w+=lines*.32;relief-=.14*lines
    if key==VENT:
        cells=np.hypot((x+((y//16)%2)*8)%16-8,y%16-8)
        w-=np.clip(5.-cells,0.,1.)*.94
        relief-=np.clip(6.7-cells,0.,3.)*.85
    if key==VIS:w*=.071;relief*=.029
    albedo=(1+w[:,:,None])*np.array(col)
    if key==MARK:
        plate=Image.new('L',(size,size));draw=ImageDraw.Draw(plate)
        font=ImageFont.load_default(size=79)
        mark=ImageFont.load_default(size=132)
        draw.rounded_rectangle((9,9,501,501),24,outline=210,width=6)
        draw.text((31,11),'DA / 04',fill=238,font=mark,stroke_width=1)
        draw.text((30,159),'D  E  A  D',fill=217,font=font)
        draw.text((30,241),'A  I  R   +',fill=221,font=font)
        for i in range(36):
            x0=37+i*12;h=18+93*math.exp(-((i-20)/9)**2)*abs(math.sin(i*1.89))
            draw.rectangle((x0,403-h*.5,x0+6,403+h*.5),fill=230)
        a=np.array(plate)/255.
        relief+=a*.38
        albedo+=a[:,:,None]*np.array([166,150,120])
    dy,dx=np.gradient(relief)
    nm=np.stack([-dx,dy,np.ones_like(dx)],axis=2)
    nm/=np.linalg.norm(nm,axis=-1,keepdims=True)
    pack=np.stack([.92+.035*large,r+w*.18+grain*.016,m+.011*large],axis=2)
    enc=lambda p:Image.fromarray(np.clip(p,0,255).astype('u1'))
    maps=[]
    for a,t in [(albedo,'D'),(127.5+127.4*nm,'N'),(255.*pack,'P')]:
        maps.append(tex(enc(a),t,'T_H_'+key[4:]+'_'+t))
    spec['materials'][key]=maps
    return key

def grid(g,rows,key,closed=False):
    r=np.asarray(rows);h,w,_=r.shape
    ix=np.arange(h*w).reshape(h,w)
    aa=ix[:-1];bb=ix[1:]
    a,b,c,d=aa,np.roll(aa,-1,1),np.roll(bb,-1,1),bb
    faces=np.stack([a,b,c,a,c,d],axis=2)
    if not closed:faces=faces[:,:-1]
    g.add(trimesh.Trimesh(r.reshape(-1,3),faces.reshape(-1,3),process=False),key,smooth=True)

def pipe(g,p,r,key,loop=False,steps=7):
    p=np.asarray(p,dtype=float)
    tangent=np.roll(p,-1,0)-np.roll(p,1,0)
    if not loop:tangent[0]=p[1]-p[0];tangent[-1]=p[-1]-p[-2]
    tangent/=np.maximum(1e-7,np.linalg.norm(tangent,axis=-1,keepdims=True))
    e=np.eye(3)[np.argmin(np.abs(tangent[0]))];circles=[]
    for center,t in zip(p,tangent):
        e=e-t*np.dot(e,t)
        e/=max(1e-7,np.linalg.norm(e))
        normal=np.cross(t,e)
        circles.append([center+(e*math.cos(j*TAU/steps)+normal*math.sin(j*TAU/steps))*r for j in range(steps)])
    if loop:circles.append(circles[0])
    grid(g,circles,key,True)

def badge(g,at,side,up):
    p=np.asarray(at);d=np.asarray(side)*.5;u=np.asarray(up)*.5
    v=np.array([p-d-u,p+d-u,p+d+u,p-d+u])
    n=np.cross(d,u);n/=np.linalg.norm(n)
    j=np.zeros((4,4));j[:,0]=g.bone or 0
    w=np.zeros_like(j);w[:,0]=1.
    g.mesh.add(paint(MARK),v,np.tile(n,(4,1)),np.array([[.998,.998],[.002,.998],[.002,.002],[.998,.002]]),
        np.array([[0,2,1],[0,3,2]]),j,w)

def tailor(mesh,label,source,faces):
    """Refine the three fabric sections. Weld position and skin at UV seams,
    keep both sets of UVs, use the common tangent planes to round the silhouette.
    Do not round the hard parts of the helmet, radio, boots or plates."""
    unique,f=np.unique(faces.ravel(),return_inverse=True)
    f=f.reshape(-1,3)
    v=source[unique].astype('f8')
    def unit(row):
        return row/np.maximum(1.e-9,np.linalg.norm(row,axis=-1,keepdims=True))
    # Save vertex normals at coincident seam positions for both edge charts.
    p,ix,group=np.unique(v[:,:3].round(4),axis=0,return_index=True,return_inverse=True)
    group=group.ravel()
    def average(pos,tri,g):
        a,b,c=pos[tri].transpose(1,0,2)
        face=-unit(np.cross(b-a,c-a))
        normals=np.zeros((g.max()+1,3))
        for side in range(3):
            org,left,right=pos[np.roll(tri,-side,axis=1)].transpose(1,0,2)
            weight=np.arccos(np.clip((unit(left-org)*unit(right-org)).sum(1),-1.,1.))
            np.add.at(normals,g[tri[:,side]],face*weight[:,None])
        return unit(normals)[g]
    n=average(v[:,:3],f,group)
    # Winding in the interchange is reversed for UE's coordinate system.
    if np.median((n*v[:,3:6]).sum(1))<0:n=-n
    n=np.where((n*n).sum(1,keepdims=True)>.25,n,v[:,3:6])
    e,rev=np.unique(np.sort(np.stack([f,np.roll(f,-1,axis=1)],axis=2).reshape(-1,2),axis=1),axis=0,return_inverse=True)
    a,b=e.T
    left,right=v[a,:3],v[b,:3]
    edge=right-left
    def proj(dir):return (dir*edge).sum(1,keepdims=True)*dir
    bend=(proj(n[b])-proj(n[a]))*.109
    # Avoid inflating the inside of fingers or long diagonal edges.
    bend*=np.minimum(1.,.291/np.maximum(1e-8,np.linalg.norm(bend,axis=1,keepdims=True)))
    mid=.5*(v[a]+v[b])
    mid[:,:3]=(left+right)*.5+bend
    mid[:,3:6]=unit(n[a]+n[b])
    mid[:,3:6]=np.where(np.linalg.norm(mid[:,3:6],axis=1,keepdims=True)>.9,mid[:,3:6],n[a])
    v[:,3:6]=unit(.26*v[:,3:6]+.74*n)
    weights=np.zeros((len(e),len(mesh.bones)))
    for j in (a,b):np.add.at(weights,(np.arange(len(e))[:,None],v[j,8:12].astype(int)),v[j,12:])
    top=np.argsort(-weights,axis=1,kind='stable')[:,:4]
    fit=np.take_along_axis(weights,top,axis=1)
    mid[:,8:12]=top
    mid[:,12:]=fit/np.maximum(.0001,fit.sum(1,keepdims=True))
    i,j,k=f.T
    u,w,r=rev.reshape(-1,3).T+len(v)
    tris=np.vstack([np.stack(x,axis=1) for x in ((i,u,r),(j,w,u),(k,r,w),(u,w,r))])
    v=np.vstack([v,mid])
    assert np.allclose(v[:,12:].sum(1),1.,atol=.002)
    mesh.add(label,v[:,:3],v[:,3:6],v[:,6:8],tris,v[:,8:12],v[:,12:])

def collar(mesh):
    # A folded neck gaiter over the low-detail edge of the jacket. Each
    # ring falls toward the zip in front. The upper half follows the neck.
    def at(a,t):
        x=math.cos(a);y=math.sin(a)
        v=t*3.62-.36*math.sin(a+.83)+.12*math.sin(a*3.9)
        crimp=.63*math.sin(v*TAU)-.19*math.cos(v*TAU*2)+.086*math.sin(23*a+.18*v)
        length=14.66-4.43*t+crimp
        width=12.41-2.72*t+crimp*.88
        h=144.1+12.4*t-(2.96-1.06*t)*x+1.56*math.sin(2*a+t*1.53)+.51*math.cos(4*a-.6)
        return [length*x+.14+1.66*max(x,0)**2,width*y,h]
    m=64;n=33
    p=np.array([[at(a,t) for a in np.linspace(0,TAU,m+1)] for t in np.linspace(0,1,n)])
    u=np.arange((m+1)*n).reshape(n,m+1)[:-1,:-1]
    f=np.stack([u,u+m+2,u+1,u,u+m+1,u+m+2],axis=2).reshape(-1,3)
    du=np.roll(p[:,:-1],-1,1)-np.roll(p[:,:-1],1,1)
    normal=np.cross(np.concatenate([du,du[:,:1]],axis=1),np.gradient(p,axis=0))
    normal/=np.linalg.norm(normal,axis=2,keepdims=True)
    y,x=np.indices(p.shape[:2])
    uv=np.stack([x*4./m,(n-y)*1./n],axis=2).reshape(-1,2)
    j=np.zeros((p.size//3,4))
    w=np.zeros_like(j)
    j[:,0]=4;j[:,1]=5
    w[:,1]=np.clip((y.reshape(-1)-8)/24,0,1)*.87
    w[:,0]=1-w[:,1]
    mesh.add(paint(NYL),p.reshape(-1,3),normal.reshape(-1,3),uv,f,j,w)
    # Lock-stitching, PTT coil and a pair of rubberised keeper bands.
    g=Rig(mesh,bone=4)
    for h in (.033,.077):
        pipe(g,[at(a,h) for a in np.linspace(0,TAU,59)],.089,NYL,False,5)
    path=[]
    for v in np.linspace(0,1,104):
        path.append([15.71-4.32*v*v+.41*math.cos(v*TAU*11),-11.73-.47*math.sin(v*TAU*11),142.+7.6*v])
    pipe(g,path,.144,SEAL,False,6)
    for p in [path[0],path[-1]]:
        d=np.array(p)
        g.rod(d-[0,0,.54],d+[0,0,.54],.51,STEEL,12)

def crown(g):
    # Match the cloth panels to the rounded shell built in detail. The seam
    # line covers the chart break, and the hook-and-loop patch bends around
    # the helmet rather than protruding as a solid tile.
    def shell(a,t,lift=0.):
        h=169.8+math.cos(a)*3.5+math.exp(-(math.cos(a)*3.4)**2)*1.8
        c=math.cos(t)
        q=math.sin(t)
        return np.array([((12.95+lift)*math.cos(a)-.8)*c,
                         (10.54+lift)*math.sin(a)*c,h+(183.95-h+lift)*q])
    for a in np.arange(8)*TAU/8:
        pipe(g,[shell(a,t,.017) for t in np.linspace(.023,1.465,22)],.083,NYL,False,5)
    pipe(g,[shell(a,.091,.06) for a in np.arange(64)*TAU/64],.091,TAN,True,5)
    for s in (-1,1):
        def patch(u,v,r):
            return shell(s*math.pi*.505+u*.432,.722+.297*v,r)
        us=np.linspace(-1.,1.,11)
        vs=np.linspace(-1.,1.,7)
        grid(g,[[patch(u,v,.136) for u in us] for v in vs],TAN)
        for n in (-1.,1.):
            pipe(g,[patch(u,n,.121) for u in us],.095,NYL)
            pipe(g,[patch(n,v,.121) for v in vs],.095,NYL)
            for i in range(10):
                pipe(g,[patch(-.938+i*.189+j,.879*n,.154) for j in (0.,.112)],.039,NYL,False,4)
            for i in range(6):
                pipe(g,[patch(.925*n,-.821+i*.30+j,.151) for j in (0.,.143)],.038,NYL,False,4)
        # Parallel retention leads conform to the changing curvature.
        knots=[(.298,.393),(.51,.776),(.716,.964),(1.09,1.107),
               (1.58,1.129),(1.93,1.084),(2.27,.961),(2.7,.74),(2.92,.343)]
        points=np.array(knots)
        def path(t):
            a,e=np.interp(t,range(len(points)),points[:,0]),np.interp(t,range(len(points)),points[:,1])
            return shell(s*a,e,.125)
        pipe(g,[path(t) for t in np.linspace(0.,8.,38)],.177,SEAL,False,8)
        for i in [1.08,3.02,5.16,6.96]:
            a=np.interp(i,range(len(points)),points[:,0])
            e=np.interp(i,range(len(points)),points[:,1])
            grid(g,[[shell(s*a+u,e+v,.15+.24*math.exp(-(v/.066)**2)) for u in (-.054,.054)]
                    for v in np.linspace(-.126,.126,7)],NYL)
    # The front mount is seated on a canvas welt.
    pipe(g,[shell(a,.101,.16) for a in np.linspace(-.53,.53,18)],.156,SEAL)
    for s in (-1,1):
        for a in [.34,.435,.529]:
            p=shell(s*a,.106,.295)
            g.rod(p,p+[.185,0,0],.122,BRONZE,8)

def head(mesh):
    g=Rig(mesh,bone=6)
    crown(g)
    # A continuous curved shield with a sprung brow, nasal cutout,
    # lower seal, brass catch and an independently bevelled perimeter.
    def shield(u,v):
        y=u*9.9
        top=173.19-.65*u**4
        bottom=166.34+.58*u*u+2.34*math.exp(-(.49*y)**2)
        z=bottom+(top-bottom)*v
        x=15.54-6.02*u*u-.36*u**4-.081*(z-170.)**2
        return np.array((x,y,z))
    vs=np.linspace(0,1,12)
    us=np.linspace(-1,1,33)
    grid(g,[[shield(u,v) for u in us] for v in vs],VIS)
    edge=[shield(u,0) for u in us]+[shield(1,v) for v in vs[1:-1]]
    edge+=[shield(u,1) for u in us[::-1]]+[shield(-1,v) for v in vs[-2:0:-1]]
    pipe(g,edge,.401,SEAL,True)
    pipe(g,[q+[.33,0,0] for q in edge],.116,STEEL,True)
    rear=[q+[-2,-q[1]*.047,.05] for q in edge]
    grid(g,[rear,edge],SEAL,True)
    pipe(g,[shield(u,1)+[.08,0,.28] for u in us],.29,NYL)
    for s in (-1,1):
        g.box((7.58,s*9.41,170.14),(4.34,1.43,4.33),SEAL,(0,0,-32*s),.61)
        g.box((7.81,s*10.17,170.24),(2.71,.49,3.17),STEEL,(0,0,-32*s),.21)
        g.box((8.31,s*10.07,170.36),(.34,.54,2.57),IND,(0,0,-32*s),.074)
        for h in (-1,1):
            g.rod((8.1,s*10.08,170.+h),(8.1,s*10.96,170.+h),.256,EDGE,8)
            g.rod((8.1,s*10.93,170.+h),(8.1,s*10.98,170.+h),.128,SEAL,6)
        # Solid fastener, two straps, ribbing and worn rim on the headset.
        g.box((.67,s*11.67,164.47),(5.72,2.97,8.3),NYL,(0,-11,0),1.1)
        g.box((.74,s*13.19,164.64),(4.91,1.01,6.59),SEAL,(0,-11,0),.48)
        for j in range(5):
            g.box((.84+j*.119,s*13.78,165.91-j*.57),(3.54,.24,.18),STEEL,(0,-11,0),.073)
        # The bail plugs into a circular boss at each end. The microphone
        # cable below it is swept continuously from headset to face guard.
        pipe(g,[(-2.7,10*s,173.62),(-2.94,11.77*s,172.51),(-2.96,12.51*s,171.37),
              (-2.73,13.42*s,167.92),(-2.21,13.86*s,165.83),(-1.31,13.87*s,164.41)],.175,STEEL)
        pipe(g,[(2.76,10*s,173.64),(3.1,11.5*s,172.46),(3.53,12.67*s,169.34),
              (3.43,13.41*s,166.83),(2.69,13.78*s,164.95)],.179,STEEL)
        for x,z in [(-1.31,164.41),(2.69,164.95)]:
            for radius,dist,key in [(.63,13.934,SEAL),(.482,14.077,STEEL),(.267,14.124,EDGE),(.132,14.15,SEAL)]:
                g.rod((x,13.17*s,z),(x,dist*s,z),radius,key,6 if radius<.2 else 16)
        for dx in (-.68,0,.68):
            g.box((.93+dx,13.756*s,162.64),(.424,.29,.53),IND if dx==0 else EDGE,(0,-11,0),.082)
        # A foam pad covers the skin behind the goggle buckle.
        g.box((5.3,9.27*s,166.64),(6.61,1.47,6.22),NYL,(0,-4,-13*s),.62)
        for z in [166.85,167.44]:
            pipe(g,[(3.14,s*10.71,z-.39),(5.98,10.12*s,z),(7.26,9.64*s,z+.42)],.107,SEAL,False,6)
        for i in range(5):
            g.box((-3.96+i*1.44,10.46*s,175.13),(1.08,.95,.97),STEEL,(10*s,0,0),.152)
    # A cloth-backed chin guard, with a perforated central insert and
    # two raised vents fitted to the actual balaclava silhouette.
    def mask(u,v):
        y=u*(8.52+v*1.19)
        z=156.55+2.4*u*u+v*(10.24-1.8*u*u+1.92*math.exp(-(.48*y)**2))
        x=16.37-7.64*u*u-.29*u**4-1.87*(1.-v)**4-.62*v**4
        return np.array([x,y,z])
    grid(g,[[mask(u,v) for u in us] for v in vs],SEAL)
    for v in (0.,.97):
        pipe(g,[mask(u,v) for u in us],.315,NYL)
    # Each vent follows the cheek profile all the way to its ends.
    # Flanges lie below the shell so there are no open edges in profile.
    def inset(low,high,z0,z1,k,depth):
        uu=np.linspace(low,high,11)
        land=[(z0-.019,-.07),(z0,depth*.68),(z0+.006,depth),
              (z1-.006,depth),(z1,depth*.69),(z1+.019,-.07)]
        def at(u,v,offset):
            return mask(u,v)+[offset*(1.-.59*abs(u)),offset*u*1.45,0]
        grid(g,[[at(u,v,d if j not in (0,10) else -.07) for j,u in enumerate(uu)] for v,d in land],k)
    grid(g,[[mask(u,v)+[.097,0,0] for u in np.linspace(-.266,.266,13)] for v in np.linspace(.166,.73,10)],VENT)
    for s in (-1,1):
        pipe(g,[mask(s*(.247+.064*v),v)+[.103,0,0] for v in vs],.173,STEEL)
        pipe(g,[mask(s*(.59+.206*v),v)+[.111,0,0] for v in vs],.219,TAN)
        for i in range(5):
            t=.244+i*.098
            ends=sorted([s*(.251+.048*t),s*(.594+.12*t)])
            inset(*ends,t,t+.036,STEEL,.26)
        for i in range(8):
            t=.08+.103*i
            pipe(g,[mask((.74+v*.119)*s,v)+[.073,.04*s,0] for v in (t,t+.056)],.046,TAN,False,4)
        # Mount the fastener on the moulded surface.
        pt=mask(.28*s,.091)
        g.rod(pt-[.27,0,0],pt+[.34,.13*s,0],.254,EDGE,10)
        g.rod(pt+[.28,.1*s,0],pt+[.349,.135*s,0],.101,SEAL,6)
        pipe(g,[(8.3,10*s,165.27),(6.3,10.46*s,164.61),(3.21,11.18*s,163.54)],.47,NYL)
    for k in range(3):
        t=.31+k*.093
        inset(-.277,.277,t,t+.029,STEEL,.299)
    inset(-.181,.181,.836,.876,STEEL,.31)
    inset(-.07,.07,.843,.869,IND,.37)
    # Articulated bracket and embossed unit marking on the brow.
    g.box((12.29,0,177.07),(1.57,5.82,5.47),NYL,(0,-16,0),.44)
    g.box((13.05,0,177.36),(1.76,4.12,4.75),SEAL,(0,-16,0),.38)
    for s in (-1,1):
        g.rod((13.07,2.26*s,175.44),(13.77,2.26*s,175.44),.324,EDGE,8)
        g.rod((13.67,2.26*s,175.44),(13.82,2.26*s,175.44),.157,SEAL,6)
        g.box((13.19,2.05*s,178.24),(.88,.8,2.21),STEEL,(0,-14,0),.19)
    badge(g,(14.139,0,177.14),(0,3.36,0),(-.94,0,3.37))
    chest=Rig(mesh,bone=4)
    chest.box((16.24,-1.1,141.69),(1.84,10.91,5.23),SEAL,(0,-16,0),.56)
    badge(chest,(17.42,-2.88,141.74),(0,4.39,0),(-1.24,0,4.35))
    for i in range(4):
        chest.box((17.48-.24*i,1.83,140.42+i*.88),(.42,3.33,.34),TAN if i!=1 else IND,(0,-15,0),.084)
    for s in (-1,1):
        chest.box((14.42,10.16*s,143.24),(2.11,4.12,6.17),NYL,(0,-19,-8*s),.52)
        chest.box((15.45,10.31*s,143.21),(1.14,4.44,3.61),STEEL,(0,-19,-8*s),.35)
        chest.box((15.91,10.31*s,143.19),(.77,3.24,2.37),SEAL,(0,-19,-8*s),.25)
        for h in (-.77,.77):chest.rod((16.,10.41*s+h,142.83),(16.7,10.41*s+h,142.83),.22,EDGE,8)
        pipe(chest,[(7.,10*s,149.74),(12.31,9.84*s,147.17),(14.97,9.59*s,144.2),(16.52,10.04*s,138.41),
            (16.82,10.73*s,134.66),(17.81,7.27*s,130.46)],.296,SEAL)

def receiver(mesh):
    g=Rig(mesh)
    # Thin bevelled covers and a small identification plate on the
    # hero prop are visible at hip height, without changing sight clearance.
    for s in (-1,1):
        g.box((20.38,2.73*s,5.18),(5.61,.75,3.44),NYL,bevel=.27)
        for i in range(7):g.box((18.23+i*.694,s*3.14,5.21),(.226,.31,2.98),SEAL,bevel=.079)
        for x in (17.39,23.17):
            g.rod((x,s*2.27,5.17),(x,s*3.21,5.17),.455,STEEL,16)
            g.rod((x,s*3.21,5.17),(x,s*3.31,5.17),.308,EDGE,12)
            g.rod((x,s*3.31,5.17),(x,s*3.39,5.17),.176,SEAL,6)
        for i in range(4):
            g.box((.02+i*.767,s*1.49,6.28),(.341,.305,1.47),STEEL,(0,19,0),.107)
        g.rod((-.37,1.19*s,3.89),(-.37,1.88*s,3.89),.56,STEEL,18)
        g.rod((-.37,1.86*s,3.89),(-.37,2.02*s,3.89),.359,EDGE,12)
        g.rod((-.37,2.01*s,3.89),(-.37,2.08*s,3.89),.206,SEAL,6)
        g.box((-1.64,1.18*s,7.75),(1.43,2.11,.71),STEEL,bevel=.206)
        for j in range(6):g.box((-2.362,s*(.43+j*.295),7.71),(.131,.096,.47),EDGE,bevel=.04)
        g.box((2.86,1.59*s,4.11),(4.22,.45,2.72),SEAL,bevel=.133)
        badge(g,(2.81,1.84*s,4.11),(-2.36*s,0,0),(0,0,2.37))
        for j in range(3):g.box((.213,1.309*s,7.2-.18*j),(.35,.267,.124),IND if j==0 else TAN)
    g.box((-.69,0,7.49),(1.27,2.74,.964),SEAL,bevel=.207)
    g.rod((-.48,0,7.7),(-.48,0,8.07),.379,EDGE,16)
    g.rod((-.48,0,8.07),(-.48,0,8.12),.238,SEAL,6)
    for j in range(3):g.box((-1.39,j*.263-.263,7.56),(.14,.139,.32),FOG)
    for i in range(8):
        g.box((19.3+i*1.78,-.02,8.295),(.25,.75,.043),TAN if i!=3 else IND)
    for p in (37.,38.5,39.67):
        g.roll((p,0,4.91),1.188,.112,(0,90,0),STEEL,18)

def optic(mesh):
    g=Rig(mesh)
    # Protective hood, machined edges, retained cap, bolt heads, chipped
    # paint and a slotted dial. Leave the centre optically clear.
    for x,r,w,k in [(-3.913,1.51,.142,STEEL),(-3.989,1.356,.052,BRONZE),
                    (-3.951,1.327,.042,EDGE),(-3.4,1.64,.084,NYL),
                    (3.82,1.632,.121,STEEL),(3.20,1.68,.105,SEAL)]:
        g.roll((x,0,0),r,w,(0,90,0),k,40)
    for j in range(36):
        a=TAU*j/36
        y,z=1.54*math.sin(a),1.54*math.cos(a)
        g.box((-4.035,y,z),(.073,.051,.18 if j%3==0 else .108),
              IND if j==0 else FOG if j%3==0 else STEEL,(-360*j/36,0,0))
    g.rod((-1.87,0,2.31),(-1.87,0,2.861),.895,STEEL,28)
    g.roll((-1.87,0,2.74),.893,.081,(0,0,0),EDGE,30)
    for i in range(24):
        a=i*TAU/24
        x,y=-1.87+.897*math.cos(a),.897*math.sin(a)
        g.box((x,y,2.5),(.144,.11,.39),SEAL,(0,0,i*15))
    g.box((-1.87,0,2.878),(1.23,.137,.074),SEAL,(0,0,27))
    g.box((-2.92,0,2.49),(.38,.137,.42),IND,bevel=.046)
    for s in (-1,1):
        g.box((-.61,1.489*s,-1.67),(4.37,.791,1.18),NYL,bevel=.168)
        for j in (-1.96,.74):
            g.rod((j,1.65*s,-1.65),(j,2.12*s,-1.65),.451,STEEL,14)
            g.rod((j,2.12*s,-1.65),(j,2.17*s,-1.65),.271,EDGE,7)
            g.rod((j,2.17*s,-1.65),(j,2.23*s,-1.65),.155,SEAL,6)
    g.box((-3.1,-1.46,-.19),(.61,.388,.831),SEAL,bevel=.11)
    pipe(g,[(-3.11,-1.5,-.28),(-3.7,-1.79,-.71),(-3.13,-1.94,-1.79),
            (-2.85,-2.01,-1.88),(-2.08,-2.09,-1.57)],.053,STEEL,steps=6)

def armband(mesh):
    # Soft curved cuff hugging this pose. The strap and dial travel with
    # the hand as a single mesh, so they do not drift under recoil.
    g=Rig(mesh)
    fore=np.array([.825,.541,.157]);fore/=np.linalg.norm(fore)
    left=np.cross([0.,0.,1.],fore);left/=np.linalg.norm(left)
    up=np.cross(fore,left)
    n=up*.888-left*.46;n/=np.linalg.norm(n)
    h=np.cross(n,fore)
    origin=np.array([15.86,-8.79,.03])+1.22*left-.69*up
    # Compress just the cloth underneath the curved strap. The posed
    # fingers and endpoints stay exactly on the original grip markers.
    for v,_ in mesh.parts:
        d=v[:,:3]-origin
        t=d@fore
        span=np.column_stack([d@left,d@up])
        amount=np.clip((4.37-abs(t))/2.59,0.,1.)
        bound=3.815-.113*t
        shrink=np.minimum(1.,bound/np.maximum(np.linalg.norm(span,axis=1),.01))
        v[:,:3]+=(shrink-1.)[:,None]*amount[:,None]*(span@np.stack([left,up]))
    def circle(at,rad,steps):
        return [at+rad*(fore*math.sin(t*TAU/steps)+h*math.cos(t*TAU/steps)) for t in range(steps)]
    def band(t,r):
        return [origin+t*fore+(np.cos(a)*left+np.sin(a)*up)*(4.061-.116*t)*r for a in np.linspace(0,TAU,40,endpoint=False)]
    grid(g,[band(x,r) for x,r in ((-1.88,.79),(-1.84,1.),(-1.42,1.073),(1.38,1.038),(1.76,1.),(1.85,.77))],NYL,True)
    for t in [-1.48,1.48]:pipe(g,band(t,1.067),.103,TAN,True,5)
    center=origin+4.44*n
    for z0,z1,r,key in [(-1.3,.14,2.32,SEAL),(.14,.39,2.25,STEEL),(.39,.49,1.89,SEAL)]:
        g.rod(center+n*z0,center+n*z1,r,key,36)
    pipe(g,circle(center+n*.395,1.945,38),.091,BRONZE,True,6)
    for i in range(36):
        a=i*TAU/36
        d=h*math.cos(a)+fore*math.sin(a)
        base=center+n*.53
        g.rod(base+d*(1.49 if i%3==0 else 1.67),base+d*1.824,.056 if i%3==0 else .029,IND if i==9 else FOG,5)
    for a,l,w,k in [(3.49,.971,.079,FOG),(1.14,1.432,.071,FOG),(2.38,1.65,.047,IND)]:
        d=h*math.cos(a)+fore*math.sin(a)
        g.rod(center+n*.55-d*.31,center+n*.568+d*l,w,k,7)
    g.rod(center+n*.537,center+n*.675,.134,IND,10)

def gloves(mesh):
    # Retain every posed fingertip, seam vertex and skin weight. Paint the
    # curved fingers in bind pose, keeping L/R hands on matching charts.
    key='I_H_Glove'
    new=[]
    for i,(v,f) in enumerate(mesh.parts):
        if mesh.materials[int(f[0,3])]!='I_soldier_tac_4':continue
        ids=f[:,:3].astype('i4')-int(f[:,:3].min())
        assert ids.min()==0 and ids.max()<len(v)
        x,y,z=v[:,:3].T
        y=abs(y)
        keep=((y>38.)&(z<109.5))[ids].all(axis=1)
        assert np.count_nonzero(keep)>2000
        u=(x+.25*(z-95)-.06*(y-47)-1.6)/17.4
        w=(110.-z+.072*(y-48))/28
        uv=np.column_stack([.056+.899*u,.034+.94*w])
        assert (uv[ids[keep]]>=0).all() and (uv[ids[keep]]<=1).all()
        mesh.parts[i]=(v,f[~keep])
        new.append((v,uv,ids[keep]))
    assert len(new)==1
    for v,uv,faces in new:
        mesh.add(key,v[:,:3],v[:,3:6],uv,faces,v[:,8:12],v[:,12:])
    n=1024
    rng=np.random.default_rng(358341)
    y,x=np.indices((n,n),dtype='f4')/n
    x=(x-.056)/.899;y=(y-.034)/.94
    def field(s):
        a=nd.gaussian_filter(rng.normal(0.,1.,x.shape).astype('f4'),s)
        return a/max(1e-6,a.std())
    grain=field(.46);hide=field(2.3);dirt=field(23.)
    weave=np.sin(232*x*TAU)*np.cos(181*y*TAU)
    def ramp(z):return np.clip(z,0.,1.)
    cuff=ramp((.267-y+.011*np.sin(22*x))*400)
    palm=ramp((y-.39+.107*np.sin(4*x))*20.)*(1.-cuff)
    # Reinforcement over each knuckle, gussets and the opposed thumb.
    patch=np.zeros_like(x)
    rib=patch.copy()
    seam=patch.copy()
    for c,d,lean in ((.24,.51,-.35),(.405,.505,-.19),(.55,.488,-.19),(.689,.47,.068),(.866,.52,1.04)):
        h=y-d
        u=x-c-lean*h
        r=((abs(u)/.063)**3.+(abs(h)/.078)**3.)**(1/3)
        patch=np.maximum(patch,ramp((1.-r)*16))
        sew=ramp(1.-abs(r-1.086)*11.)*(.45+.54*(np.cos(np.arctan2(h,u)*32)>.05))
        seam=np.maximum(seam,sew)
        edge=ramp((.051-abs(u))*221.)*ramp((.046-abs(h-.142))*144.)
        rib=np.maximum(rib,edge*ramp(.54+1.11*np.cos(h*TAU*42)))
    closure=ramp((.041-abs(y-.16+.019*np.sin(9*x)))*185.)
    binding=ramp((.007-abs(y-.223+.019*np.sin(9*x)))*260.)
    rubber=ramp(patch+.91*rib+.89*closure)
    seam+=binding
    value=1.+.095*grain+.051*hide+.084*dirt
    value+=weave*.12*(1.-palm)+.74*seam
    rgb=np.array([110.,94.,67.])-(.56*cuff+.29*palm)[:,:,None]*[47.,41.,19.]
    rgb=rgb*(1.-rubber[:,:,None])+rubber[:,:,None]*np.array([41.,43.,39.])
    rgb*=value[:,:,None]
    side=np.hypot((x*94)%1.-.5,(y*163)%1.-.5)
    grip=ramp((.35-side)*18.)*ramp((y-.69)*54.)
    rgb*=1.-.34*grip[:,:,None]
    skin=.047*grain+.105*hide+.102*weave*(1.-palm)
    surface=skin+1.83*nd.gaussian_filter(patch,2.1)+.36*seam+.66*rib+closure+.17*grip
    dy,dx=np.gradient(surface)
    nm=np.stack([-dx,dy,np.ones_like(dx)],2)
    nm/=np.linalg.norm(nm,axis=2,keepdims=True)
    masks=np.stack([.97+.021*hide,.794-.21*rubber+.057*grain+.018*dirt,.013+.006*grain],2)
    spec['materials'][key]=[tex(Image.fromarray(np.uint8(np.clip(a,0,255))),t,'T_H_Glove_'+t) for a,t in
         [(rgb,'D'),(127.5+127.45*nm,'N'),(255*masks,'P')]]

def reinforcements(mesh):
    """Raised fabric fitted to the garment triangles in the bind pose.
    Use the same four skin weights as the sleeve at each sample. A rigid
    elbow attachment opens up at the inside of a deep radio gesture."""
    def unit(v):
        return v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),1.e-8)
    def cloth(label,center,front,up):
        v,f=next((v,f) for v,f in mesh.parts if mesh.materials[f[0,3]]==label)
        tri=f[:,:3].astype(int)-int(f[:,:3].min())
        up=unit(up)
        side=unit(np.cross(up,front))
        frame=np.stack([np.cross(side,up),side,up])
        xyz=(v[:,:3]-center)@frame.T
        tri=tri[(np.linalg.norm(xyz[tri],axis=2)<20).any(1)]
        p,q,r=xyz[tri].transpose(1,0,2)
        a,b=q-p,r-p
        det=a[:,1]*b[:,2]-a[:,2]*b[:,1]
        mask=np.abs(det)>1.e-6
        det=np.where(mask,det,1.)
        @lru_cache(None)
        def sample(s,t):
            w=s-p[:,1];h=t-p[:,2]
            u=(b[:,2]*w-b[:,1]*h)/det
            y=(a[:,1]*h-a[:,2]*w)/det
            depth=p[:,0]+a[:,0]*u+b[:,0]*y
            ok=mask&(u>=-1.e-5)&(y>=-1.e-5)&(u+y<=1.00001)&(depth>1.)&(depth<20)
            if not ok.any():raise ValueError((label,s,t))
            k=np.where(ok,depth,-1.).argmax()
            ids=tri[k]
            weights=np.zeros(66)
            x=np.maximum(0.,[1.-u[k]-y[k],u[k],y[k]])
            np.add.at(weights,v[ids,8:12].astype(int),x[:,None]*v[ids,12:])
            ix=np.argsort(-weights)[:4]
            return depth[k],ix,weights[ix]/weights[ix].sum()
        def sew(chart,key,polarity=1):
            grid=np.asarray(chart)
            h,n,_=grid.shape
            x=grid.reshape(-1,3)
            d,j,w=map(np.stack,zip(*(sample(float(s),float(t)) for _,s,t in x)))
            y=x.copy();y[:,0]+=d
            pos=(center+y@frame).reshape(h,n,3)
            dt,ds=np.gradient(pos,axis=(0,1))
            normal=unit(polarity*np.cross(ds,dt)).reshape(-1,3)
            k=np.arange(n*h).reshape(h,n)[:-1,:-1]
            f=np.stack([k,k+n+1,k+1,k,k+n,k+n+1],2).reshape(-1,3)
            if polarity<0:f=f[:,::-1]
            mesh.add(paint(key),pos.reshape(-1,3),normal,x[:,1:3]/9.5,f,j,w)
        return sew
    pose=np.array([x[2:] for x in mesh.bones])
    for i,(_,parent,*_) in enumerate(mesh.bones):
        if parent>=0:pose[i]+=pose[parent]
    for joint,s in [(10,1),(34,-1)]:
        patch=cloth('I_soldier_tac_4',pose[joint],[-1,s*.34,-.18],pose[joint-1]-pose[joint+1])
        # Concentric reinforcement and a narrow woven binding. Clockwise
        # rings use the outward normal even when flexed across the sleeve.
        def ring(r,depth):
            row=[]
            for a in np.linspace(0,TAU,35):
                x,z=np.cos(a),np.sin(a)
                bend=(x**4+z**4)**(-.147)
                row.append([depth,r*4.02*x*bend,r*6.42*z*bend])
            return row
        patch([ring(r,d) for r,d in [(.002,.426),(.18,.402),(.36,.398),(.54,.373),(.70,.34),
            (.76,.246),(.80,.323),(.84,.318),(.86,.241)]],SEAL,-1)
        patch([ring(r,d) for r,d in [(.86,.241),(.89,.28),(.94,.25),(.97,.277),(1.,-.065)]],NYL,-1)
        for z in [-2.28,-.76,.76,2.28]:
            patch([[[d,t,z+v-.079*t*t] for t in np.linspace(-2.24,2.24,12)]
                for v,d in [(-.38,.32),(-.23,.53),(.18,.55),(.38,.30)]],STEEL)
    # Lifted webbing with recessed bar tacks. Keep the pouches and the
    # unit badge unobstructed. No additional material slots are needed.
    web=cloth('I_soldier_tac_3',np.array([0.,0.,135.]),[1.,0.,0.],[0.,0.,1.])
    for h in [-2.27,1.38]:
        def strip(t):
            return .195+.248*(1.-np.cos(.5*np.pi*t))
        xs=np.linspace(-12,12,73)
        web([[[rise+strip(x),x,h+z-.0044*x*x] for x in xs] for z,rise in
            [(-1.36,-.77),(-1.27,.03),(-1.07,.044),(-.98,.004),(0.,.05),(.99,.004),
             (1.085,.044),(1.27,.03),(1.36,-.77)]],NYL)
        for x in range(-12,13,4):
            web([[[d,x+z,h+u-.0044*x*x] for z,d in
                [(-.18,.19),(-.11,.29),(.11,.29),(.18,.19)]] for u in np.linspace(-1.23,1.23,8)],SEAL)
            for i in range(6):
                web([[[.305,x+z,h+i*.38+u-.0044*x*x-1.05] for z in [-.122,.122]]
                    for u in [-.046,.046]],TAN)

def micro():
    size=512
    g=np.random.default_rng(8322)
    y,x=np.indices((size,size),dtype='f4')
    p=g.normal(size=x.shape).astype('f4')
    ridges=np.sin(TAU*(x*84+y*27)/size)*np.cos(TAU*(y*92-x*27)/size)
    rib=np.cos(TAU*y*128/size)
    cloth=.19*ridges+.058*rib+.029*p
    dy,dx=np.gradient(cloth)
    scratch=nd.gaussian_filter(p,(.64,7.11),mode='wrap')
    noise=.28*p+.23*nd.gaussian_filter(p,1.22,mode='wrap')+.57*(scratch>2.36*scratch.std())
    return tex(Image.fromarray(np.uint8(np.clip(.5+np.stack([-dx,dy,noise],axis=2),0,1)*255.)),'P','T_H_Micro')

def assemble():
    from fieldart import Mesh
    from detail import helmet
    data=json.loads((cache/'field.json').read_text('utf8'))
    def read(key,fitted=False):
        a=data['models'][key]
        stride=16 if a['bones'] else 8
        count=a['vertices']*stride
        v=np.fromfile(cache/(key+'.tri'),'<f4',count=count).reshape(-1,stride)
        t=np.fromfile(cache/(key+'.tri'),'<u4',offset=count*4).reshape(-1,4)
        assert len(t)==a['faces']
        mesh=Mesh('SK_Warden' if fitted else key,a['bones'])
        for i,label in enumerate(a['materials']):
            if fitted and i>=6:continue
            if fitted and i==1:
                # Keep the manufactured knee pads. The close character's
                # elbow guards are sewn into the sleeves below.
                faces=t[t[:,3]==i,:3]
                faces=faces[(v[faces,2]<90.).all(1)]
                mesh.add(label,v[:,:3],v[:,3:6],v[:,6:8],faces,v[:,8:12],v[:,12:])
                continue
            if fitted and i in (0,3,4):
                faces=t[t[:,3]==i,:3]
                if i==0:
                    # Covered eyes and face are fully behind the sealed visor.
                    # Removing those interior shells makes room for the collar.
                    from scipy.sparse import coo_matrix
                    from scipy.sparse.csgraph import connected_components
                    _,index=np.unique(v[:,:3].round(4),axis=0,return_inverse=True)
                    nodes=index.ravel()[faces]
                    links=coo_matrix((np.ones(nodes.size),(nodes.ravel(),np.roll(nodes,1,1).ravel())),shape=(len(v),len(v)))
                    _,components=connected_components(links,directed=False)
                    bottom=np.argmin(v[faces.ravel(),2])
                    faces=faces[components[nodes[:,0]]==components[nodes.ravel()[bottom]]]
                    assert len(faces)>1400
                if i==4:
                    # Fit the open shirt fold inside the new neck gaiter.
                    coat=v.copy()
                    x,y,z=v[:,:3].T
                    gather=(np.clip((15.-abs(y))/5.,0.,1.)*np.clip((z-141.)/5.,0.,1.)
                            *np.clip((160.-z)/3.,0.,1.)*np.clip((x-2.)/4.,0.,1.))
                    coat[:,0]*=1.-.39*gather
                    coat[:,1]*=1.-.17*gather
                    tailor(mesh,label,coat,faces)
                else:tailor(mesh,label,v,faces)
            else:mesh.add(label,v[:,:3],v[:,3:6],v[:,6:8],t[t[:,3]==i,:3],v[:,8:12],v[:,12:])
        return mesh
    def store(mesh):
        v,t=map(np.concatenate,zip(*mesh.parts))
        assert len(t) and int(t[:,:3].max())<len(v) and np.isfinite(v).all()
        # Drop zero-area source slivers and discarded vertices at the hand
        # charts. Work in the original index order to keep skin data aligned.
        a,b,c=v[t[:,:3],:3].transpose(1,0,2)
        valid=np.linalg.norm(np.cross(b-a,c-a),axis=1)>1.e-7
        t=t[valid].copy()
        ids,rev=np.unique(t[:,:3].ravel(),return_inverse=True)
        t[:,:3]=rev.reshape(-1,3)
        v=v[ids]
        assert np.allclose(np.linalg.norm(v[:,3:6],axis=1),1.,atol=.018)
        if mesh.bones:assert np.allclose(v[:,12:].sum(1),1.,atol=.002)
        name=mesh.name
        spec['models'][name]=dict(materials=mesh.materials,bones=mesh.bones,vertices=len(v),faces=len(t),interchange='H_'+name)
        with (cache/('H_'+name+'.tri')).open('wb') as f:
            f.write(v.tobytes());f.write(t.tobytes())
        print(name,len(v),len(t),len(mesh.materials))
    near=read('SK_Ranger',True)
    helmet(near,True)
    head(near)
    collar(near)
    reinforcements(near)
    gloves(near)
    store(near)
    for name,accent in [('W_m4a1_Body',receiver),('O_Micro',optic),('W_m4a1_Left',armband)]:
        asset=read(name)
        accent(asset)
        store(asset)
    # Reuse all licensed texture maps. Extra surface response is driven
    # by a separate wrapping micro tile, also on the rest of the arsenal.
    micro()
    sets={}
    for name,a in data['models'].items():
        if not name.startswith(('W_','A_','O_','SK_','Kit_')):continue
        for label in a['materials']:
            if label.startswith('I_Detail') or label in spec['materials']:continue
            sets[label]=data['materials'][label]
    for a in spec['models'].values():
        for label in a['materials']:
            if label not in spec['materials']:
                sets[label]=data['materials'][label]
    spec['materials'].update(sets)
    (cache/'hero.json').write_text(json.dumps(spec,indent=1),'utf-8')
    print('Hero pack',len(spec['materials']),'finishes',len(spec['textures']),'tiles')

if __name__=='__main__':assemble()