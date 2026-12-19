"""Game-only hardware and character accessories in UE centimetres."""
import numpy as np, math, trimesh
from scipy.spatial.transform import Rotation as Rotation
from scipy import ndimage as nd
from PIL import Image
from functools import lru_cache

@lru_cache(None)
def material(key):
    from fieldart import finish
    if key.startswith("I_Q_"):return key
    if key.startswith("I_H_"):
        from hero import paint
        return paint(key)
    if key.startswith('air_'):
        from hangar import aircraft_paint
        return aircraft_paint(key[4:])
    paints={
     'ink':((28,31,31),.62,.24),'bolt':((90,93,89),.43,.84),'band':((58,61,53),.69,.21),
     'web':((104,97,74),.89,.01),'shell':((100,104,82),.8,.08),'lens':((19,41,47),.15,.53),
     'ring':((151,141,101),.68,.28),'tire':((36,35,34),.87,.00),'dust':((97,94,77),.7,.17),
     'clay':((125,122,99),.64,.22),'case':((74,81,62),.64,.28),'med':((119,49,42),.78,.07),
     'ivory':((228,220,198),.6,.00),'amber':((212,121,44),.48,.12),'seal':((31,40,42),.43,.37)}
    rgb,r,m=paints[key]
    size=512
    state=np.random.default_rng(61+sum(map(ord,key)))
    def noise(s):
        p=state.normal(0,1,(size,size)).astype('f4')
        if s:p=nd.gaussian_filter(p,s,mode='wrap')
        return p/np.std(p)
    g0=noise(0);g1=noise(1.7);g2=noise(11);g3=noise(28)
    w=.03*g0+.04*g1+.05*g2+.039*g3
    relief=.012*g1+.037*g2+.016*g0
    if key in ['shell','case','clay']:
        blot=g1*.28+g2*.49+g3*.96
        w+=.22*(blot>.31)-.265*(blot<-.6)
        relief+=.06*(blot<-.6)
    if key in ['web','shell','med']:
        y,x=np.indices(w.shape)
        thread=np.cos(.5*np.pi*y)*np.sin(.25*np.pi*x+.25*np.pi*y)
        w+=.06*thread;relief+=.061*thread
    if key=='lens':
        w*=.23;relief*=.07
    if key in ['ink','case','bolt','dust','ring','band']:
        scratches=nd.gaussian_filter(noise(0),(.66,6.1),mode='wrap')
        cuts=scratches/np.std(scratches)>2.92
        w+=cuts*.46;relief-=cuts*.064
    y,x=np.gradient(relief)
    nm=np.stack([-x,y,np.ones_like(x)],2)
    nm/=np.linalg.norm(nm,axis=2,keepdims=True)
    encode=lambda a:Image.fromarray(np.clip(a,0,255).astype('u1'))
    return finish('I_Detail_'+key,encode(np.array(rgb)*(1+w[:,:,None])),encode(127.5+127.48*nm),
        encode(np.stack([.97+.013*g2,r+w*.31,m+g3*.012],2)*255))

