"""Build the game-only inner face of the Weather13 east-residence family.
All dimensions use the input mesh's local axes. Never write to the campus.
"""
import hashlib, struct, json, math
from pathlib import Path
from itertools import product
from room_mesh import *
W=66.13
BAY=(W-.693)/18
EDGE=9.225
HALL=1.12
WIDTH=BAY/2
H=3.29
SILL=1.14
HEAD=2.643
MID=-.1
B=0.936
TOWERS=[(41,394.70,221.6,.841,.982),(43,310.75,294.53,1.,1.),(44,286.27,354.40,1.,.982),
        (45,247.93,414.40,1.,1.),(46,202.71,471.8,1.,1.)]
STAIRS=(3,14)
def xbay(i):return (i-8.5)*BAY
def floor(k):return (.222,3.584)[k] if k<2 else 6.946+(k-2)*H
def sidebays(sign):return [j for j in range(18) if j not in ((3,9,14) if sign==1 else (2,15))]
def confirm():
    from campus import meshes,geometry
    for key,count in zip(['Stonework','Garden','Street','Solar'],[12188,23924,23768,2620]):
        m=meshes['Residence_East_'+key]
        assert m['tris']==count
        assert np.allclose(m['placements'],[[x,y,0,0,s,1,t] for n,x,y,s,t in TOWERS],atol=.001)
    for n,x,y,s,t in TOWERS:
        hall=meshes['Hall_'+str(n)]
        center=T(hall['placements'][0][:2])
        assert np.linalg.norm(center-[x,y])<20
    print('Weather13 / Residence_East family confirmed:',[x[0] for x in TOWERS])

def split(poly,k,dist,positive):
    # Clip position, shading normal, original UV and tint in a single pass.
    inside=[];outside=[]
    a=poly[-1];da=(a[k]-dist)*positive
    for b in poly:
        db=(b[k]-dist)*positive
        if (da<0)!=(db<0):
            cut=a+(b-a)*(da/(da-db))
            inside.append(cut);outside.append(cut)
        (inside if db>=0 else outside).append(b)
        a,da=b,db
    return inside,outside

def east_mesh(key):
    from campus import meshes,geometry,root
    label='Residence_East_'+key
    m=meshes[label]
    v,f,slots=geometry(m)
    b=(root/(label+'.zqb')).read_bytes()
    corners=np.frombuffer(b,'<u4',offset=12+12*len(v)).reshape((-1,22))[:,1:].copy().reshape((-1,3,7))
    p=np.concatenate((v[f],corners.view('<f4')[:,:,1:6],
            corners[:,:,6:].copy().view('u1')/255.,np.zeros((len(f),3,4))),axis=-1)
    p[:,:,7]=1.-p[:,:,7]
    ix=slots.astype(int)
    def open_volume(x,y,z,sx,sy,sz):
        nonlocal p,ix
        lo=T([x,y,z])-T([sx,sy,sz])*.5;hi=lo+[sx,sy,sz]
        lower=p[:,:,:3].min(1);upper=p[:,:,:3].max(1)
        hit=((upper>lo)&(lower<hi)).all(1)
        if not hit.any():return
        partial=hit&~(((lower>=lo)&(upper<=hi)).all(1))
        new=[];mats=[]
        for q,slot in zip(p[partial],ix[partial]):
            # Use X then Z. This bounds triangle count along the long facades.
            for dim in [0,2,1]:
                if len(q)<3:break
                for plane,sign in [(lo[dim],1),(hi[dim],-1)]:
                    if len(q)<3:break
                    q,side=split(q,dim,plane,sign)
                    for j in range(1,len(side)-1):
                        new.append([side[0],side[j],side[j+1]]);mats.append(slot)
        p=p[~hit];ix=ix[~hit]
        if new:
            p=np.concatenate([p,T(new)])
            ix=np.r_[ix,mats]
    top=floor(13)
    if key=='Stonework':
        # Remove solid horizontal caps at the plinth and mouldings, not the roof.
        open_volume(0,0,(top+.08)*.5,W-.21,EDGE*2-.14,top-.28)
        for sign in [-1,1]:
            open_volume(0,sign*9.35,1.47,2.07,1.53,2.58)
    # Subtract all 11 openings in each window column in one polygon pass.
    for sign in [1,-1]:
        if key==('Garden' if sign==1 else 'Street'):continue
        for i in sidebays(sign):
            x=(xbay(i)+MID)*sign
            bounds=[(floor(k)+SILL,floor(k)+HEAD) for k in range(2,13)]
            # Slice only this column before subdividing vertically.
            mn=p[:,:,:3].min(1);mx=p[:,:,:3].max(1)
            keep=(mn[:,0]>=x+B)|(mx[:,0]<=x-B)|(mx[:,2]<=bounds[0][0])|(mn[:,2]>=bounds[-1][1])
            keep|=mx[:,1]<9.11 if sign==1 else mn[:,1]>-9.11
            outside=p[keep];ms=ix[keep];p=p[~keep];ix=ix[~keep]
            for l,h in bounds:open_volume(x,sign*9.55,(l+h)/2,2*B,1.21,h-l)
            p=np.concatenate([outside,p]);ix=np.r_[ms,ix]
    keep=np.linalg.norm(np.cross(p[:,1,:3]-p[:,0,:3],p[:,2,:3]-p[:,0,:3]),axis=1)>1e-8
    p=p[keep];ix=ix[keep]
    p[:,:,3:6]=unit(p[:,:,3:6])
    serialize('Home_'+key,p.reshape(-1,16),np.column_stack([np.arange(len(p)*3).reshape(-1,3),ix]),
              [str(i) for i in range(len(m['slots']))],.65 if key=='Stonework' else .25,shell=label)

def frame_shell():
    confirm()
    for name in ('Stonework','Street','Garden'):east_mesh(name)

if __name__=='__main__':
    frame_shell()
    Path('Art/bake/home_shell.json').write_text(json.dumps(models))
