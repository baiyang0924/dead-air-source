"""Private cutaway and hinged door for the author, with no film imagery."""
from collections import defaultdict
import io, json, struct
from suite import *
ARCHIVE=Path('Docs/智慧宿舍')
GLB=ARCHIVE/'智慧宿舍.glb'

def corridor_section():
    g=Geo('Threshold')
    g.frame='gallery'
    g.box((0,-.99,-.07),(BAY,2.082,.135),'chalk')
    for i in range(-2,3):
        g.box((i*BAY/5,-1.071,.006),(BAY/5-.002,1.653,.013),'tile',shade=1-.019*math.sin(i))
    for side in [-1,1]:g.box((0,-1.071+side*.931,.006),(BAY,.21,.017),'border')
    g.frame='ceiling'
    for i in range(-14,15):g.box((i*.12,-1.094,2.866),(.063,2.04,.163),'ceiling',shade=.93+.075*math.cos(i*2.47))
    g.box((0,-1.094,2.969),(BAY,2.067,.079),'seal')
    for y in [-1.596,-.592]:
        g.box((0,y,2.792),(.083,.942,.067),'alloy')
        g.box((0,y,2.752),(.042,.858,.021),'light')
    return g

def rgba_textures():
    # Same repeat and channels as the game material. The preview uses
    # core glTF metallic/roughness, with AO baked into the vertex colours.
    data=np.asarray(Image.open(BUR/'T_Residence.png').convert('RGBA'),dtype=float)/255.
    a,b,c,d=(data[:,:,i] for i in range(4))
    return {1:(a-.5)*.87,2:(b-.5)*.69,3:(c-.5)*.59,4:(d-.5)*.25,5:(b-.5)*.7,
            6:(b+d-1)*.19,7:(c-.5)*.36,8:(b-.5)*.33}

