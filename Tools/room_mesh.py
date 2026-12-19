"""Local, right-handed architectural meshes for the residence insert (metres).
Paint, grain and fabric are authored here. No pixels are sampled from the film.
"""
from pathlib import Path
from contextlib import contextmanager
import json, math
import numpy as np
from scipy.spatial.transform import Rotation
from scipy.ndimage import gaussian_filter
from PIL import Image
BUR=Path('Art/bake')
BUR.mkdir(parents=True,exist_ok=True)
F32=np.float32
T=np.asarray
Z=np.array([0.,0.,1.])
X=np.array([1.,0.,0.])
Y=np.array([0.,1.,0.])
models={}
# codes   1 timber, 2 cast stone, 3 knit, 4 stipple, 5 marble, 6 satin paint,
#         7 quilt, 8 display. UV1 stores roughness and metal. UV2 stores mode and cd/m2.
finishes={}
def finish(key,rgb,rough=.53,metal=0,mode=0,light=0):
    finishes[key]=(tuple(bytes.fromhex(rgb)),rough,metal,mode,light)
for key,rgb in {
 'oak':'C99B65','maple':'E2BC8B','oak2':'B78560','oak3':'967458','grain':'876856','birch':'EACEA7',
 'trim':'B09A80','ceiling':'AD8962','teak':'A46943','plank':'985626','plank2':'90511F','plank3':'9E6530'
}.items():finish(key,rgb,.214 if key.startswith('plank') else .47,0,1)
for key,rgb in {
 'white':'E8E7DF','milk':'F6F3E9','chalk':'D7D9D7','warm':'E9E5D6','grey':'949FA4','slate':'54616B',
 'ink':'232A30','navy':'233947','aqua':'64BEB4','blue':'639CBD','sapphire':'37688D','gold':'F5C54B',
 'ochre':'DC8E4A','peach':'F59876','plum':'A7707C','ruby':'BA3833','teal':'378D94','mint':'9ECAC1',
 'leaf':'527657','green':'428566','wine':'963944','coffee':'6D4433','violet':'8278B7','pale':'CDDDE3'
}.items():finish(key,rgb,.68,0,4)
for key,rgb in {
 'linen':'E0DED1','bed':'D9E7EB','pillow':'F6F2DF','throw':'609FA4','cover':'E9BC94','denim':'344968',
 'wash':'7997AD','rose':'D78D80','mesh':'56616A','silvercloth':'939FA3','curtain':'5B90B2','stripe':'B8D1D9',
 'fabric':'A7AA9F','midnight':'324B5B','lemon':'EFE1AB','mat':'536472'
}.items():finish(key,rgb,.91,0,3)
finish('quilt','E2BFA6',.84,0,7)
finish('flax','82B5BB',.83,0,7)
finish('wall','F1F1EE',.77,0,4)
finish('mirror','C6D6DD',.055,.98)
finish('tile','E5D9C4',.074,0,2)
finish('soffit','E3E4DB',.78,0,4,968)
finish('border','191B20',.19,0,5)
finish('quartz','555658',.23,0,2)
finish('pave','D4D4CE',.38,0,2)
finish('basin','F4F3EF',.11,0,6)
finish('light','FFF4DF',.2,0,0,19800)
finish('led','AEFFE0',.2,0,0,9400)
finish('standby','FD8251',.21,0,0,8000)
finish('sign','E4FAFF',.4,0,0,6400)
finish('pixel','5682EC',.25,0,8,1040)
finish('sun','F0B270',.37,0,0,1220)
finish('key','A7FFF3',.22,0,0,2100)
finish('chrome','D5DADF',.15,.92)
finish('alloy','A5B0B6',.34,.67,6)
finish('nickel','839299',.31,.83,6)
finish('washgrey','48555D',.28,.52,6)
finish('enamel','DBE1DF',.27,.12,6)
finish('frame','F0F1ED',.30,.10,6)
finish('oven','353B3E',.19,.39)
finish('seal','171A1D',.65)
finish('velvet','101317',.94)
finish('black','101820',.14,.3)
finish('rim','404851',.21,.75)
finish('vinyl','FAF9ED',.21,.04,6)
finish('glass','93BBC4',.14,.05)
finish('clay','A95D48',.79,0,2)