class Rig:
    def __init__(self,mesh,origin=(0,0,0),bone=None):
        self.mesh=mesh;self.origin=np.asarray(origin);self.bone=bone
    def add(self,obj,key,at=(0,0,0),rot=(0,0,0),smooth=False):
        r=Rotation.from_euler('xyz',rot,degrees=True).as_matrix()
        f=np.asarray(obj.faces)[:,::-1]
        p=(np.asarray(obj.vertices)@r.T+at)[f].reshape(-1,3)
        normals=(np.asarray(obj.vertex_normals)[f].reshape(-1,3) if smooth else np.repeat(obj.face_normals,3,0))@r.T
        # Use a consistent face projection independent of polygon tessellation.
        plane=np.argmax(np.abs(obj.face_normals@r.T),axis=1).repeat(3)
        uv=np.column_stack([np.where(plane==0,p[:,1],p[:,0]),np.where(plane==2,p[:,1],p[:,2])])
        uv/=(19 if self.bone!=None else 94 if self.mesh.name.startswith('V_') else 28)
        j=w=None
        if self.bone!=None:
            j=np.zeros((len(p),4));j[:,0]=self.bone
            w=np.zeros_like(j);w[:,0]=1
        self.mesh.add(material(key),p-self.origin,normals,uv,np.arange(len(p)).reshape(-1,3),j,w)
    def box(self,at,size,key='ink',rot=(0,0,0),bevel=0):
        if bevel>0:
            size=np.array(size)
            b=min(bevel,min(size)*.46)
            base=trimesh.creation.box(size-b*2)
            v=(base.vertices[:,None,:]+np.vstack([np.eye(3),-np.eye(3)])[None,:,:]*b).reshape(-1,3)
            shape=trimesh.convex.convex_hull(v)
        else:shape=trimesh.creation.box(size)
        self.add(shape,key,at,rot)
    def rod(self,a,b,r,key='ink',segments=12):
        self.add(trimesh.creation.cylinder(radius=r,segment=[a,b],sections=segments),key)
    def roll(self,at,r,small,rot=(0,0,0),key='ring',count=32):
        self.add(trimesh.creation.torus(major_radius=r,minor_radius=small,major_sections=count,minor_sections=6),key,at,rot,True)
    def loop(self,path,r,key='ink',segments=10):
        for a,b in zip(path,path[1:]):self.rod(a,b,r,key,segments)

def helmet(mesh,fitted=False):
    g=Rig(mesh,bone=6)
    # Double rim with high ear cuts for the headset.
    N=48
    a=np.arange(N)*2*np.pi/N
    base=169.8+np.cos(a)*3.5+np.exp(-np.square(np.cos(a)*3.4))*1.8
    path=np.column_stack([12.95*np.cos(a)-.8,10.54*np.sin(a),base])
    verts=[];faces=[]
    for z in range(11):
        t=z/10*1.47
        arc=path.copy()
        arc[:,:2]*=math.cos(t)
        arc[:,2]=base+(183.95-base)*math.sin(t)
        verts.extend(arc)
        for i in range(N):
            j=(i+1)%N
            if z==0:continue
            h=(z-1)*N
            faces.extend([[h+i,h+j,h+j+N],[h+i,h+j+N,h+i+N]])
    verts.append([0,0,183.98])
    faces.extend([[10*N+i,10*N+(i+1)%N,len(verts)-1] for i in range(N)])
    g.add(trimesh.Trimesh(verts,faces,process=False),'shell',smooth=True)
    g.loop([*path,path[0]],.43,'band',8)
    g.box((11.65,0,176.1),(1.12,5.2,5),'band',(0,-12,0),.36)
    g.box((12.3,0,175.6),(.89,3.4,2.73),'ink',(0,-12,0),.23)
    g.box((12.82,0,175.5),(.6,1.86,1.0),'bolt')
    g.box((-12.78,0,172.55),(2.56,9.0,4.86),'web',(0,4,0),.57)
    for y in (-3.,3.):
        g.box((-14.09,y,172.52),(.64,1.11,4.37),'band')
    for s in (-1,1):
        g.loop([(-8,8.1*s,171.2),(-6,9.25*s,173.16),(-2.2,10.21*s,174.2),(5.6,s*9.28,173.7),(8.3,7.62*s,172.7)],1.17,'band')
        for i in range(5):
            x=-3.45+i*1.75
            y=(10.98-.035*x*x)*s
            g.rod((x,y-s,174),(x,y+s*.31,174),.4,'bolt',6)
        if fitted:continue
        g.loop([(-12.88,2*s,173),(-10.8,3.7*s,178.5),(-7.5,4.5*s,181.49),(-2.84,5.2*s,182.55),(3.6,5*s,182.3),(9.2,3.4*s,180.1),(11.64,2*s,177.6)],.24,'ink',7)
        g.box((-.5,7.98*s,179.3),(7.7,1.,3.8),'web',(32*s,0,0),.27)
        for i in (-1,1):g.rod((11.6,i*1.8,177.3),(12.22,i*1.8,177.3),.25,'bolt',7)
    if fitted:return
    # Narrow inset visor across the original eye protection.
    g.box((11.31,0,170.3),(2.7,15.95,4.11),'ink',(0,-6,0),.84)
    for s in (-1,1):
        g.box((12.28,3.87*s,170.3),(1.46,7.48,3.4),'lens',(0,-5,-11*s),.58)
        g.box((10.5,8.11*s,170.46),(3.6,1.8,3.2),'band',(0,0,-37*s),.61)
    g.rod((10.88,0,171),(12.94,0,171),.54,'ink')

