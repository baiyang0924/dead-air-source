"""Make transient moving scenery from the author's original surface data.
Only reads the campus. Positions, colour, UVs and normals are interpolated
together at each seam. Discard tiny degenerate boundary triangles.
"""
from pathlib import Path
from functools import lru_cache
import numpy as np,json
from campus import root,meshes,geometry
from home_shell import split
from room_mesh import serialize,unit,BUR,models

out=Path('Game/Content/FieldData')
rows=[]

@lru_cache(None)
def original(name):
    m=meshes[name]
    assert all(abs(p[3])<1e-6 and min(p[4:])>0 for p in m['placements'])
    v,f,mat=geometry(m)
    b=(root/(name+'.zqb')).read_bytes()
    raw=np.frombuffer(b,'<u4',offset=12+12*len(v)).reshape((-1,22))[:,1:].copy().reshape((-1,3,7))
    p=np.concatenate([v[f],raw.view('<f4')[:,:,1:6],raw[:,:,6:].copy().view('u1')/255.,np.zeros((len(f),3,4))],axis=2)
    p[:,:,7]=1.-p[:,:,7]
    return p,mat,np.asarray(m['placements'][0][:3]),v.min(0),v.max(0)

def piece(source,side,z,at,edge=0.,sx=(0.,1.),sy=(0.,1.),tag=0):
    p,ix,offset,lo,hi=original(source)
    dims=hi-lo
    x0,x1=lo[0]+np.array(sx)*dims[0]
    y0,y1=lo[1]+np.array(sy)*dims[1]
    if edge:
        if side==0:x0=hi[0]-edge
        if side==1:y1=lo[1]+edge
        if side==2:x1=lo[0]+edge
        if side==3:y0=hi[1]-edge
    # Several pieces share a source mesh and occupy disjoint artist volumes.
    for i,(a,b) in enumerate([(x0,x1),(y0,y1),z]):
        for k,sign in [(a,1),(b,-1)]:
            d=(p[:,:,i]-k)*sign
            keep=d.min(1)>=0
            clip=(~keep)&(d.max(1)>0)
            tris=[];mats=[]
            for q,j in zip(p[clip],ix[clip]):
                poly,_=split(q,i,k,sign)
                for t in range(1,len(poly)-1):
                    tris.append([poly[0],poly[t],poly[t+1]])
                    mats.append(j)
            p=p[keep];ix=ix[keep]
            if tris:
                p=np.concatenate([p,np.asarray(tris)])
                ix=np.concatenate([ix,np.asarray(mats)])
    keep=np.linalg.norm(np.cross(p[:,1,:3]-p[:,0,:3],p[:,2,:3]-p[:,0,:3]),axis=1)>1.e-7
    ix=ix[keep];p=p[keep]
    assert len(p)>0,source
    center=(p[:,:,:3].min((0,1))+p[:,:,:3].max((0,1)))*.5
    p[:,:,:3]-=center
    p[:,:,3:6]=unit(p[:,:,3:6])
    keys,mapping=np.unique(ix,return_inverse=True)
    key='Break_%02d'%len(models)
    faces=np.column_stack([np.arange(len(p)*3).reshape(-1,3),mapping])
    serialize(key,p.reshape(-1,16),faces,[str(k) for k in keys],0,shell=source)
    if source.startswith('Teaching_'):labels=range(12,20)
    elif source.startswith('Residence_East_'):labels=range(36,41)
    else:labels=[10 if source.startswith('Tower_') else 11]
    poses=meshes[source]['placements']
    assert len(poses)==len(labels)
    for group,pose in zip(labels,poses):
        c=center*np.array(pose[4:])+np.array(pose[:3])
        rows.append([key,group,*[round(float(v),5) for v in c],side,round(at,5),tag,*pose[4:]])

def build():
    # Spire, two pieces of the lantern and the four clock surrounds.
    piece('Tower_Lantern',2,(53.4,70),.0,tag=1)
    for i in range(2):piece('Tower_Lantern',2*i,(48.35,53.4),.174+i*.026,sx=(i*.5,(i+1)*.5))
    for i in range(4):
        piece('Tower_Horologium',i,(42.8,48.79),.26+i*.008,edge=1.42,tag=2)
    for i,(a,b) in enumerate([(31.4,42.9),(19.8,31.4),(8.4,19.8)]):
        for j in range(4):
            piece('Tower_LimestoneShaft',j,(a,b),.355+.158*i+.011*j,edge=1.95,tag=3)
    piece('Forum_Loggia',1,(13.94,19.2),.215,tag=4)
    piece('Forum_Inscription',1,(14.0,19.2),.215,tag=4)
    # Each column tips separately after the pediment. All timing entries
    # are fractional animation cues on the same in-engine set.
    for i in range(4):
        piece('Forum_Loggia',1,(.37,13.94),.394+.047*i,sx=(i*.25,(i+1)*.25),tag=5)
    for i in range(4):
        piece('Forum_Peristyle',3,(7.8,21.8),.19+.05*i,edge=3.25,sx=(i*.25,(i+1)*.25),tag=3)
    for i in range(3):
        piece('Forum_EastHall',1,(2.23,13.),.456+.036*i,edge=2.48,sx=(i/3,(i+1)/3),tag=3)
    assert len(rows)==32
    # The artist's repeated facade pieces are shared between like buildings.
    # Bake geometry once per piece and reuse each original transform including
    # non-uniform scale. Timing is adjusted to each copy's own damage bands.
    def panel(name,side,a,b,cuts,role,height):
        for i,(start,end) in enumerate(zip(cuts,cuts[1:])):
            piece(name,side,(a,b),max(0.,.88*(1.-(.4*a+.6*b)/height)),sx=(start,end),tag=role)
    for name,side in [('Teaching_Facade',1),('Teaching_Courtyard',3)]:
        for h,z in enumerate([(.25,9.42),(9.42,22.45)]):
            panel(name,side,*z,[0,.22,.39,.61,.8,1] if h else [0,.17,.41,.56,.74,1],6,23.25)
    panel('Teaching_Tilework',3,19.2,24.,[0,.147,.375,.568,.828,1],7,23.25)
    for west in [True,False]:
        for z in [(12.72,19.26),(4.58,12.72)]:
            piece('Teaching_Gables',2 if west else 0,z,.88*(1.-sum(z)/46.5),edge=1.92,tag=6)
    assert len(rows)==32+29*8
    for name,side in [('Residence_East_Garden',1),('Residence_East_Street',3)]:
        for h,z in enumerate([(3.5,16.8),(16.8,30.1),(30.1,43.41)]):
            panel(name,side,*z,[0,.186,.361,.584,.775,1] if h%2==0 else [0,.152,.42,.642,.84,1],6,47.4)
    panel('Residence_East_Solar',3,42.95,48.,[0,.21,.49,.77,1],7,47.4)
    assert len(rows)==434 and len(models)==95
    (BUR/'breakaway.json').write_text(json.dumps(dict(models=models),indent=1),'utf8')
    (out/'breakaway.tsv').write_bytes((''.join('\t'.join(map(str,row))+'\n' for row in rows)).encode('utf8'))
    path=out/'models.list'
    keys=set(n for n in path.read_text('utf8').splitlines() if not n.startswith('Break_'))
    keys.update(models)
    path.write_bytes(('\n'.join(sorted(keys))+'\n').encode('utf8'))
    print('Moving pieces',len(rows),'triangles',sum(m['faces'] for m in models.values()))

if __name__=='__main__':build()
