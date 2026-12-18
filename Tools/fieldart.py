"""Convert glTF art into a small, documented interchange for the Unreal commandlet.
Placement of campus geometry is never part of this conversion."""
from gltfkit import *
from collections import defaultdict
from scipy.spatial.transform import Rotation
import scipy.ndimage as nd
from PIL import ImageOps
from pathlib import Path
import itertools
cache=Path("Art/bake");cache.mkdir(exist_ok=True)
content=Path("Game/Content/FieldData")
spec={'textures':{},'materials':{},'models':{}}
def opaque(image):
    # Explicitly expand indexed alpha before reading RGB from opaque PBR slots.
    if image.mode=='P' and 'transparency' in image.info:
        image=image.convert('RGBA')
    return image.convert('RGB')
def tex(image,kind,name=None):
    img=image.convert('RGBA') if kind=='FX' else opaque(image)
    if not name:name='T_'+kind+'_'+hashlib.sha256(img.tobytes()).hexdigest()[:12]
    if name in spec['textures']:return name
    if kind not in ('UI','FX'):
        img=img.resize(tuple(2**int(round(np.log2(x))) for x in img.size),Image.Resampling.LANCZOS)
    img.save(cache/(name+'.png'),compress_level=2)
    spec['textures'][name]=kind
    return name
def solid(c):return Image.new('RGB',(4,4),tuple(int(x) for x in c))
def finish(label,d,n,p):
    spec['materials'][label]=[tex(d,'D'),tex(n,'N'),tex(p,'P')]
    return label
def resolve(model,t):
    mat=model.js['materials'][t];name=mat.get('name','')
    key='I_'+re.sub(r'\W','_',model.name)+'_'+str(t)
    if name=='arms':key='I_Sleeve'
    if key in spec['materials']:return key
    pr=mat.get('pbrMetallicRoughness',{})
    def sample(desc,blank):
        if not desc:return solid(blank)
        img=opaque(model.image(desc))
        img.thumbnail((2048,2048),Image.Resampling.LANCZOS)
        return img
    d=sample(pr.get('baseColorTexture'),(255,255,255))
    n=sample(mat.get('normalTexture'),(128,128,255))
    p=sample(pr.get('metallicRoughnessTexture'),(255,255,255))
    base=np.power(np.clip(pr.get('baseColorFactor',[1]*4)[:3],0,1),1/2.2)
    dec=np.array(d).astype('f4')
    if model.name in ['apc-8x8','mrap-4x4']:
        # Preserve the baked dirt, bolts and identifying insignia, mute the ochre paint.
        if name in ('Paint_Tan','Paint_Olive','Canvas'):
            lum=dec.mean(2,keepdims=True)
            tone=np.float32([.89,.88,.73] if name=='Paint_Tan' else [.70,.76,.63])
            dec=dec*.20+lum*tone*.80
            r=np.random.default_rng(504)
            h,w=dec.shape[:2]
            mottling=nd.gaussian_filter(r.normal(size=(h,w)).astype('f4'),5)*.86
            dec*=np.clip(1.+mottling[:,:,None],.80,1.15)
    if model.name=='vss' and t==6:
        intensity=dec.mean(2,keepdims=True)
        dec*=1.-np.clip((intensity-122)/128.,0.,1.)*.62
    if model.name=='scarl' and t in [1,2,3]:dec=dec*np.float32([.76,.78,.8])
    if model.name=='uh60' and t in (31,33,34,35,36):
        from rotorcraft import coatings
        return finish(key,*coatings(d,t))
    d=Image.fromarray(np.uint8(np.clip(dec*base.astype('f4'),0,255)))
    a=np.array(n);a[:,:,1]=255-a[:,:,1]
    n=Image.fromarray(a)
    rough=pr.get('roughnessFactor',1);metal=pr.get('metallicFactor',1)
    if 'metallicRoughnessTexture' not in pr and 'metallicFactor' not in pr:metal=.04
    raw=np.asarray(p).astype('f4')
    raw[:,:,1]=np.clip(raw[:,:,1]*rough,41,248);raw[:,:,2]*=metal
    if 'occlusionTexture' not in mat:raw[:,:,0]=255
    p=Image.fromarray(np.uint8(raw))
    if model.name=='soldier_tac' and 1<=t<=4:
        from rigging import weave
        d,n,p=weave(d,n,p,t)
    return finish(key,d,n,p)