def texture():
    rng=np.random.default_rng(4244)
    n=2048
    def noise(x,y):
        from scipy import fft
        from scipy.ndimage import fourier_gaussian
        data=rng.standard_normal((n,n),dtype=np.float32)
        if max(x,y)>5:
            f=fft.rfft2(data,workers=4)
            f=fourier_gaussian(f,(1.87*y,1.87*x),n=n)
            raw=fft.irfft2(f,workers=4)
        else:raw=gaussian_filter(data,(1.27*y,1.27*x),mode='wrap')
        return raw/(raw.std()+1e-7)
    y,x=np.mgrid[:n,:n]/n
    q=noise(32,87)+.09*noise(5,36)
    p=x*35+.64*q+.23*noise(7,41)
    rings=np.sin(p*math.tau)*.055+np.sin((p*2+noise(5,40)*.45)*math.tau)*.03
    wood=rings+.069*noise(.75,69)+.102*noise(5,123)+.049*noise(.23,12)+.033*noise(.46,1)
    stone=.12*noise(.53,.34)+.05*noise(14,15)+.08*noise(108,70)
    fabric=.099*np.sin(204*math.tau*x)+.081*np.cos(256*math.tau*y)+.074*noise(1,2)+.072*noise(44,33)
    stipple=.161*noise(.41,.44)+.049*noise(7,6)+.024*noise(58,50)
    wood+=.061*np.sin((p*4+.26*noise(2,33))*math.tau)+.026*noise(.3,4.7)
    stone+=.036*noise(.13,.13)+.035*noise(2.7,4.)
    fabric+=.084*np.sin(370*math.tau*x+29*math.tau*y)*np.cos(411*math.tau*y)+.033*noise(.15,.1)
    rgba=np.stack([wood,stone,fabric,stipple],axis=2)+.5
    Image.fromarray(np.clip(np.round(rgba*255),0,255).astype('uint8')).save(BUR/'T_Residence.png')

def unit(a):
    return a/np.maximum(np.linalg.norm(a,axis=-1,keepdims=True),1.e-12)
def orient(rot):
    if rot is None:return np.eye(3)
    if np.shape(rot)==(3,3):return T(rot)
    return Rotation.from_euler('xyz',rot,degrees=True).as_matrix()
def ambient(v,f,rays=29):
    """Bake short-range occlusion for curved furniture, slats and recesses."""
    from embreex import rtcore_scene as rt
    from embreex.mesh_construction import TriangleMesh
    scene=rt.EmbreeScene()
    mesh=TriangleMesh(scene,v[:,:3].copy(),f[:,:3].astype('i4'))
    n=v[:,3:6].copy()
    # Advance along the surface normal and a little into each face.
    o=(v[:,:3]+n*.0027).astype(F32)
    up=unit(np.cross(n,np.where(abs(n[:,2:3])<.7,Z,Y))).astype(F32)
    side=np.cross(up,n)
    occlusion=np.zeros(len(n),F32)
    for i in range(rays):
        t=(i+.5)/rays
        phi=i*2.39996323
        d=(n*math.sqrt(1-t)+math.sqrt(t)*(up*math.cos(phi)+side*math.sin(phi))).astype(F32)
        hit=scene.run(o,d,query='DISTANCE')
        occlusion+=np.maximum(0,1-hit*1.65)**2
    v[:,11]=np.clip(1-occlusion*(1.12/rays),.18,1.)

def serialize(key,v,f,mats,sdf=0,**kwargs):
    assert np.isfinite(v).all() and len(v)>0 and len(f)>0 and v.shape[1]==16
    assert f[:,3].max()<len(mats) and key not in models
    q=v.copy()
    q[:,:3]*=(100.,-100.,100.)
    q[:,4]*=-1.
    models[key]=dict(vertices=len(v),faces=len(f),materials=mats,sdf=sdf,bones=[],**kwargs)
    (BUR/(key+'.tri')).write_bytes(q.astype('<f4').tobytes()+f.astype('<u4').tobytes())
    print('model',key,len(v),'vertices',len(f),'faces',flush=True)
def save_manifest():
    (BUR/'residence.json').write_text(json.dumps(dict(models=models),indent=2),'utf8')

