"""Procedural accessories. Centimetres, UE +X forward. No map entities."""
import math, numpy as np
from scipy import ndimage as nd
from PIL import Image
from detail import Rig
from fieldart import Mesh

def weave(diffuse,normal,properties,part):
    """Distort a multi-scale field on the original fabric UVs. Keep baked
    creases, harness shading and damage in the existing source textures."""
    d,n,p=[np.asarray(v.convert('RGB').resize((1024,1024),Image.Resampling.LANCZOS),dtype='f4') for v in (diffuse,normal,properties)]
    rand=np.random.default_rng(8257+part*131)
    y,x=np.indices((1024,1024),dtype='f4')
    def field(k):
        a=rand.normal(0.,1.,(k,k)).astype('f4')
        b=nd.map_coordinates(a,[y*(k/1024.),x*(k/1024.)],order=3,mode='grid-wrap')
        return b/b.std()
    grain=rand.normal(0,1,(1024,1024)).astype('f4')
    weave=np.sin(2.652*x+.47*y)*np.cos(.53*x+2.55*y)
    c0=field(37)+.56*field(87)+.27*field(195)+.084*field(436)
    c1=field(23)+.43*field(57)+.27*field(128)+.181*field(330)
    c2=field(96)+.52*field(187)+.23*field(316)
    tint=np.zeros_like(d)
    tint[:]=[1.07,1.06,.96]
    tint[c1>.51]=[.78,.91,.81]
    tint[c1<-.67]=[1.32,1.18,1.13]
    tint[(c1+.52*c0)>1.64]=[.61,.62,.63]
    tint[(c1+.49*c0)<-1.56]=[1.51,1.46,1.49]
    tint[(c0>.72)&(c1<.67)]=[.87,.8,.73]
    tint[(c0<-.39)&(c1>-.39)]=[1.27,1.19,1.13]
    tint[(c2>1.66)&(c1<.95)]=[.59,.56,.53]
    tint[(c2<-1.83)&(c1>-.34)]=[1.41,1.43,1.51]
    wt={1:.4,2:.52,3:.71,4:.95}[part]*np.clip((d.mean(2)-37)/26,0,1)
    lum=d.mean(2,keepdims=True)
    d=(.68*d+.32*lum*np.float32([1.035,1.017,.90]))*(1.+(tint-1.)*wt[:,:,None])
    d*=1.046+(.037*grain+.044*weave+.032*c0)[:,:,None]
    emboss=grain*.7+weave
    dy,dx=np.gradient(emboss)
    n[:,:,0]+=dx*5.2;n[:,:,1]+=dy*5.2
    p[:,:,1]=np.clip(p[:,:,1]+12+grain*12,113,249)
    p[:,:,2]*=.52
    return tuple(Image.fromarray(np.uint8(np.clip(arr,0,255))) for arr in (d,n,p))

