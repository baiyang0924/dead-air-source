from pathlib import Path
import json, math, struct, os
import numpy as np
root=Path(os.environ.get('CAMPUS_SOURCE','F:/ZQStudio/Weather13/BuildData/Scene'))
cat=json.loads((root/'catalog.json').read_text('utf8'))
meshes={m['name']:m for m in cat['meshes']}
def geometry(m):
    blob=(root/(m['name']+'.zqb')).read_bytes()
    magic,n,t=struct.unpack_from('<III',blob)
    assert magic==0x3442515a and t==m['tris'] and 12+n*12+t*88==len(blob),m['name']
    v=np.frombuffer(blob,'<f4',count=n*3,offset=12).reshape(-1,3)
    raw=np.frombuffer(blob,'<u4',offset=12+n*12).reshape(-1,22)
    return v,raw[:,1::7],raw[:,0]
def transformed(v,p):
    x,y,z,a,sx,sy,sz=p
    a=math.radians(a)
    c,s=math.cos(a),math.sin(a)
    return v @ np.array([[sx*c,sx*s,0],[-sy*s,sy*c,0],[0,0,sz]],np.float32) + np.float32([x,y,z])
def meshinfo():
    groups={}
    for m in cat['meshes']:
        name=m['name']
        gr=m['group']
        if not m['placements']: continue
        v,tri,slots=geometry(m)
        lo,hi=v.min(0),v.max(0)
        import itertools
        b=np.asarray(list(itertools.product(*zip(lo,hi))))
        points=np.concatenate([transformed(b,p) for p in m['placements']])
        l,h=points.min(0),points.max(0)
        print(gr.split()[0],name,'Y' if m.get('solid',True) else '-',len(m['placements']),*[round(float(f),1) for f in (*l,*h)],','.join(m['slots'][:5]))
        if gr not in groups:groups[gr]=[l,h,0,0]
        r=groups[gr];r[0]=np.minimum(l,r[0]);r[1]=np.maximum(h,r[1]);r[2]+=len(m['placements']);r[3]+=len(m['placements'])*m['tris']
    for gr,(l,h,count,t) in sorted(groups.items()): print('GROUP',gr,count,f'{t:,}',*[round(float(f),1) for f in (*l,*h)])
if __name__=='__main__': meshinfo()