def devices():
    from fieldart import Mesh
    for name in ('Ammo','Aid','Scanner','Pack'):
        out=Mesh('D_'+name);g=Rig(out)
        if name=='Ammo':
            g.box((0,0,10),(39,24,20),'case',bevel=1.22)
            g.box((0,0,19.4),(40,25,1.83),'band',bevel=.44)
            g.box((0,0,21.2),(40,25,3.21),'dust',bevel=.65)
            for s in (-1,1):
                g.box((s*12,0,12),(2.42,25.6,22.42),'web',bevel=.53)
                g.box((s*12,0,23.27),(2.42,25.6,.65),'ring')
                for side in (-1,1):
                    g.box((s*12,side*13.21,17.19),(3.83,.96,6.32),'bolt',bevel=.33)
                    g.box((s*12,side*13.75,18.84),(2.38,.76,3.27),'ink')
                    for y in range(3):g.box((-3.2+y*3.2,side*12.05,10.8),(1.45,.19,5.1),'amber')
                g.loop([(s*20,-5,17),(s*21,-5,14),(s*21,5,14),(s*20,5,17)],.62,'ink')
        if name=='Aid':
            g.box((0,0,10.5),(33,24,20.5),'med',bevel=4.36)
            for s in (-1,1):
                g.box((s*16.65,0,9.23),(6.24,17,13.89),'web',bevel=2.04)
                g.box((s*10.5,0,10.8),(2.54,24.58,20.76),'band',bevel=.77)
                g.box((0,s*12.1,10),(13.7,.65,12.1),'med')
                g.box((0,s*12.55,10),(3,.61,9.4),'ivory')
                g.box((0,s*12.56,10),(9.4,.61,3),'ivory')
                g.box((s*10.5,0,21.16),(2.51,20.01,.57),'web')
                g.box((s*10.5,11.98,13.21),(3.28,1.47,3.45),'bolt')
            g.loop([(-6,0,20),(-5,0,24),(5,0,24),(6,0,20)],.9,'ink')
        if name=='Scanner':
            g.box((0,0,5.1),(21.7,18,10),'case',bevel=1.34)
            for s in (-1,1):
                for t in (-1,1):
                    g.rod((s*8.21,t*6.38,4),(s*14.1,t*11.46,.74),.84,'bolt')
                    g.box((s*14.1,t*11.46,.61),(3.4,2.6,1.22),'ink')
                g.rod((s*7.9,5,9),(s*7.9,5,40-s*11),.42,'ink')
                g.rod((s*7.9,5,8),(s*7.9,5,14),1.07,'bolt')
            g.rod((0,0,9),(0,0,29),1.56,'band')
            g.rod((0,0,25),(0,0,28),5.4,'amber',24)
            g.rod((0,0,28),(0,0,31),5.6,'seal',24)
        if name=='Pack':
            g.box((0,0,3.2),(16.5,11.64,6.4),'web',bevel=1.33)
            for s in (-1,1):g.box((s*5.6,0,3.3),(2.41,11.92,6.8),'band',bevel=.62)
            g.box((.5,0,7.17),(7.5,6.41,1.8),'seal',bevel=.42)
            g.box((.5,0,8.08),(4.25,2.37,.29),'amber')
        out.save()

