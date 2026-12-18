"""Read the licensed glTF 2.0 artwork, including normalized and meshopt streams."""
from glinfo import *
import numpy as np
import meshoptimizer as meshopt
from scipy.spatial.transform import Rotation as R,Slerp
import re,io
from PIL import Image
from functools import lru_cache
db=source()
class Model:
    def __init__(self,name):
        self.name=name
        f=db[name]
        self.file=f
        raw=f.read_bytes()
        size=struct.unpack_from('<I',raw,12)[0]
        self.js=g=json.loads(raw[20:20+size])
        self.data=raw[28+size:]
        self.nodes=g['nodes']
        self.names={t.get('name','x'):i for i,t in enumerate(self.nodes)}
        self.parent={i:j for j,t in enumerate(self.nodes) for i in t.get('children',[])}
        self.pose=self.matrices()
        self.skins=g.get('skins',[])
        self.tracks={a.get('name',str(i)):a for i,a in enumerate(g.get('animations',[]))}
    @lru_cache(maxsize=4096)
    def view(self,id):
        v=self.js['bufferViews'][id]
        c=v.get('extensions',{}).get('EXT_meshopt_compression')
        if not c:
            off=v.get('byteOffset',0)
            return self.data[off:off+v['byteLength']]
        off=c.get('byteOffset',0)
        buf=self.data[off:off+c['byteLength']]
        n,stride=c['count'],c['byteStride']
        if c['mode']=='ATTRIBUTES':
            arr=meshopt.decode_vertex_buffer(n,stride,buf)
            if c.get('filter') not in (None,'NONE'):
                f={'QUATERNION':meshopt.decode_filter_quat,'OCTAHEDRAL':meshopt.decode_filter_oct,'EXPONENTIAL':meshopt.decode_filter_exp}[c['filter']]
                arr=f(arr,n,stride)
        elif c['mode']=='TRIANGLES': arr=meshopt.decode_index_buffer(n,stride,buf)
        else:arr=meshopt.decode_index_sequence(n,stride,buf)
        return arr.tobytes()[:n*stride]
    @lru_cache(maxsize=4096)
    def read(self,j):
        a=self.js['accessors'][j]
        n=a['count'];typ=np.dtype({5120:'i1',5121:'u1',5122:'<i2',5123:'<u2',5125:'<u4',5126:'<f4'}[a['componentType']])
        k={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}[a['type']]
        v=a['bufferView'];stride=self.js['bufferViews'][v].get('byteStride',k*typ.itemsize)
        arr=np.ndarray((n,k),typ,self.view(v),a.get('byteOffset',0),(stride,typ.itemsize))
        if a.get('normalized'):
            arr=np.clip(arr.astype(np.float64)/np.iinfo(typ).max,-1,1)
        return arr if k<16 else arr.reshape(n,4,4).transpose(0,2,1)
    def matrices(self,clips=None):
        local=[]
        for i,t in enumerate(self.nodes):
            if 'matrix' in t:
                mat=np.array(t['matrix']).reshape(4,4).T.copy()
            else:
                mat=np.eye(4)
                props=clips.get(i,{}) if clips else {}
                mat[:3,:3]=R.from_quat(props.get('rotation',t.get('rotation',[0.,0,0,1]))).as_matrix()*props.get('scale',t.get('scale',[1.,1,1]))
                mat[:3,3]=props.get('translation',t.get('translation',[0.,0,0]))
            local.append(mat)
        @lru_cache(None)
        def world(i):
            return world(self.parent[i])@local[i] if i in self.parent else local[i]
        return np.asarray([world(i) for i in range(len(local))])
    def animations(self,name,fps=28):
        a=self.tracks[name]
        items=[]
        for c in a['channels']:
            s=a['samplers'][c['sampler']]
            t=self.read(s['input']).ravel()
            y=self.read(s['output'])
            j=c['target']['node'];kind=c['target']['path']
            if kind=='weights':continue
            items.append((t,y,j,kind))
        duration=float(max(t[-1] for t,*_ in items))
        times=np.linspace(0,duration,max(1,int(np.round(duration*fps)))+1)
        poses=[{} for t in times]
        for t,y,j,kind in items:
            if len(t)==1:arr=np.repeat(y,len(times),axis=0)
            elif kind=='rotation':arr=Slerp(t,R.from_quat(y))(np.clip(times,t[0],t[-1])).as_quat()
            else:arr=np.stack([np.interp(times,t,r) for r in y.T],1)
            for pose,row in zip(poses,arr):
                pose.setdefault(j,{})[kind]=row
        return duration,np.array([self.matrices(p) for p in poses])
    def primitives(self,pose=None,skin=True):
        g=self.js
        if pose is None:pose=self.pose
        for i,t in enumerate(g['nodes']):
            if 'mesh' not in t:continue
            mesh=g['meshes'][t['mesh']]
            for prim in mesh['primitives']:
                att={k:self.read(v) for k,v in prim['attributes'].items()}
                v=att['POSITION'];n=att.get('NORMAL',np.zeros_like(v));uv=att.get('TEXCOORD_0',np.zeros((len(v),2)))
                tri=self.read(prim['indices']).ravel().astype(int).reshape(-1,3) if 'indices' in prim else np.arange(len(v)).reshape(-1,3)
                assert tri.max()<len(v)
                j=w=None
                if 'skin' in t:
                    s=self.skins[t['skin']]
                    j=np.array(s['joints'])[att['JOINTS_0']]
                    w=att['WEIGHTS_0'].astype(float);w/=np.maximum(1.e-9,w.sum(axis=1,keepdims=True))
                    if skin:
                        bone=pose[s['joints']]@self.read(s['inverseBindMatrices'])
                        m=np.einsum('nc,ncij->nij',w,bone[att['JOINTS_0']])
                        v=np.einsum('nij,nj->ni',m[:,:3,:3],v)+m[:,:3,3]
                        n=np.einsum('nij,nj->ni',m[:,:3,:3],n)
                else:
                    m=pose[i]
                    v=v@m[:3,:3].T+m[:3,3]
                    n=n@np.linalg.inv(m[:3,:3])
                n=n/np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1.e-9)
                yield i,mesh.get('name',''),prim.get('material',0),v,n,uv,tri,j,w
    def image(self,ref):
        i=self.js['textures'][ref['index']]
        x=i.get('extensions',{}).get('EXT_texture_webp',i)['source']
        m=self.js['images'][x]
        if 'uri' in m:return Image.open(Path('Art/models/fp')/Path(m['uri']).name)
        return Image.open(io.BytesIO(self.view(m['bufferView'])))