def packs():
    # Anchor at Spine2. Same body, four silhouettes and individually modelled
    # straps, webbing, tools and radio cables. Local frame from the source rig.
    for role in range(4):
        model=Mesh(f'Kit_{role}')
        g=Rig(model)
        width=(26,28,30,23)[role]
        depth=(10.6,12.5,15.4,8.2)[role]
        height=(29,33,35,27)[role]
        x=-15-depth
        g.box((-16-depth*.5,0,-1.4),(depth+2.7,width,height),'shell',bevel=3.68)
        g.box((x-.8,0,-1.7),(3.43,width-2.8,height-4.8),'web',bevel=1.48)
        for s in (-1,1):
            # Zipper track and straps
            g.box((x+3.5,s*width*.49,-1.2),(1.07,1.14,height-5.2),'ink',bevel=.4)
            g.box((x-2.,s*width*.294,-2.),(2.24,2.87,height-6.24),'band',bevel=.64)
            g.box((x-3.21,s*width*.294,-6.8),(1.77,3.45,4.41),'ink',bevel=.8)
            g.box((x-4.02,s*width*.294,-7.11),(.67,1.76,2.94),'web',bevel=.25)
            g.box((x+depth*.5,s*width*.5,-8.85),(depth*.84,4.88,13.67),'web',bevel=1.7)
            for dz in [0.,5.85]:
                g.box((x+depth*.5,s*(width*.5+2.1),-11.8+dz),(depth*.76,1.11,2.08),'band',bevel=.35)
            for j in range(4):
                g.box((x-2.7,s*width*.329,8.1-j*3.53),(.63,7.04,2.31),'shell',bevel=.24)
        g.loop([(x+4,-4,height/2-2),(x+4,-3,height/2+1.36),(x+4,3,height/2+1.36),(x+4,4,height/2-2)],.86,'band')
        # Fabric pull tabs.
        for s in (-1,1):
            g.rod((x+3.2,s*width*.49,9),(x+1.6,s*(width*.5+.84),5.12),.29,'bolt',8)
            g.box((x+1.75,s*(width*.5+.84),3.66),(1.46,.62,2.88),'ink',bevel=.27)
        if role==0:
            g.box((x-3.55,0,-3.67),(4.68,15.57,12.39),'shell',bevel=1.57)
            g.box((x-5.89,0,-3.7),(.84,8.1,6.7),'band',bevel=.4)
            for s in [-1,1]:
                g.box((x-6.31,1.59*s,-3.63),(.3,4.45,.9),'ring',(s*33,0,0))
            g.loop([(-19,12,-5),(-20,15,3.8),(-18,15.4,12),(-12,16,16),(-2,15,17.1),(6,13,16.1),(9,13,13.42)],.63,'ink')
        elif role==1:
            # Stowed launcher case with end caps; not part of hit collision.
            a,b=-24.,27.
            q=-width*.51
            g.rod((x+1,q,a),(x+1,q,b),4.53,'case',20)
            for h in (a,-10.5,8.5,b-2.35):
                g.rod((x+1,q,h),(x+1,q,h+2.35),4.91,'ink',22)
                g.roll((x+1,q,h+.57),4.87,.28,(0,0,0),'bolt',24)
            g.box((x-4.18,-1,1.8),(3.92,11.75,18.54),'band',bevel=1.1)
            for h in (-3.5,2,7.5):
                g.box((x-6.3,-1,h),(.76,11.22,2.86),'web',bevel=.22)
        elif role==2:
            g.box((x-4.38,0,-3),(6,21,19),'case',bevel=1.61)
            for h in (-9.,3.):
                g.box((x-7.15,0,h),(1.5,19.21,2.76),'band',bevel=.68)
            g.box((x-7.55,0,-3),(.66,9.43,8.42),'med',bevel=.27)
            g.box((x-8.1,0,-3),(.52,5.9,1.68),'ivory')
            g.box((x-8.14,0,-3),(.52,1.68,5.9),'ivory')
            for s in (-1,1):
                y=s*8.3
                g.rod((x+2.48,y,13.12),(x+2.48,y,17.36),3.93,'web')
                g.rod((x+2.48,y,17.03),(x+2.48,y,18.41),2.77,'ink')
        else:
            g.box((x-3.32,0,.66),(4.6,14,18),'band',bevel=.81)
            g.box((x-5.75,0,4.16),(.68,8.61,4.39),'lens',bevel=.26)
            for y in (-5,4):
                g.rod((x-3,y,9.5),(x-3,y,12.25),1.32,'ink',12)
                g.rod((x-3,y,11.62),(x-3.2,y+1,28.5-y*2),.29,'band',8)
                g.rod((x-3.2,y+1,28.5-y*2),(x-3.66,y+3,35.5-y*3),.13,'ink',8)
            for i in range(4):
                g.box((x-5.59,0,-1.-1.36*i),(.85,10,.69),'ink')
            g.rod((x+3,-13,-4),(x+3,-13,6),2.94,'case',16)
            g.rod((x+3,-13,5.51),(x+3,-13,8),2.41,'seal',16)
        model.save()

def equipment(item,name):
    g=Rig(item)
    if name=='Grenade':
        # Raised casing bands and the metal collar.
        for z,r in [(-2.91,2.4),(-1.56,2.93),(-.15,3.06),(1.21,2.98),(2.6,2.57)]:
            g.roll((0,0,z),r,.112,(0,0,0),'band',24)
        g.roll((0,0,3.33),1.74,.14,(0,0,0),'bolt',24)
        return
    z=11.18
    for x in (-35.,-26.,-18.,-8.,9.,22.,37.,52.):
        g.roll((x,0,z),4.62,.37,(0,90,0),'band',44)
        g.roll((x+.51,0,z),4.6,.215,(0,90,0),'bolt',44)
    g.rod((-27,0,z),(-8,0,z),4.76,'web',36)
    for x in np.arange(-25,-9,.81):
        g.roll((x,0,z),4.88,.156,(0,90,0),'band',32)
    for x in (-4.,15.,36.,55.):
        g.rod((x,0,z),(x+1.69,0,z),4.78,'ink',36)
        for s in (-1,1):
            g.rod((x+.85,s*4.67,z),(x+.85,s*5.14,z),.45,'bolt',6)
    for x in (30,31.15,60,61,62):
        g.roll((x,0,z),4.51,.36,(0,90,0),'ring',36)
    g.box((32,0,15.78),(14.57,2,.76),'ink',bevel=.18)
    for x in np.arange(25.5,38.6,1.16):
        g.box((x,0,16.25),(.68,2.4,.56),'band',bevel=.118)
    for x in (8.2,20.5):
        g.roll((x,-4.42,17.48),2.88,.38,(0,90,0),'ink',32)
    g.rod((6.41,-4.42,17.48),(6.8,-4.42,17.48),2.61,'lens',36)
    for x in range(-4,12):
        g.rod((x,-4.8,11.18),(x,-4.96,11.18),.228,'ring',6)