def saddle(mesh,gun):
    # Inseparable, fixed accessory sights were removed from selected meshes.
    # The replacement needs a small mount which is visible even at hip height.
    layout={'awm':(15.8,0,7.35,9.5),'m24':(15.8,0,4.10,7.55),'vss':(9.4,0,6.20,8.8),
            'mp5a5':(9.4,0,9.68,11.42),'shotgun':(9.98,-1.92,3.39,5.02),'ak47':(9.12,.02,7.55,9.45)}
    if gun not in layout:return
    x,y,h,top=layout[gun];g=Rig(mesh)
    for s in (-1,1):
        g.box((x+s*4.3,y,(top+h)/2),(1.74,2.19,top-h),'ink',bevel=.125)
        for t in (-1,1):
            g.rod((x+s*4.3,y+.95*t,(top+h)*.5),(x+s*4.3,y+1.29*t,(top+h)*.5),.23,'bolt',6)
    g.box((x,y,top-.49),(13.21,2.1,.87),'ink',bevel=.211)
    for i in range(-6,7):
        g.box((x+i*.955,y,top-.05),(.65,2.12,.54),'band',bevel=.129)

def rolling_kit(nodes,m,tag,ratio,basis):
    hull=Rig(nodes[0]);apc=tag=='APC'
    turret=Rig(nodes[1],(m.pose[1][:3,3]@basis.T)*ratio)
    for index in range(3,len(nodes)):
        wheel=Rig(nodes[index])
        sign=1 if index%2!=0 else -1
        radius,width=(49.5,17.6) if apc else (42.25,16.1)
        # Offset tread blocks, concentric sidewall lips and individual fasteners.
        for j in range(36):
            angle=math.tau*j/36.
            for s in (-1,1):
                a=angle+.03*s
                wheel.box((radius*math.sin(a),s*8.81,radius*math.cos(a)),(4.2,width-1.05,2.97),
                    'tire',(0,math.degrees(a),0))
        for r in (.61,.819,.863):
            wheel.roll((0,sign*width,0),r*radius,.69,(90,0,0),'tire',40)
        wheel.roll((0,sign*(width+1.26),0),.5*radius,.91,(90,0,0),'dust',36)
        for j in range(10):
            a=math.tau*j/10; x=radius*.397*math.sin(a); z=radius*.397*math.cos(a)
            wheel.rod((x,sign*width,z),(x,sign*(width+2.52),z),1.16,'bolt',6)
    for s in (-1,1):
        if apc:
            # Side panel joints and guards follow the carrier's tapered flanks.
            for k in range(9):
                x=-290.+k*63.2
                hull.box((x,s*119,126.9),(60.6,5.1,34),'case',bevel=1.31)
                hull.box((x,s*121.7,127),(34,.57,2.29),'band')
                for t in (-1,1):
                    for z in (114.6,139.3):
                        hull.rod((x+26.5*t,s*120,z),(x+26.5*t,s*122.9,z),1.21,'bolt',6)
            for k in (-278,-215,-153,35,101):
                hull.loop([(k-10,s*113,180),(k-10,s*122,184),(k+10,s*122,184),(k+10,s*113,180)],1.14,'band')
            for x in (-318,-294,-266,-240,-197,-148,-100,-35,33,87,142,212):
                hull.rod((x,s*111,108),(x,s*123,108),1.63,'bolt',8)
            hull.rod((-327,s*99,111),(-327,s*99,177),2.13,'band')
            hull.box((-331.94,s*71.7,129.4),(5.4,9,55),'dust',bevel=1.22)
            for z in (109,135,158):
                hull.rod((-335,s*72,z),(-339,s*72,z),1.57,'bolt',6)
            hull.box((-323,s*97,83),(3.5,42,55),'tire')
            hull.box((-321,s*98,75),(1.35,34,11),'band')
            hull.box((181,s*88,169),(41,34.2,21.3),'case',(0,14,0),2.48)
            hull.box((183,s*88,179),(33,32,2.4),'band',(0,14,0),.58)
            for k in range(7):
                hull.box((175+k*3,s*88,182-k*.72),(1.6,26,1.13),'ink',(0,14,0))
            hull.loop([(333,s*75,113),(341,s*75,127),(341,s*106,127),(333,s*106,113)],1.28,'dust')
            turret.box((-47,s*54,216),(69,9.5,33.2),'case',bevel=1.52)
            for x in (-72,-58,-44,-30):
                turret.rod((x,s*58,211),(x+8,s*62,225),4.64,'band')
                turret.rod((x+8,s*62,225),(x+9,s*62.5,227),4.28,'ink')
            turret.box((-31,s*26,236),(35,26,10),'case',bevel=2)
            turret.box((-13,s*26,237),(2.3,21,6),'lens')
            turret.rod((-68,s*38,229),(-72,s*38,302),.67,'band')
            # A guard at the rear and an angled antenna bracket.
            turret.rod((-68,s*38,230),(-69,s*38,249),2.32,'bolt')
            hull.box((2,s*109,186.8),(218,10,6.2),'band',bevel=1.2)
        else:
            hull.loop([(-112,s*84,66),(-103,s*101,63),(88,s*101,63),(96,s*84,66)],2.47,'bolt')
            hull.box((-4,s*94,63),(177,12,3.53),'band')
            for x in (-57,37):
                hull.box((x,s*84.11,105),(82,2.61,47),'clay',bevel=.92)
                for i in range(-2,3):
                    hull.rod((x+i*17,s*83.0,86),(x+i*17,s*86.6,86),1.21,'bolt',6)
                    hull.rod((x+i*17,s*83.0,124),(x+i*17,s*86.6,124),1.21,'bolt',6)
                hull.box((x-9,s*85.93,113.1),(21,1.7,7.2),'band',bevel=.7)
                hull.box((x-9,s*87.27,113.1),(15,2.13,2.8),'ink')
                for h in (100,122,153,169):
                    hull.box((x+40.2,s*84.2,h),(7.4,5.1,3.34),'dust',bevel=.78)
                    hull.rod((x+40.2,s*86.4,h-2.5),(x+40.2,s*86.4,h+2.5),1.09,'ink')
            for x in (-223,-184,-135,-95,-52,-12,28,66):
                hull.rod((x,s*70,188),(x,s*71,205),1.27,'band')
            hull.rod((-221,s*71,205),(68,s*71,205),1.33,'band')
            hull.rod((-222,s*71,199),(72,s*71,199),1.11,'band')
            hull.box((-161,s*43,201),(74,49,20.7),'case',bevel=2.37)
            hull.box((-161,s*43,212),(76,51,5.4),'band',bevel=1.)
            for j in (-1,1):hull.box((-161+23*j,s*43,205),(5.74,51.66,22),'web',bevel=1.56)
            hull.rod((227,72*s,112),(240,72*s,122),2.0,'band')
            hull.rod((240,72*s,122),(240,39*s,122),2.0,'band')
            hull.rod((237,46*s,99),(243,46*s,99),7.92,'ink',20)
            hull.rod((243,46*s,99),(243.83,46*s,99),6.23,'lens',20)
            hull.box((-233,s*74,126),(6,16,23),'band',bevel=1.)
            for i in (-1,0,1):hull.box((-236,s*74,126+i*5),(2,11,3.66),'med' if i else 'amber')
            turret.box((-30,43*s,227),(31,13,21.2),'case',bevel=1.8)
            turret.box((-14,43*s,228),(1.2,11,8.7),'lens')
            for j in (-1,1):turret.box((-29+7.8*j,43*s,227),(3.37,14.2,22.4),'web')
    if apc:
        hull.box((-332.4,0,127),(5.3,93,87),'case',bevel=1.6)
        hull.box((-335.1,0,143),(3.6,56,21),'ink',bevel=1.)
        for i in range(-2,3):hull.box((-337.24,0,143+3.1*i),(2.0,56,1.54),'dust')
        hull.loop([(-337,-26,117),(-341,-26,117),(-341,26,117),(-337,26,117)],1.61,'bolt')
        turret.box((-96,0,213),(18,94,24),'case',bevel=2.9)
        turret.box((-96,0,227),(19,96,5.1),'dust',bevel=1.25)
        for i in (-1,1):turret.box((-96,i*31,214),(21,6.43,31),'web')
    else:
        for i in range(-6,7):hull.box((235.62,i*4.91,106),(4,2.24,21),'ink',bevel=.56)
        for x in (-218,-119,59):hull.rod((x,-70,205),(x,70,205),1.2,'band')
        turret.box((-83,0,221),(19,52,22),'case',bevel=2.57)
        for y in (-14,14):turret.box((-83,y,221),(20.9,6.35,23.5),'web')
