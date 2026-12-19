from fieldart import *
from support import poses,foregrips
from variants import derive,change_magazine,optic_mount,muzzle as cap
from detail import Rig,devices,saddle,rolling_kit
from rigging import packs, equipment, instruments, fragments
def firearms():
    rows=[]
    for k in ['m4a1','scarl','ak47','mp5a5','vss','m24','awm','shotgun','p226','m1911']:
        m=Model(k)
        grip=m.pose[m.names['GripR']][:3,3]
        gl=m.pose[m.names.get('GripL',m.names['GripR'])][:3,3]
        mx=m.pose[m.names.get('MuzzleSocket',m.names.get('MuzzleDeviceTip',0))][:3,3]
        guns={code:Mesh('W_'+k+'_'+code) for code in ['Body','Left','Right','Mag','Action']}
        magpos=np.zeros(3)
        for i,l,t,v,n,uv,f,j,w in m.primitives():
            name=m.nodes[i]['name']
            if 'Spare' in name or 'GlassGeometry' in name or ('RearIron' in name and k!='ak47'):continue
            p=(v-grip)@GUN.T*50.
            if k=='m4a1' and name=='Body':
                # Compress the front post down to the handguard, preserving
                # every seam in the source mesh and leaving the sight clear.
                movable=(p[:,0]>35.6)&(p[:,2]>7.21)
                p[movable,2]=7.21+(p[movable,2]-7.21)*.202
            if k=='ak47' and 'FrontIron' in name:
                p[:,2]=6.31+(p[:,2]-6.31)*.53
            if name=='Body':
                # These three rifles arrive with a baked scope. Keep a single
                # interchangeable optic at the new mounting point.
                if k=='m24' and t in (6,7):continue
                if k=='awm' and t==2:continue
                if k=='vss' and p[:,2].max()>8.:continue
                if k in ('scarl','mp5a5'):
                    top=10.56 if k=='scarl' else 10.31
                    up=p[:,2]>top
                    p[up,2]=top+(p[up,2]-top)*.16
            ma=resolve(m,t);u=uv_of(m,t,uv)
            if j is not None:
                isleft=(w*((j<=6)|((j>=14)&(j<=39)))).sum(1)
                mask=np.mean(isleft[f],axis=1)>.5
                for cat,sub in [('Left',f[mask]),('Right',f[~mask])]:
                    guns[cat].add(ma,p,n@GUN.T,u,sub)
            else:
                kind='Mag' if 'Magazine' in name else 'Action' if re.search('Charging|BoltHardware|PumpGeometry',name) else 'Body'
                if kind=='Mag':magpos=(p.min(0)+p.max(0))/2
                guns[kind].add(ma,p,n@GUN.T,u,f)
        saddle(guns['Body'],k)
        for g in guns.values():g.save()
        if guns["Mag"].count and k not in ("p226","m1911"):change_magazine(guns["Mag"],"W_"+k+"_Pull")
        derive(k,guns)
        muzzle=(mx-grip)@GUN.T*50
        if k=='ak47':muzzle[0]=62.5
        socket=poses(m,guns["Left"],grip)
        rows.append([k,*muzzle,*((gl-grip)@GUN.T*50),*magpos,*socket])
    (content/'weapons.tsv').write_text('\n'.join('\t'.join(str(i) if type(i)==str else f'{i:.3f}' for i in r) for r in rows),'utf8')
    m=Model('optics')
    opts={1:('Holo',49.),6:('Micro',40.),11:('Scope',53.),16:('Sniper',34.)}
    parts={i:Mesh('O_'+n) for i,(n,s) in opts.items()}
    for i,l,t,v,n,uv,f,j,w in m.primitives():
        parts[i].add(resolve(m,t),v@GUN.T*opts[i][1],n@GUN.T,uv_of(m,t,uv),f)
    optic_mount(parts[16])
    for p in parts.values():p.save()
    for k,name,origin in [('hand-grenade','Grenade',[0,.046,0]),('rocket-launcher','Launcher',[0,.058,-.15])]:
        m=Model(k);item=Mesh('W_'+name)
        for i,l,t,v,n,uv,f,j,w in m.primitives():
            item.add(resolve(m,t),(v-origin)@BODY.T*100,n@BODY.T,uv_of(m,t,uv),f)
        equipment(item,name)
        item.save()