class Mesh:
    def __init__(self,name,bones=None):
        self.name=name;self.parts=[];self.materials=[];self.bones=bones or [];self.count=0
    def add(self,ma,P,N,U,F,J=None,W=None):
        if not len(F):return
        unique,rev=np.unique(F.ravel(),return_inverse=True)
        F=rev.reshape(-1,3)+self.count
        if ma not in self.materials:self.materials.append(ma)
        assert np.isfinite(P).all()
        tri=np.column_stack([F,np.full(len(F),self.materials.index(ma),int)]).astype('<u4')
        v=np.column_stack([P[unique],N[unique],U[unique]]).astype('<f4')
        if self.bones:v=np.column_stack([v,J[unique],W[unique]]).astype('<f4')
        self.parts.append((v,tri))
        self.count+=len(v)
    def save(self):
        if not self.count:return
        v,f=map(np.concatenate,zip(*self.parts))
        spec['models'][self.name]=dict(materials=self.materials,bones=self.bones,vertices=len(v),faces=len(f))
        with (cache/(self.name+'.tri')).open('wb') as out:
            out.write(v.tobytes());out.write(f.tobytes())
        print(self.name,len(v),len(f),len(self.materials),np.round(v[:,:3].min(0),1),np.round(v[:,:3].max(0),1), flush=True)
BODY=np.float64([[0,0,1],[-1,0,0],[0,1,0]])
GUN=np.float64([[0,0,-1],[1,0,0],[0,1,0]])
HELI=np.float64([[-1,0,0],[0,0,-1],[0,1,0]])
# Both the position and frame basis are reflected when converting a glTF handedness to UE.
def uv_of(m,t,u):
    tr=m.js['materials'][t].get('pbrMetallicRoughness',{}).get('baseColorTexture',{}).get('extensions',{}).get('KHR_texture_transform')
    if tr:
        q=u*tr.get('scale',[1,1]);r=tr.get('rotation',0)
        u=q@np.array([[np.cos(r),np.sin(r)],[-np.sin(r),np.cos(r)]])+tr.get('offset',[0,0])
    return u
def cleanbone(s):return re.sub(r'_\d+$','',s.removeprefix('mixamorig:'))
def align(a,b):
    a=a/max(1e-7,np.linalg.norm(a));b=b/max(1e-7,np.linalg.norm(b))
    axis=np.cross(a,b);mag=np.linalg.norm(axis)
    return R.from_rotvec(axis*np.arctan2(mag,a@b)/max(mag,1e-7)).as_matrix()
