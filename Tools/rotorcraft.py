"""Exterior details fitted to the imported airframe. UE model centimetres."""
import math
import numpy as np
from scipy import ndimage as nd
from PIL import Image
from detail import Rig

def coatings(base,material):
    from fieldart import solid
    if material in (33,34):
        return solid([18,29,34]),solid([128,128,255]),solid([251,45,147])
    if material in (35,36):
        return solid([33,71,43] if material==35 else [132,24,16]),solid([128,128,255]),solid([255,48,96])
    size=2048
    a=np.asarray(base.resize((size,size),Image.Resampling.BICUBIC),dtype='f4')
    y,x=np.indices((size,size),dtype='f4')
    rng=np.random.default_rng(19472)
    def noise(n):
        src=rng.normal(size=(n,n)).astype('f4')
        vals=nd.map_coordinates(src,[y*(n/size),x*(n/size)],order=3,mode='grid-wrap')
        return vals/(vals.std()+1.e-4)
    light=a.mean(2)
    # Expose the original seams and add grain, oxidized patches and roughness
    # variation. The paint's rivets cast their own small normal-map shadows.
    blur=nd.gaussian_filter(light,5.7)
    edge=np.clip((light-blur)*.078,-1,1)
    crease=nd.gaussian_filter(edge,.77)
    patina=noise(29)+.5*noise(150)+.27*noise(451)
    grit=rng.normal(size=(size,size)).astype('f4')
    metal=np.clip((material==31)*((x>221)|(y>230))*(y<1780)*(light>18),0,1)
    color=np.stack([light*.66,light*.734,light*.642],2)
    pigment=1+.083*patina+.026*grit+.42*edge
    pigment+=.035*(noise(69)>.67)-.067*(noise(63)<-.47)
    stain=np.clip((patina+noise(77)*.24-1.05)*.14,0,.3)
    d=a*(1-metal[:,:,None])*.71+metal[:,:,None]*(color*pigment[:,:,None]+np.array([49.,24.,7.],np.float32)*stain[:,:,None])
    ridge=np.clip(-crease,0,1)
    height=crease*.59-.48*ridge+.017*grit+.062*patina
    # Small exposed fasteners in the existing panel lines.
    spots=(nd.maximum_filter(ridge,3)>.36)&((np.minimum((x+3)%19,(y+4)%19))<1)&(ridge<.45)&(metal>.1)
    stud=nd.gaussian_filter(spots.astype('f4'),.86)
    d+=stud[:,:,None]*46
    gy,gx=np.gradient(height+.55*stud)
    norm=np.stack([-gx,gy,np.ones_like(gx)],2)
    norm/=np.linalg.norm(norm,axis=2,keepdims=True)
    orm=np.stack([244.-ridge*64,165+patina*11+grit*6.8-22*edge,36.+34*edge+14*grit+66*stud],2)
    pack=lambda v:Image.fromarray(np.uint8(np.clip(v,0,255)))
    return pack(d),pack(127.51+norm*127.48),pack(orm)

def window_rims(rig,p,n,f):
    """Trace the actual outside edges of each pane, including the curved windscreen."""
    a,index=np.unique(np.round(p,3),axis=0,return_inverse=True)
    index=index.reshape(-1)
    out=np.zeros_like(a)
    np.add.at(out,index,n)
    out/=np.maximum(.001,np.linalg.norm(out,axis=1,keepdims=True))
    a+=out*.56
    t=index[f]
    edges=np.concatenate([t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]])
    unique,count=np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
    for u,v in unique[count==1]:
        if np.linalg.norm(a[u]-a[v])<.17:continue
        rig.rod(a[u],a[v],1.09,'ink',8)