def instruments():
    # UE uses a 78° independent horizontal FOV for first-person primitives.
    # At depth 65 cm the centre of each window spans 105.3 × 59.2 cm.
    for kind in ('Optic','Cabin'):
        cab=kind=='Cabin'
        obj=Mesh('V_Interior_'+kind)
        g=Rig(obj)
        def pin(x,y,z,r=.49):
            g.rod((x,y,z),(x-.32,y,z),r,'bolt',12)
            g.rod((x-.28,y,z),(x-.36,y,z),r*.5,'ink',6)
        def dial(y,z,r,phase):
            x=59.35
            g.rod((x+.35,y,z),(x-1.,y,z),r,'ink',36)
            g.roll((x-.98,y,z),r-.19,.18,(0,90,0),'bolt',36)
            g.rod((x-.96,y,z),(x-1.1,y,z),r-.38,'seal',36)
            for k in range(23):
                a=math.pi*(k/14.-.79)
                extent=.49 if k%4==0 else .28
                g.box((x-1.14,y+(r-.81)*math.sin(a),z+(r-.81)*math.cos(a)),(.13,.126,extent),'ring',(-math.degrees(a),0,0))
            angle=phase*math.pi/180
            g.rod((x-1.32,y,z),(x-1.32,y+(r-.9)*math.sin(angle),z+(r-.9)*math.cos(angle)),.09,'amber',8)
            g.rod((x-1.1,y,z),(x-1.4,y,z),.32,'bolt',12)
        if cab:
            for sign in (-1,1):
                # Windscreen pillars, rubber seals, bolt lines and a narrow
                # structural member over the pilot's field of view.
                a=(56,sign*35.68,27);b=(70,sign*54.7,-25.)
                g.rod(a,b,2.14,'ink',16)
                g.rod((56,sign*33.92,26),(70,sign*52.95,-25),.79,'band')
                g.rod((58,sign*33,26),(72,sign*51.67,-25),.55,'seal')
                for f in np.linspace(.11,.83,8):
                    x,y,z=np.array(a)+(np.array(b)-a)*f
                    pin(x-2.3,y,z,.44)
                g.box((60,sign*49.88,0),(3.01,3.6,65),'ink',(sign*3.75,0,0),.46)
                g.rod((64,sign*30,-23),(69,sign*60,-19),2.11,'ink',18)
                g.rod((63,sign*29,-23),(68,sign*60,-19),.49,'bolt')
                g.box((59,sign*43,-27),(6.84,29,16),'band',(-sign*7,0,0),1.42)
                g.loop([(61,sign*36,24.4),(60,sign*32,22.82),(61,sign*11,23.05),(61,sign*7,25.32)],.66,'ink')
            g.box((58,0,27.3),(11,113,8.7),'ink',bevel=1.23)
            g.box((56,0,25.65),(10,35,9.46),'band',bevel=1.11)
            g.box((51.82,0,23.7),(3.71,26,5.36),'ink',bevel=.95)
            for i in range(-6,7):
                g.box((52.69,i*1.66,21),(.76,.52,1.13),'amber' if i in (-4,5) else 'seal',bevel=.13)
            g.box((64,0,-26.19),(8.16,72,14.77),'ink',bevel=1.26)
            g.box((63.95,0,-19.72),(9.5,73,1.87),'seal',bevel=.72)
            g.box((64,0,-20.21),(9.62,30.3,7.67),'ink',bevel=1.62)
            g.box((65.05,0,-17.45),(11.15,29.8,1.64),'band',bevel=.59)
            for sign in (-1,1):
                g.box((60.8,sign*12,-19.54),(3.3,3.4,5.72),'ink',bevel=.63)
                g.box((60.63,sign*11,-16.48),(2.86,7.34,.95),'ink',bevel=.3)
                g.box((60.85,sign*10.86,-14.21),(.55,.66,5.4),'seal',bevel=.19)
                for index in range(3):
                    dial(sign*(7.32+index*8.71),-22.44,3.95,47+sign*52-index*36)
                    pin(59.7,sign*(3.16+index*8.79),-19.05,.31)
                for index in range(8):
                    g.box((59,sign*(27.2+index*1.04),-20.8),(.7,.63,1.78),'amber' if index==4 else 'bolt',bevel=.2)
            g.box((60.68,0,-11.67),(.8,22.38,.31),'seal')
            g.box((59.22,0,-20.63),(2.11,6.4,3.84),'seal',bevel=.64)
        else:
            for s in (-1,1):
                g.box((65.,0,32.*s),(6.35,116,9.58),'ink',bevel=1.1)
                g.box((64.,50.99*s,0),(5.76,6.77,65),'ink',bevel=1.23)
                g.box((67.58,0,s*29.79),(1.8,113,3.95),'band',bevel=.37)
                g.box((67.58,s*52.41,0),(1.75,5.97,64),'band',bevel=.39)
                for z in (-1,1):
                    g.box((64,s*47.7,z*26.4),(6.9,16.94,5.46),'ink',(s*z*-38,0,0),.93)
                    g.box((67.64,s*49.5,z*26.32),(2.87,15.61,6.02),'band',(s*z*-38,0,0),.88)
                    pin(60.51,s*44.42,z*24.4,.755)
                    pin(60.51,s*46.65,z*22.6,.755)
                for h in range(-18,19,9):
                    pin(61.2,s*48.2,h,.61)
                for y in range(-4,5):
                    pin(61.84,y*9.33,s*27.46,.44)
                # rubberised rotary adjustments
                g.rod((61.55,s*49.98,-9.),(61.55,s*49.98,8.94),2.54,'seal',32)
                for h in np.arange(-8,8.1,.68):
                    g.roll((61.55,s*49.98,h),2.81,.23,(0,0,0),'ink',20)
        obj.save()