def export(parts):
    ARCHIVE.mkdir(exist_ok=True)
    batches=defaultdict(lambda:defaultdict(list))
    block=bytearray()
    doc=dict(asset=dict(version='2.0',generator='DEAD AIR   /   East residence study',copyright='baiyang0924'),
             scene=0,scenes=[dict(name='智慧宿舍',nodes=[])],nodes=[],meshes=[],bufferViews=[],accessors=[],
             materials=[],images=[],textures=[],animations=[])
    def chunk(data,target=None):
        while len(block)%4:block.extend(b'\0')
        rec=dict(buffer=0,byteOffset=len(block),byteLength=len(data))
        if target:rec['target']=target
        block.extend(data)
        doc['bufferViews'].append(rec)
        return len(doc['bufferViews'])-1
    def attr(data,kind='VEC3',bounds=False,tri=False,times=False):
        array=np.ascontiguousarray(data,dtype='<u4' if tri else '<f4')
        rec=dict(bufferView=chunk(array.tobytes(),None if times else (34963 if tri else 34962)),
                 count=len(array),componentType=5125 if tri else 5126,type=kind)
        if bounds:
            rec.update(min=np.atleast_1d(array.min(0)).tolist(),max=np.atleast_1d(array.max(0)).tolist())
        doc['accessors'].append(rec)
        return len(doc['accessors'])-1
    tex={}
    for i,v in rgba_textures().items():
        raw=io.BytesIO()
        Image.fromarray(np.uint8(np.clip((.78*(1+v))**(1./2.2),0,1)*255+.5)).save(raw,format='JPEG',quality=87)
        tex[i]=len(doc['images'])
        doc['images'].append(dict(bufferView=chunk(raw.getvalue()),mimeType='image/jpeg'))
        doc['textures'].append(dict(source=tex[i]))
    tex[9]=len(doc['images'])
    doc['images'].append(dict(bufferView=chunk((BUR/'T_HomePrint.png').read_bytes()),mimeType='image/png'))
    doc['textures'].append(dict(source=tex[9]))
    mats={}
    def material(key):
        if key in mats:return mats[key]
        col,r,m,t,e=finishes[key]
        pbr=dict(metallicFactor=m,roughnessFactor=r)
        mat=dict(name=key,doubleSided=True,pbrMetallicRoughness=pbr)
        if t:pbr['baseColorTexture']=dict(index=tex[t])
        if key=='glass':
            mat['alphaMode']='BLEND'
            pbr['baseColorFactor']=[1,1,1,.18]
        if e:mat['emissiveFactor']=(np.array(col)/255*min(1,e/15000)).tolist()
        mats[key]=len(doc['materials'])
        doc['materials'].append(mat)
        return mats[key]
    for g in [*parts[:5],corridor_section()]:
        offset=0
        for tag,k,a,f in g.parts:
            v=g.saved[0][offset:offset+len(a)].copy() if hasattr(g,'saved') else a.copy()
            offset+=len(a)
            if g.name=='Home_Lock':tag='hinge'
            if g.name=='Home_Reveal':
                tag='reveal'
                v[:,1]+=D
            if tag=='ensuite' and v[:,2].min()>2.42:tag='ceiling'
            if tag=='loggia' and v[:,2].min()>2.66:tag='ceiling'
            if tag=='shell' and v[:,1].mean()>2 and abs(v[:,0].mean())>1.6:
                tag='leftwall' if v[0,0]<0 else 'rightwall'
            if tag.startswith('loft') and v[:,2].min()>1.79:tag+='_upper'
            assert tag!='root'
            area=v[f,:3]
            valid=np.linalg.norm(np.cross(area[:,1]-area[:,0],area[:,2]-area[:,0]),axis=1)>1e-10
            if valid.any():batches[tag][k].append((v,f[valid]))
    count=0
    for name,styles in batches.items():
        primitives=[]
        for key,items in styles.items():
            faces=[];offset=0
            for a,f in items:
                faces.append(f+offset);offset+=len(a)
            v=np.vstack([a for a,b in items])
            f=np.vstack(faces)
            used,idx=np.unique(f.flatten(),return_inverse=True)
            v=v[used];count+=len(f)
            xyz=v[:,[0,2,1]]*[1,1,-1]
            n=unit(v[:,[3,5,4]]*[1,1,-1])
            assert np.min(np.linalg.norm(n,axis=1))>.99
            color=v[:,8:11]**2.2*(.32+.68*v[:,11:12])
            if 0<finishes[key][3]<9:color/=.78
            attrs=dict(POSITION=attr(xyz,bounds=True),NORMAL=attr(n),COLOR_0=attr(np.minimum(color,1)))
            if finishes[key][3]:attrs['TEXCOORD_0']=attr(v[:,6:8],'VEC2')
            primitives.append(dict(attributes=attrs,indices=attr(idx,'SCALAR',tri=True),material=material(key)))
        node=dict(mesh=len(doc['meshes']),name=name)
        doc['meshes'].append(dict(name=name,primitives=primitives))
        j=len(doc['nodes'])
        if name=='hinge':
            node['translation']=[DOOR-PASS/2,0,0]
            t=attr(np.array([0,.25,.9,1.8,2.45,2.7]),'SCALAR',True,times=True)
            rot=[[0,math.sin(a),0,math.cos(a)] for a in [0,0,math.pi/4,math.pi/4,0,0]]
            s=attr(rot,'VEC4',times=True)
            doc['animations'].append(dict(name='Open and close',samplers=[dict(input=t,output=s)],
                                    channels=[dict(sampler=0,target=dict(node=j,path='rotation'))]))
        doc['nodes'].append(node);doc['scenes'][0]['nodes'].append(j)
    doc['buffers']=[dict(byteLength=len(block))]
    raw=json.dumps(doc,ensure_ascii=False,separators=(',',':')).encode('utf-8')
    raw+=b' '*(-len(raw)%4)
    block.extend(b'\0'*(-len(block)%4))
    GLB.write_bytes(struct.pack('<4sIIII',b'glTF',2,28+len(raw)+len(block),len(raw),0x4e4f534a)+raw+
                    struct.pack('<I4s',len(block),b'BIN\0')+block)
    print(GLB,GLB.stat().st_size,'bytes',len(batches),'parts',count,'faces')
if __name__=='__main__':
    parts=roomset()
    texture()
    rp.store_prints()
    for g in parts:g.save(occlude=g.name!='Home_Reveal',write_files=False)
    export(parts)