def soldier():
    tac=Model('soldier_tac');donor=Model('soldier')
    joints=tac.skins[0]['joints']
    bind=np.linalg.inv(tac.read(tac.skins[0]['inverseBindMatrices'])).astype('f8')
    B=np.zeros((len(tac.nodes),3))
    B[joints]=bind[:,:3,3]*.000001
    tracked={i:donor.names.get('mixamorig:'+cleanbone(tac.nodes[i]['name'])) for i in joints}
    pos=[6]+[i for i in sorted(joints) if tracked[i]!=None]
    slot={i:j for j,i in enumerate(pos)}
    ratio=1.825/2.028
    def closest(i):
        while i not in slot:i=tac.parent.get(i,6)
        return i
    bp=[-1]+[slot[closest(tac.parent[i])] for i in pos[1:]]
    bindUE=B[pos]@BODY.T*(ratio*100)
    local=bindUE.copy()
    local[1:]-=bindUE[bp[1:]]
    bones=[['Root' if i==6 else cleanbone(tac.nodes[i]['name']),bp[j],*local[j].tolist()] for j,i in enumerate(pos)]
    sk=Mesh('SK_Ranger',bones)
    for i,name,t,v,n,uv,f,j,w in tac.primitives(skin=False):
        if i==102:continue # fitted helmet instead of the cap
        if i==15:
            # Rigid eye accessory on a non-skinned node. Reconstruct its head-space binding.
            mw=tac.pose[12];basis=R.from_matrix(mw[:3,:3]/np.linalg.norm(mw[:3,:3],axis=0)).as_matrix()
            bt=bind[joints.index(12)][:3,:3]*1e-6
            v=(v-mw[:3,3])@basis@bt.T/.91+B[12]
            n=n@basis@bt.T
            j=np.full((len(v),4),12);w=np.zeros((len(v),4));w[:,0]=1
        else:v=v*.000001
        if i==103:v=v+[0,-.262,-.033]
        # Extra harness, pouch and pad bones follow the nearest anatomical parent.
        remap=np.vectorize(lambda m:slot[closest(m)])(j)
        for idx in range(1,4):
            for r in range(idx):
                same=remap[:,idx]==remap[:,r]
                w[same,r]+=w[same,idx];w[same,idx]=0
        sk.add(resolve(tac,t),v@BODY.T*(ratio*100),n@BODY.T,uv_of(tac,t,uv),f,remap,w)
    from detail import helmet
    helmet(sk)
    sk.save()
    mapping=[tracked[i] for i in pos[1:]]
    def ori(mat):return mat[...,:3,:3]/np.maximum(np.linalg.norm(mat[...,:3,:3],axis=-2,keepdims=True),1e-9)
    D0=donor.pose[mapping]
    rest=ori(D0)
    bends=np.repeat(np.eye(3)[None,:,:],len(mapping),axis=0)
    for k,i in enumerate(pos[1:]):
        children=[q for q in pos[1:] if tac.parent[q]==i]
        if not children:continue
        if i in (19,44):children=[q for q in children if 'Middle1' in tac.nodes[q]['name']]
        if i==7:children=[8]
        if i==10:children=[11]
        if not children:continue
        j=children[0]
        if i not in (12,11):
            bends[k]=align(B[j]-B[i],donor.pose[tracked[j]][:3,3]-D0[k,:3,3])
    entries={}
    for clip in ['aim_idle','aim_walk','aim_run','aim_sprint','aim_crouch_idle','aim_crouch_walk','jump_loop','slide_loop','prone_idle','prone_crawl','shoot','reload','throw','revive_kneel','death','downed','ready_idle','ready_run','ready_walk','ready_sprint','ready_crouch_idle','ready_crouch_walk','hit','interact','jump_start','jump_land']:
        dur,poses=donor.animations(clip,30)
        D=poses[:,mapping]
        rot=(ori(D)@rest.transpose(0,2,1))@bends
        worldrot=np.repeat(np.eye(3)[None,None],len(poses)*len(pos),axis=0).reshape(len(poses),len(pos),3,3)
        worldrot[:,1:]=BODY@rot@BODY.T
        localpos=np.broadcast_to(local[None],(len(poses),len(pos),3)).copy()
        localpos[:,1]=bindUE[1]+((D[:,0,:3,3]-D0[0,:3,3])@BODY.T)*(ratio*98.)
        wp=np.zeros_like(localpos)
        for j,p in enumerate(bp[1:],1):wp[:,j]=wp[:,p]+np.einsum('nij,nj->ni',worldrot[:,p],localpos[:,j])
        heels=wp[:,[slot[h] for h in (68,74,69,75)],2]
        if not clip.startswith('jump'):
            # Lock the lowest foot to ground while leaving swing clearance.
            delta=np.minimum(heels[:,:2].min(1)-10.5,heels[:,2:].min(1)-5.3)
            adjust=np.clip(nd.gaussian_filter1d(delta,.85),-16,18)
            if clip.startswith(('prone','death','slide','downed')):adjust*=.4
            localpos[:,1,2]-=adjust
        localrot=worldrot.copy()
        localrot[:,1:]=worldrot[:,bp[1:]].transpose(0,1,3,2)@worldrot[:,1:]
        q=R.from_matrix(localrot.reshape(-1,3,3)).as_quat().reshape(len(poses),len(pos),4)
        entries[clip]=(dur,np.concatenate([localpos,q],axis=2).astype('f4'))
    with (content/'ranger.anim').open('wb') as out:
        out.write(struct.pack('<III',0x31475154,len(bones),len(entries)))
        for name,(dur,a) in entries.items():
            out.write(struct.pack('<32sIf',name.encode(),len(a),dur));out.write(a.tobytes())
    (cache/'bones.json').write_text(json.dumps(bones),'utf8')
    print(len(bones),'bones',list(entries),flush=True)

