"""Whiteout prop, concrete sections and weathered fins for the staged collapse.
Builds only the additional game assets in Art/bake. All lengths are artist units.
"""
from fieldart import Mesh,cache,spec,content,tex
from detail import Rig
from hangar import loft
import numpy as np
from scipy import ndimage as nd
import math, json, trimesh
from PIL import Image

STONE,RED,REBAR,ASH,PAINT,FLASH,SIGNAL=['I_Q_'+k for k in ('Grout','Masonry','Alloy','Cinders','Ceramic','Lamp','Signal')]
def pigments():
    colors=[(STONE,[142,136,124],.84,.024),(RED,[131,74,51],.77,.054),(REBAR,[63,61,58],.48,.69),
            (ASH,[67,63,58],.93,.011),(PAINT,[185,186,176],.38,.29),(FLASH,[255,157,49],.29,.14),(SIGNAL,[183,50,22],.43,.29)]
    for i,(k,c,rough,metal) in enumerate(colors):
        rng=np.random.default_rng(93578+117*i)
        n=512
        def grain(s):
            g=nd.gaussian_filter(rng.standard_normal((n,n)).astype('f'),s,mode='wrap')
            return g/g.std()
        sand,dust,stone,coarse,ash,oil=map(grain,(0,.97,2.76,11,30,(1.4,5.5)))
        fleck=np.clip((sand+stone*.3-1.81)*1.8,0,1)
        pits=np.clip((-dust-coarse*.27-1.46)*1.77,0,1)
        bevel=stone*.084+sand*.043+dust*.056+fleck*.225-pits*.32+coarse*.091+ash*.096
        light=bevel+ash*.052
        if k==RED:
            y,x=np.indices((n,n))
            edge=np.minimum(abs((x+64*(y//64))%128-64),abs(y%64-32))
            grout=(edge<2.15)
            bevel+=grout*-.52
            light+=grout*.57
        if k in (REBAR,PAINT,FLASH,SIGNAL):
            scrapes=np.clip((oil-2.09)*1.5,0,1)
            bevel=bevel*.074+oil*.009-scrapes*.18
            light=dust*.018+ash*.038+coarse*.019+scrapes*.29
        dy,dx=np.gradient(bevel)
        normal=np.stack([-dx,dy,1+np.zeros_like(dx)],2)
        normal/=np.linalg.norm(normal,axis=2,keepdims=True)
        rgb=np.float32(c)*(1+light[:,:,None])
        orm=np.stack([.95+bevel*.23,rough+bevel*.26+oil*.02,metal+oil*.024],axis=2)
        spec['materials'][k]=[tex(Image.fromarray(np.clip(a,0,255).astype('uint8')),kind,'T_Q_'+k[4:]+'_'+kind)
                          for kind,a in [('D',rgb),('N',127.5+normal*127.44),('P',orm*255)]]
    rng=np.random.default_rng(66672)
    base=rng.random((256,256))
    # Two neighbouring Z slices are interpolated by the volume material.
    rgba=np.stack((base,np.roll(base,(-43,-29),axis=(0,1)),rng.random((256,256))),axis=2)
    Image.fromarray(np.uint8(rgba*255)).save(cache/'Q_noise.png')

def stone(g,c,s,k,rng,twist=0):
    n=int(rng.integers(6,10))
    ring=np.arange(n)*math.tau/n
    skew=rng.uniform(.59,1,(n,1))
    a=np.column_stack((np.sign(np.sin(ring))*np.abs(np.sin(ring))**.51,
                       np.sign(np.cos(ring))*np.abs(np.cos(ring))**.51))*skew
    def layer(z):
        return np.column_stack((a*(.86+.18*rng.random((n,2))),z*rng.uniform(.27,.51,n)))
    points=np.vstack([layer(1),layer(-1)])*np.array(s)*(.57,.57,1)
    g.add(trimesh.convex.convex_hull(points),k,c,(0,0,twist))

def ruins():
    for j in range(6):
        mesh=Mesh('Rift_'+str(j));g=Rig(mesh);rng=np.random.default_rng(j+62372)
        if j==0: # window return, a fractured reveal and its narrow lip
            g.box((0,-7,32),(91,19,21),STONE,bevel=1.4)
            g.box((-34,-8,-7),(20,18,59),STONE,bevel=.7)
            g.box((16,-7,-29),(45,17,12),RED,bevel=.86)
            for x in (-21,4,37):g.box((x,-6,0),(2.4,2.5,55),REBAR)
            for z in (21,-20,12):g.box((8,-6,z),(62,2.6,2.53),REBAR)
            for x in (17,31):
                g.loop([(x,-13,38),(x,-12,43),(x-4,-15,53),(x+3,-12,62)],.67,REBAR,6)
            for x in (-35,11,39):
                stone(g,(x,-9,-34),(21,17,14),STONE,rng)
        if j==1:
            stone(g,(0,0,0),(110,84,19),STONE,rng)
            stone(g,(4,2,-9),(81,98,13),ASH,rng)
            for i in range(4):
                t=-34+i*19
                g.loop([(-53,t,-9),(-24,t,0),(28,t,0),(42,t-3,1),(56,t+2,rng.uniform(-11,13))],.62,REBAR,6)
        if j==2:
            g.box((0,0,0),(94,7,11),REBAR,(5,0,0))
            g.box((0,0,6),(94,16,2.1),REBAR)
            g.box((0,0,-6),(94,16,2.1),REBAR)
            g.loop([(-39,0,6),(-34,-7,26),(20,-8,21),(31,-5,31)],.83,REBAR,6)
            stone(g,(-25,-6,-5),(38,32,33),ASH,rng)
            stone(g,(25,-4,-5),(22,25,21),STONE,rng)
        if j==3:
            # Larger rubble heaps are rendered in place after the falling edit.
            for n in range(19):
                x,y=rng.uniform(-1,1,2)
                f=1.18-.38*(x*x+y*y)
                stone(g,(x*39,y*37,2+6*f),(rng.uniform(18,48),rng.uniform(19,45),f*rng.uniform(9,21)),
                    [ASH,RED,STONE,ASH,ASH][n%5],rng,rng.uniform(0,162))
            g.loop([(-33,9,3),(11,7,20),(31,-4,16),(59,-6,26)],.94,REBAR,6)
        if j==4:
            stone(g,(0,0,0),(115,92,89),ASH,rng)
            stone(g,(-18,11,4),(64,69,104),RED,rng)
        if j==5: # recognisable clock bezel carried away with its masonry
            g.rod((0,-6,0),(0,5,0),47,STONE,40)
            g.roll((0,-6,0),47,3.18,(90,0,0),REBAR,40)
            g.roll((0,-7,0),37,.65,(90,0,0),REBAR,40)
            for n in range(60):
                a=n*math.tau/60
                g.box((40*math.sin(a),-7,40*math.cos(a)),(2.58 if n%5==0 else .8,1.9,9 if n%5==0 else 3.6),REBAR,(0,6*n,0))
            g.rod((0,-9,0),(-16,-9,14),1.82,REBAR)
            g.rod((0,-10,0),(12,-10,31),1.1,REBAR)
            g.rod((0,-6,0),(0,-12,0),3.26,REBAR)
        mesh.save()

def icon():
    # The single drop is a fictional white ceramic signal capsule with four
    # segmented arcs around an exposed amber core, modelled in object space.
    mesh=Mesh('V_Curtain');g=Rig(mesh)
    loft(g,[(-267,0,46,46),(-219,0,61,61),(-162,0,79,79),(146,0,78,78),(195,0,66,66),(254,0,32,32),(264,0,10,10)],REBAR,48)
    for x,r in [(-219,66),(-168,80),(-119,81),(-75,81),(38,81),(89,81),(151,80),(195,68)]:
        g.roll((x,0,0),r,3.3,(0,90,0),FLASH if x in (-119,-75,151) else SIGNAL,44)
    for x,w in [(-145,40),(-22,92),(64,37),(119,55)]:
        g.rod((x-w/2,0,0),(x+w/2,0,0),80,PAINT,48)
    for i in range(12):
        a=math.tau*i/12;d=(math.cos(a),math.sin(a));rot=(i*30,0,0)
        def at(x,l):return (x,l*d[0],l*d[1])
        g.box(at(-98,79),(35,7,18),SIGNAL if i%3 else FLASH,rot,1.5)
        if i%3==0:
            g.loop([at(-251,50),at(-230,88),at(-179,94),at(-132,81)],6,PAINT,10)
            g.box(at(-199,94),(53,3,8),FLASH,rot,1)
            g.box(at(24,82),(147,6,10),REBAR,rot,2)
            g.box(at(51,86),(60,2,5),FLASH,rot,.5)
        g.box(at(110,80),(17,4,13),SIGNAL,rot,1)
        for x in (-160,-56,31,138):g.rod(at(x,78),at(x,83),2.1,REBAR,8)
    g.rod((-270,0,0),(-266,0,0),40,FLASH,40)
    g.roll((243,0,0),40.8,4,(0,90,0),SIGNAL,46)
    mesh.save()

def finish_set(path='curtain'):
    names=content/'models.list'
    items=set(names.read_text('utf8').splitlines())
    items.update(spec['models'])
    names.write_bytes(('\n'.join(sorted(items))+'\n').encode('utf8'))
    (cache/(path+'.json')).write_text(json.dumps(spec,indent=1),'utf-8')
if __name__=='__main__':
    pigments();ruins();icon();finish_set()