def fittings(mesh,parts):
    g=Rig(mesh)
    p,n,f=parts[50]
    window_rims(g,p,n,f)
    skin=np.vstack([p[f] for k,(p,n,f) in parts.items() if k in (42,43,44,50)])
    # Project door rails, panel seams and fasteners onto the imported skin.
    lo=skin.min(1);hi=skin.max(1)
    def surface(x,z,side=1):
        candidates=skin[(lo[:,0]<=x)&(hi[:,0]>=x)&(lo[:,2]<=z)&(hi[:,2]>=z)]
        if len(candidates)==0:return
        a,b,c=candidates.transpose(1,0,2)
        u=b-a;v=c-a
        det=u[:,0]*v[:,2]-u[:,2]*v[:,0]
        det[np.abs(det)<1e-5]=1e-5
        s=((x-a[:,0])*v[:,2]-(z-a[:,2])*v[:,0])/det
        t=((z-a[:,2])*u[:,0]-(x-a[:,0])*u[:,2])/det
        valid=(s>=-.0001)&(t>=-.0001)&(s+t<=1.0001)
        if not valid.any():return
        y=(a[:,1]+s*u[:,1]+t*v[:,1])[valid]*side
        return np.array([x,(max(y)+.22)*side,z]) if max(y)>0 else None
    def seam(path,side,width=.54,mat='band',rivets=False):
        last=None
        for start,end in zip(path,path[1:]):
            steps=math.ceil(np.linalg.norm(np.subtract(end,start))/8.1)
            for x,z in np.linspace(start,end,steps+1):
                r=surface(x,z,side)
                if last is not None and r is not None and .05<np.linalg.norm(r-last)<15:
                    g.rod(last,r,width,mat,7)
                    if rivets:g.rod(r-[0,.85*side,0],r+[0,.81*side,0],.86,'bolt',6)
                last=r
    for d in (-1,1):
        # Flush doors and lower slider channels.
        seam([(-60,53),(-59,137),(-53,143),(54,143),(58,138),(58,53),(51,47),(-55,47),(-60,53)],d,.84,'ink')
        seam([(78,53),(80,143),(84,146),(137,146),(147,118),(143,53),(78,53)],d,.72,'ink')
        seam([(159,50),(162,143),(173,148),(215,148),(241,102),(217,57),(213,47),(159,50)],d,.84,'ink')
        seam([(-143,137),(-60,137)],d,1.22,'band')
        seam([(-148,57),(-61,57)],d,1.34,'band')
        for x in (-151,-113,-78,65):
            seam([(x,52),(x,141)],d,.44,'band',True)
        seam([(-205,68),(58,68)],d,.35,'band',True)
        seam([(-394,101),(-198,78),(-149,79)],d,.62,'band',True)
        for x,z in [(-53,84),(50,81),(123,79),(170,91)]:
            pos=surface(x,z,d)
            if pos is None:continue
            g.box(pos,[17,1.8,4.1],'band',bevel=.73)
            g.loop([pos+[-5,0,0],pos+[-5,d*2.91,0],pos+[5,d*2.91,0],pos+[5,0,0]],.96,'bolt')
        for x,z in [(-137,103),(-94,116),(-91,100),(13,59),(38,58)]:
            b=surface(x,z,d)
            if b is None:continue
            g.box(b,(18,2.8,9.4),'band',bevel=.87)
            for s in (-1,1):
                g.rod(b+[s*6.6,0,0],b+[s*6.6,2*d,0],.83,'bolt',6)
        # Vent slats, entry steps, wheel hubs and suspension rods.
        for j in range(11):
            pos=surface(95.+j*3.9,154,d)
            if pos is not None:g.box(pos,(1.96,3.23,7.6),'ink',(0,16,0))
        g.loop([(-63,68*d,51),(-63,d*96,32),(48,d*96,32),(48,d*68,51)],1.86,'band',9)
        g.box((-7,95*d,32),(108,13.5,2.7),'tire',bevel=1.13)
        for k in range(18):
            g.box((-56+k*5.8,d*95,34.13),(1.62,11.2,.79),'band')
        g.loop([(165,73*d,49),(168,97*d,34),(204,97*d,34),(205,63*d,56)],1.85,'band')
        g.rod((138,d*71,72),(75,d*89,24),2.65,'band')
        g.rod((50,d*71,55),(73,d*89,25),2.33,'bolt')
        g.rod((74.85,d*92,21.92),(74.85,d*100.28,21.92),12.91,'band',32)
        g.roll((74.85,d*100.78,21.92),10.52,1.19,(90,0,0),'bolt')
        g.roll((74.85,d*99.48,21.92),16.75,.82,(90,0,0),'tire')
        g.rod((74.85,d*99,21.92),(74.85,d*103,21.92),4.7,'ink',16)
        for i in range(9):
            a=i*math.tau/9
            x=74.85+math.sin(a)*7.86;z=21.92+math.cos(a)*7.86
            g.rod((x,d*100,z),(x,d*101.82,z),1.03,'bolt',6)
        # Intake louvres and tail trim. Small avionics on the forward cheeks.
        g.box((206,d*80,84),(35,16,19),'case',(0,-4,-d*10),2.9)
        g.box((223,d*77.4,85),(5.1,12.1,14.6),'ink',(0,-4,-d*10),1.6)
        g.rod((222,d*77,85),(226,d*76.45,85),4.8,'lens',14)
        g.rod((165,d*84,66),(201,d*115,60),1.56,'band')
        g.rod((197,d*111,61),(217,d*120,60),.89,'bolt')
        g.loop([(245,d*29,107),(238,d*49,119),(225,d*58,124)],.92,'ink')
        g.rod((212,d*53,135),(243,d*61,109),1.17,'ink')
        for x in (-598,-533,-478,-416,-332,-245,-210):
            seam([(x,57),(x,185)],d,.64,'band')
        for x in [-110,-134,-152]:
            b=surface(x,170,d)
            if b is not None:
                g.box(b,(19,3.76,13.31),'band',bevel=1.23)
                for k in range(5):g.box(b+[k*3.32-6.54,d*2.15,0],(1.42,.96,10.09),'ink',rot=(0,17,0))
        g.rod((51,d*62,68),(28,d*75,13),1.48,'band')
    # Nose optical housing, lens recess and air-data probes.
    import trimesh
    g.box((268,0,56),(43,54,22),'case',bevel=5.52)
    g.rod((270,0,55),(270,0,42),16.7,'band',24)
    g.add(trimesh.creation.icosphere(2,17.5),'case',(270,0,37),smooth=True)
    g.box((285,0,36),(6,23,15),'band',bevel=2)
    g.rod((285,-4.8,36),(290,-4.8,36),5.5,'ink',20)
    g.rod((289,-4.8,36),(291,-4.8,36),4.71,'lens',18)
    g.rod((285,6,36),(289,6,36),3.93,'lens',16)
    for d in (-1,1):
        g.rod((264,35*d,90),(303,d*47,98),1.5,'band')
        g.rod((302,d*47,98),(321,d*48,99),.88,'bolt')
    g.rod((-237,0,140),(-254,0,185),.81,'band')
    g.rod((-471,0,141),(-498,0,184),.94,'band')
    g.rod((-498,0,184),(-596,0,223),.42,'ink',6)