def vehicles():
    mounts=[]
    # The source has a separate body, rotating cupola and elevating barrel.
    # The exported pivot nodes have lost their vertical translations. Restore
    # their hinges in model space before serialising the three UE assemblies.
    m=Model('abrams')
    ratio=66.2
    tank=[Mesh('V_Tank_'+str(i)) for i in range(3)]
    off=np.asarray([[.191,0.,-.753],[.191,2.19,-.927],[.211,2.62,1.841]])
    for i,l,t,v,n,uv,f,j,w in m.primitives():
        part={31:1,32:2}.get(m.parent[i],0)
        tank[part].add(resolve(m,t),(v-off[part])@BODY.T*ratio,n@BODY.T,uv_of(m,t,uv),f)
    for i,node in enumerate(tank):
        node.save()
        mounts.append(['Tank',i,*((off[i]-off[0])@BODY.T*ratio)])
    for k,tag,ratio in [('apc-8x8','APC',84.),('mrap-4x4','MRAP',70.)]:
        m=Model(k)
        nodes={i:Mesh('V_'+tag+'_'+str(i)) for i in range(len(m.nodes))}
        for i,l,t,v,n,uv,f,j,w in m.primitives():
            off=m.pose[i][:3,3] if i else np.zeros(3)
            nodes[i].add(resolve(m,t),(v-off)@BODY.T*ratio,n@BODY.T,uv_of(m,t,uv),f)
        rolling_kit(nodes,m,tag,ratio,BODY)
        for i,obj in nodes.items():
            obj.save()
            loc=m.pose[i][:3,3]@BODY.T*ratio if i else np.zeros(3)
            mounts.append([tag,i,*loc])
    m=Model('uh60')
    # Original rotor, hub and tail form separate rigid assemblies.
    node=[Mesh('V_Heli_'+str(i)) for i in range(3)]
    ratio=398.
    frame={}
    off=np.array([[-.517,-.395,0],[-.5195,.216,0],[1.226,.245,-.040]])
    for i,l,t,v,n,uv,f,j,w in m.primitives():
        if i not in (11,12,13,14,29,30,31,32,33,34,35,36,40,41,42,43,44,45,46,47,50):continue
        if i in (42,43,44,50):frame[i]=((v-off[0])@HELI.T*ratio,n@HELI.T,f)
        r=1 if i in [31,32,33,34,35] else 2 if i==13 else 0
        if r==2:off[2,:]=(v.min(0)+v.max(0))/2
        node[r].add(resolve(m,t),(v-off[r])@HELI.T*ratio,n@HELI.T,uv_of(m,t,uv),f)
    from rotorcraft import fittings
    fittings(node[0],frame)
    scale=1.125
    for i,obj in enumerate(node):
        for v,f in obj.parts:v[:,:3]*=scale
        obj.save();mounts.append(['Heli',i,*((off[i]-off[0])@HELI.T*ratio*scale)])
    (content/'mounts.tsv').write_text('\n'.join('\t'.join(str(i) if type(i) in (int,str) else f'{i:.4f}' for i in r) for r in mounts),'utf8')
def effects():
    tex(Image.open('Art/plan.png'),'UI','T_Campus')
    for i,f in enumerate(['explosion01_5x5','wispysmoke02_8x8','flame03_16x4']):
        img=Image.open('Art/ambience/vfx/'+f+'.webp')
        print('FX',i,img.size,img.mode)
        tex(img,'FX','T_FX'+str(i))
    # A dense, irregular faceted rock for each of several debris sizes.
    import trimesh
    rg=np.random.default_rng(48203)
    noise=rg.normal(size=(512,512)).astype('f4')
    G=np.clip(147+24*noise+nd.gaussian_filter(noise,10)*390+nd.gaussian_filter(noise,2)*87,0,255)
    D=Image.fromarray(np.uint8(G[:,:,None]*[.99,.94,.87]))
    gy,gx=np.gradient(G);N=np.stack([-gx*.012,gy*.012,np.ones_like(G)],axis=2)
    N/=np.maximum(1.e-6,np.linalg.norm(N,axis=2,keepdims=True))
    n=Image.fromarray(np.uint8(127.5+N*127.4))
    mat=finish('I_Scree',D,n,solid((214,226,4)))
    for i in range(5):
        v=rg.uniform(-.99,.99,(22,3))
        v[:,2]=np.where(v[:,2]>0,rg.uniform(.30,1,len(v)),rg.uniform(-1,-.38,len(v)))
        hull=trimesh.convex.convex_hull(v)
        pos=hull.vertices[hull.faces].reshape((-1,3))
        # glTF to UE reflection.
        pos=pos@BODY.T
        normal=np.repeat(hull.face_normals,3,axis=0)@BODY.T
        mesh=Mesh('R_'+str(i));mesh.add(mat,pos*50,normal,(pos[:,:2]+pos[:,2:3]*.37)*.49,np.arange(len(pos)).reshape(-1,3));mesh.save()
    for tag,rad,depth in [('Can',1.97,16.5),('Brake',1.5,7),('Case',.45,2.8)]:
        mesh=Mesh('A_'+tag)
        cap(Rig(mesh),tag,rad,depth)
        mesh.save()
if __name__=='__main__':
    soldier()
    firearms()
    foregrips()
    vehicles()
    packs()
    instruments()
    devices()
    effects()
    fragments()
    from hangar import build
    build()
    # A partial equipment bake must preserve separately imported pieces.
    catalog=content/'models.list'
    keys={k for k in spec['models'] if not k.startswith('SK_')}
    if catalog.exists():
        keys.update(k for k in catalog.read_text('utf8').splitlines()
                    if k.startswith(('Break_','Rift_')) or k=='V_Curtain')
    catalog.write_bytes(('\n'.join(sorted(keys))+'\n').encode('utf8'))
    (cache/'field.json').write_text(json.dumps(spec,ensure_ascii=False,indent=1),'utf8')
    print('PBR textures',len(spec['textures']),'materials',len(spec['materials']),'models',len(spec['models']))