def fragments():
    # Rough masonry, broken plaster and short lengths of exposed reinforcement.
    # The scale of the surrounding façade comes from the campus atlas at runtime.
    import trimesh
    from fieldart import finish,solid,BODY
    state=np.random.default_rng(995347)
    for k,rgb in enumerate([(147,78,52),(122,116,105),(177,158,135)]):
        def field(m):
            a=state.normal(0.,1.,(m,m)).astype('f4')
            b=nd.zoom(a,512/m,order=2,grid_mode=True,mode='grid-wrap')
            return b/b.std()
        grit=state.normal(0,1,(512,512)).astype('f4')
        pores=field(166);bits=field(53);stain=field(17)
        variation=grit*.072+pores*.084+bits*.081+stain*.107
        d=np.float32(rgb)*(1.+variation[:,:,None])
        flakes=np.minimum(1.,np.maximum(0.,(pores+.7*bits-1.04)*2.))
        d+=flakes[:,:,None]*np.float32([34,43,49])
        d[pores+bits<-2.52]*=.45
        relief=pores*.24+bits*.43+stain*.86+.083*grit
        y,x=np.gradient(relief);n=np.stack([-x,y,np.ones_like(x)],axis=-1)
        n/=np.linalg.norm(n,axis=-1,keepdims=True)
        pic=lambda a:Image.fromarray(np.uint8(np.clip(a,0,255)))
        ma=finish('I_Fracture_'+str(k),pic(d),pic(127.5+n*127.4),solid([218,228,7]))
        obj=Mesh('Chip_'+str(k))
        # Jagged aggregate with broken facets and larger planar faces.
        a=state.uniform(-.92,.92,(44,3))
        b=state.integers(0,3,44)
        a[np.arange(44),b]=np.sign(a[np.arange(44),b])*state.uniform(.90,1,44)
        if k==0:
            a=np.vstack((a,np.asarray([[x,y,z] for x in [-1,1] for y in [-1,1] for z in [-1,1]])*state.uniform(.82,1,(8,3))))
        m=trimesh.convex.convex_hull(a)
        v=m.vertices.copy();f=m.faces.copy()
        v[f[::8,0]]*=.89
        p=v[f].reshape(-1,3)@BODY.T*50
        normals=np.repeat(m.face_normals,3,0)@BODY.T
        plane=np.argmax(np.abs(normals),axis=1)
        uv=np.column_stack([np.where(plane==0,p[:,1],p[:,0]),np.where(plane==2,p[:,1],p[:,2])])/88
        obj.add(ma,p,normals,uv,np.arange(len(p)).reshape(-1,3))
        obj.save()
    obj=Mesh('Chip_3')
    g=Rig(obj)
    g.loop([(-50,0,0),(-11,0,0),(24,5,3),(48,6,16)],2.4,'bolt',9)
    for j in range(-46,-8,6):g.roll((j,0,0),2.41,.41,(0,90,0),'band',12)
    obj.save()