if __name__=='__main__':
    for k in ('soldier','soldier_tac','m4a1','ak47','p226','scarl','awm','shotgun','mp5a5','vss','m24','m1911','abrams','mrap-4x4','apc-8x8','uh60','optics'):
        m=Model(k)
        print(k,m.js.get('asset',{}).get('generator'))
        if m.skins:
            s=m.skins[0];inv=np.linalg.inv(m.read(s['inverseBindMatrices']))
            for i,b in enumerate(s['joints']):
                if not re.search('Hips|Hand(_L|_R|_011|_035)|Head(_06)?$|LeftHand$|RightHand$|RightArm(_09)?$',m.nodes[b].get('name','')):continue
                print(b,m.nodes[b]['name'],np.round(m.pose[b][:3,3],4),np.round(inv[i][:3,3],4))
        verts=[]
        for i,l,t,v,n,uv,f,j,w in m.primitives():
            verts.append(v)
            if k in ('m4a1','soldier_tac','abrams','optics','uh60')and (k!='uh60' or len(v)>1000 or 'rotor' in m.js['materials'][t]['name']):
                print(i,l,t,m.js['materials'][t].get('name',''),len(f),np.round(v.min(0),3),np.round(v.max(0),3),j is not None)
        p=np.concatenate(verts)
        print('TOT',len(p),np.round(p.min(0),4),np.round(p.max(0),4))