class Geo:
    def __init__(self,name):
        self.name='Home_'+name
        self.parts=[]
        self.a=np.eye(3);self.p=np.zeros(3)
        self.boxes=[]
        self.frame='root'
    @contextmanager
    def at(self,center=(0,0,0),rotation=None,tag=None):
        a,p,old=self.a,self.p,self.frame
        self.p=p+a@T(center)
        self.a=a@orient(rotation)
        if tag:self.frame=tag
        try:yield self
        finally:self.a,self.p,self.frame=a,p,old
    def solid(self,center,size,kind=0,mat=5):
        self.boxes.append(((self.p+self.a@T(center)).tolist(),(np.abs(self.a)@T(size)).tolist(),kind,mat))
    def surfaces(self,v,f,k,n=None,uv=None,shade=1.,tag=None):
        v=T(v,dtype=float)
        f=T(f,dtype='i4').reshape((-1,3))
        if n is None:
            tri=v[f]
            n=unit(np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0])).repeat(3,0)
            v=tri.reshape((-1,3))
            if uv is not None:uv=T(uv)[f].reshape((-1,2))
            f=np.arange(len(v)).reshape((-1,3))
        if uv is None:
            # Keep linear wood grain running with the long edge.
            ix=np.argmax(abs(n),axis=1)
            i,j=(ix+1)%3,(ix+2)%3
            rows=np.arange(len(n))
            uv=np.column_stack([v[rows,i],v[rows,j]])
        rgb,r,m,mode,e=finishes[k]
        color=np.minimum(1.,T(rgb)*shade/255)
        extra=np.tile(np.r_[color,1.,r,m,mode,e],(len(v),1))
        self.parts.append((tag or self.frame,k,np.column_stack([v@self.a.T+self.p,n@self.a.T,uv,extra]).astype(F32),f))
    def quad(self,a,b,c,d,k,shade=1,flip=False):
        q=T([a,b,c,d],float)
        if flip:q=q[::-1]
        normal=unit(np.cross(q[1]-q[0],q[-1]-q[0]))
        u=unit(q[1]-q[0]);v=np.cross(normal,u)
        self.surfaces(q,[(0,1,2),(0,2,3)],k,np.tile(normal,(4,1)),q@np.stack([u,v],axis=1),shade)

    def box(self,c,d,k,bevel=0,rot=None,shade=1.,solid=None,turn=False):
        if solid is not None:self.solid(c,d,*solid)
        V=N=None;F=[];U=[]
        size=T(d,float)/2
        b=min(bevel,size.min()*.82)
        indent=size-b
        side=[];norm=[];uv=[]
        for i in range(3):
            j,l=(i+1)%3,(i+2)%3
            for sign in [-1,1]:
                corners=[]
                for ax,bx in [(-1,-1),(1,-1),(1,1),(-1,1)]:
                    q=np.zeros(3)
                    q[i]=sign*size[i];q[j]=sign*ax*indent[j];q[l]=bx*indent[l]
                    corners.append(q)
                    a,z=q[j]+c[j],q[l]+c[l]
                    uv.append((z,a) if (size[j]>size[l])!=turn else (a,z))
                    norm.append(np.eye(3)[i]*sign)
                n=len(side);side+=corners
                F.extend([(n,n+1,n+2),(n,n+2,n+3)])
        if b>0:
            # Twelve bevels and eight mitred corners. Keep planar faces flat.
            for i in range(3):
                j,l=(i+1)%3,(i+2)%3
                for sj in (-1,1):
                    for sl in (-1,1):
                        a=np.zeros(3);a[j]=sj;a[l]=sl
                        s=np.zeros(3);s[i]=sj*sl*indent[i]
                        pj=np.eye(3)[j]*sj*b;pl=np.eye(3)[l]*sl*b
                        base=a*indent
                        n=len(side)
                        side.extend([base+pj-s,base+pl-s,base+pl+s,base+pj+s])
                        norm.extend([a*.7071]*4)
                        uv.extend([(0,0),(.01,0),(.01,size[i]*2),(0,size[i]*2)])
                        F.extend([(n,n+1,n+2),(n,n+2,n+3)])
            for a in DIR8:
                n=len(side);corn=a*indent+np.diag(a*b)
                side.extend(corn if np.prod(a)>0 else corn[::-1])
                uv.extend([(0,0),(.01,0),(0,.01)])
                norm.extend([a*.57735027]*3);F.append((n,n+1,n+2))
        R=orient(rot)
        self.surfaces(T(side)@R.T+T(c),F,k,T(norm)@R.T,uv,shade)
    def tube(self,pts,r,k,steps=8,cap=True,shade=1.):
        pts=T(pts,dtype=float)
        dv=unit(np.gradient(pts,axis=0))
        ref=Y if abs(dv[0,1])<.85 else X
        axis=unit(np.cross(dv[0],ref))
        normal=[]
        angle=(np.arange(steps+1)*math.tau/steps)[:,None]
        for t in dv:
            axis=unit(axis-np.dot(axis,t)*t)
            normal.append(np.cos(angle)*axis+np.sin(angle)*np.cross(t,axis))
        normal=T(normal)
        v=pts[:,None,:]+normal*T(r).reshape((-1,1,1))
        self.grid(v,k,normal,shade=shade)
        if cap:
            for i in [0,-1]:
                f=np.array([(0,j,j+1) for j in range(1,steps-1)])
                self.surfaces(v[i,:-1],f if i else f[:,::-1],k,shade=shade)
    def rod(self,a,b,r,k='frame',n=10,shade=1.):
        self.tube([a,b],r,k,n,True,shade)
    def ring(self,c,axis,rad,r,k,n=24):
        a=unit(T(axis,float))
        u=unit(np.cross(a,Y if abs(a[1])<.9 else X));v=np.cross(a,u)
        th=np.linspace(0,math.tau,n+1)[:,None]
        self.tube(T(c)+rad*(u*np.cos(th)+v*np.sin(th)),r,k,8,False)
    def grid(self,p,k,norm=None,flip=False,shade=1.,uv=None):
        q=T(p)
        rows,cols=q.shape[:2]
        j=np.arange(rows*cols).reshape(rows,cols)[:-1,:-1].ravel()
        f=np.vstack([T([j,j+1,j+cols+1]).T,T([j,j+cols+1,j+cols]).T])
        if norm is None:norm=unit(np.cross(np.gradient(q,axis=1),np.gradient(q,axis=0)))
        if uv is None:
            u=np.cumsum(np.linalg.norm(np.diff(q,axis=1,prepend=q[:,:1]),axis=-1),axis=1)
            v=np.cumsum(np.linalg.norm(np.diff(q,axis=0,prepend=q[:1]),axis=-1),axis=0)
            uv=np.stack([u,v],axis=-1)
        self.surfaces(q.reshape(-1,3),f[:,::-1] if flip else f,k,(-norm if flip else norm).reshape(-1,3),uv.reshape((-1,2)),shade)
    def cushion(self,c,d,k,ex=.48,n=16,rot=None,wave=0,shade=1):
        u,v=np.meshgrid(np.linspace(0,math.tau,n+1),np.linspace(-1.566,1.566,max(7,n//2+1)))
        def p(x):return np.sign(x)*np.abs(x)**ex
        q=np.stack([p(np.cos(u))*p(np.cos(v)),p(np.sin(u))*p(np.cos(v)),p(np.sin(v))],axis=-1)*T(d)/2
        x,y,z=q.transpose(2,0,1)
        if wave:z+=wave*(np.sin(8*x+6*y)+.65*np.sin(17*y+4*x)+.46*np.sin(29*x-8*y)+.28*np.sin(27*y+2*x))
        self.grid(q@orient(rot).T+T(c),k,shade=shade)
    def cloth(self,pts,k):
        self.grid(pts,k);self.grid(pts,k,flip=True)
    def save(self,sdf=0,occlude=True,write_files=True):
        v=[];f=[];offset=0;mats=[]
        for tag,k,a,b in self.parts:
            mat='Mirror' if k=='mirror' else 'Pane' if k=='glass' else 'Surface'
            if mat not in mats:mats.append(mat)
            v.append(a)
            f.append(np.column_stack([b+offset,np.full(len(b),mats.index(mat),int)]))
            offset+=len(a)
        v=np.vstack(v);f=np.vstack(f)
        tris=v[f[:,:3],:3];cross=np.cross(tris[:,1]-tris[:,0],tris[:,2]-tris[:,0])
        good=np.linalg.norm(cross,axis=1)>1e-10
        f=f[good]
        if occlude and 'Surface' in mats:ambient(v,f[f[:,3]==mats.index('Surface')],31)
        self.saved=(v,f)
        if write_files:serialize(self.name,v,f,mats,sdf)
DIR8=T([[a,b,c] for a in (-1.,1.) for b in (-1.,1.) for c in (-1.,1.)])
