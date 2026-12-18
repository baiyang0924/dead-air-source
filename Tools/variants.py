"""Visual variants for the fictional loadouts. Build directly from the same
authored UVs, preserving normal maps, metalness, patina and occlusion."""
import math
import numpy as np
from PIL import Image
from fieldart import Mesh,cache,tex,spec
from detail import Rig

# Family variants deliberately share the same animation markers.
variants={
    'm4a1':{5:(1.06,1.03,.75)},'mp5a5':{6:(1.23,1.22,1.16)},
    'shotgun':{7:(.79,.81,.82)},'ak47':{8:(.87,1.05,.93),10:(1.15,1.07,.87)},
    'scarl':{9:(.49,.56,.5),15:(.63,.68,.73)},'vss':{11:(.78,.86,.73)}
}

def coat(key,tint,slot):
    if key.startswith("I_Detail"):return key
    name='I_Field%02d_'%slot+key[2:]
    if name in spec['materials']:return name
    d,n,m=spec['materials'][key]
    with Image.open(cache/(d+'.png')) as im:img=np.asarray(im.convert('RGB'),dtype=np.float32)
    luminance=img@np.float32([.25,.63,.12])
    # Keep highlights along worn edges and the darkest cut lines.
    mask=np.clip((226-luminance)/39,0.,1.)*np.clip(luminance/24,0.,1.)
    sat=.1 if slot in (9,10,15) else .41
    paint=(luminance[:,:,None]*(1.-sat)+img*sat)*np.float32(tint)
    diffuse=Image.fromarray(np.clip(img+(paint-img)*mask[:,:,None],0,255).astype('u1'))
    spec['materials'][name]=[tex(diffuse,'D'),n,m]
    return name

def light(g,x,y,z):
    s=1 if y>=0 else -1
    g.box((x,y-s*1.22,z),(5,1.87,2.12),'band',bevel=.24)
    for p in (x-1.44,x+1.44):
        g.box((p,y-s*.53,z),(1.22,1.72,2.82),'ink',bevel=.19)
        g.rod((p,y,z+.88),(p,y+s*.55,z+.88),.37,'bolt',8)
    g.rod((x-4.4,y,z),(x+4.07,y,z),1.09,'ink',24)
    for t in [-4.5,-3.9,-3.2,-2.81,2.62,3.65,4.41]:
        g.roll((x+t,y,z),1.095,.116,(0,90,0),'band',24)
    g.rod((x+3.85,y,z),(x+5.1,y,z),1.35,'band',28)
    g.rod((x+5.1,y,z),(x+5.18,y,z),1.14,'ink',28)
    g.rod((x+5.18,y,z),(x+5.23,y,z),.97,'lens',28)
    g.loop([(x-4.24,y,z),(x-5.7,y,z+.56),(x-6.2,y*.83,z+1.72),(x-5.3,y*.28,z+2.14)],.128,'tire')

def supports(g,x,z):
    # Two folded legs with rubber pads, a hinge and a spring.
    g.box((x,0,z-1.18),(3.4,3.34,2.21),'band',bevel=.47)
    for s in (-1,1):
        y=s*2.04
        g.rod((x,0,z-2),(x,y*1.28,z-2),1.16,'ink',22)
        g.rod((x,y*1.28,z-2),(x,y*1.48,z-2),.59,'bolt',8)
        g.rod((x,y,z-2),(x+6,y*1.21,z-2.17),.657,'band')
        g.rod((x+5.8,y*1.21,z-2.17),(x+10,y*1.31,z-2.34),.455,'bolt')
        for i in range(10):
            g.roll((x+.91+i*.33,y*(1.03+i*.0115),z-2.1),.68,.124,(0,90,0),'bolt',12)
        g.rod((x+9.8,y*1.31,z-2.34),(x+12.6,y*1.36,z-2.4),.775,'tire',14)

def wrap(g,x,y,z,r,count):
    for i in range(count):
        g.rod((x+i*1.07,y,z),(x+1.24+i*1.07,y,z),r+.05*math.sin(i*2.11),'web' if i%5!=3 else 'dust',22)
        g.roll((x+i*1.07,y,z),r,.056,(0,86+i%5,0),'band',20)

def kit_body(g,slot):
    if slot==5:
        light(g,34.8,-3.26,5.2)
        for x in (18.1,19,19.9,20.8,21.7):
            g.box((x,-2.37,4.97),(.58,.52,2.38),'case',rot=(0,-18,0),bevel=.14)
    elif slot==6:
        light(g,29,3.11,5.41)
        g.box((21.7,-1.98,4.62),(6.32,.94,2.75),'case',bevel=.3)
        for x in (19.6,23.4):g.rod((x,-2.22,4.62),(x,-2.66,4.62),.48,'ink',6)
    elif slot==7:
        g.box((8.7,-3.38,1.27),(11.84,.98,3.9),'ink',bevel=.34)
        for i in range(5):
            x=4.34+i*2.17
            g.rod((x,-4.52,-1.96),(x,-4.52,4.19),.872,'med',18)
            g.rod((x,-4.52,-1.98),(x,-4.52,-.73),.913,'ring',18)
            g.roll((x,-4.52,-1.94),.9,.10,(0,0,0),'bolt',18)
            g.rod((x,-4.52,.26),(x,-4.52,2.92),.99,'band',18)
    elif slot==8:
        supports(g,48,4.72)
        for i in range(3):g.roll((44.82+i*.78,0,5.25),1.8,.25,(0,90,0),'bolt',22)
        wrap(g,28.2,0,5.74,2.47,4)
    elif slot==9:
        supports(g,42.3,5.4)
        g.box((24.02,-2.18,6.05),(12.34,1.53,2.91),'ink',bevel=.41)
        for x in range(19,30,2):g.box((x,-2.98,6.1),(.98,.148,1.78),'band',rot=(0,21,0),bevel=.06)
        for x in (37.9,39.2,40.5):g.roll((x,0,5.64),2.5,.19,(0,90,0),'band',28)
    elif slot==10:
        light(g,40.7,-3.1,5.3)
        g.box((-13.7,0,4.35),(13.31,4.24,2.38),'case',bevel=.77)
        for x in (-18.3,-9.7):g.box((x,0,3),(1.57,4.42,5.23),'web',bevel=.55)
    elif slot==11:
        wrap(g,38.94,0,4.62,2.38,14)
        for x in [40.3,50.4]:
            g.rod((x,0,4.62),(x+1.4,0,4.62),2.58,'band',32)
    elif slot==15:
        light(g,35.7,-3.53,6.38)
        g.box((24.3,-2.38,6.33),(7.15,.93,2.54),'band',bevel=.35)
        for i in range(7):
            g.box((21.68+i*.87,-2.85,6.33),(.44,.43,2.24),'ink',rot=(0,-6,0),bevel=.14)

def drum(g,slot):
    if slot==8:
        g.box((17.57,0,-3),(6.72,2.38,12.64),'ink',bevel=.31)
        x=19.55;z=-11.45
        g.rod((x-4.4,0,z),(x+4.4,0,z),7.75,'band',48)
        for s in (-1,1):
            g.roll((x+4.32*s,0,z),7.69,.39,(0,90,0),'ink',44)
            g.rod((x+4.4*s,0,z),(x+4.74*s,0,z),7.09,'case',44)
            g.rod((x+4.74*s,0,z),(x+5*s,0,z),2.13,'ink',22)
            for i in range(12):
                t=i*math.pi/6
                g.rod((x+4.94*s,2.5*math.cos(t),z+2.5*math.sin(t)),(x+4.94*s,6.35*math.cos(t),z+6.35*math.sin(t)),.31,'band',9)
    elif slot==9:
        g.box((13.98,0,-2.9),(6.6,2.38,10.27),'ink',bevel=.39)
        g.box((13.85,0,-11.64),(10.11,10.32,13.72),'shell',bevel=1.16)
        g.box((13.85,0,-5.28),(10.38,10.59,1.84),'band',bevel=.31)
        for x in [10.69,17.04]:
            g.box((x,0,-11.62),(1.59,10.59,13.81),'web',bevel=.33)
            g.box((x,-5.4,-7.7),(2.27,.38,2.4),'ink',bevel=.19)
        g.box((13.98,-5.31,-11.2),(4.26,.24,2.11),'ring',bevel=.08)
        for x in range(13):g.box((12.31+x*.27,-5.46,-11.22),(.1,.1,.74 if x%3 else 1.02),'band')
    elif slot==6:
        for x in [15.47,17.61]:
            g.box((x,0,-8.25),(1.66,4.09,4.54),'band',rot=(0,-14,0),bevel=.37)
            g.rod((x,-1.98,-8.25),(x,-2.44,-8.25),.55,'bolt',8)

def derive(name,parts):
    for slot,tint in variants.get(name,{}).items():
        for key in ['Body','Action','Mag']:
            src=parts[key]
            if not src.count:continue
            mesh=Mesh('W_%02d_%s'%(slot,key));g=Rig(mesh)
            if key!='Mag' or slot not in (8,9):
                mesh.materials=[coat(label,tint,slot) for label in src.materials]
                mesh.parts=list(src.parts);mesh.count=src.count
            if key=='Body':kit_body(g,slot)
            if key=='Mag':drum(g,slot)
            mesh.save()
            if key=='Mag':change_magazine(mesh,'W_%02d_Pull'%slot)

def muzzle(g,name,r,length):
    a=-length/2;b=-a
    g.rod((a,0,0),(b,0,0),r,'ink',36)
    if name=='Case':
        g.rod((a,0,0),(b,0,0),r+.023,'ring',14)
        g.roll((a+.24,0,0),r,.075,(0,90,0),'bolt',14)
        return
    for d in [a+.25,a+.98,b-.41]:
        g.roll((d,0,0),r,.103,(0,90,0),'bolt',28)
    if name=='Can':
        g.rod((a+2.2,0,0),(b-2.1,0,0),r+.044,'band',36)
        for i in range(5):
            g.roll((a+2.4+i*.51,0,0),r+.039,.083,(0,90,0),'ink',26)
        g.box((b-5.12,-r-.051,0),(3.7,.044,.78),'dust')
        for i in range(10):
            g.box((b-6.57+i*.31,-r-.080,0),(.15,.028,.44 if i%3 else .25),'ink')
    else:
        for i in range(4):
            dx=a+1.64+i*1.24
            g.rod((dx,0,0),(dx+.52,0,0),r+.09,'band',20)
    g.rod((b,0,0),(b+.13,0,0),r*.52,'tire',28)
    g.roll((b,0,0),r*.54,.12,(0,90,0),'bolt',24)

def optic_mount(mesh):
    """The long optic arrives without a base model. Add two visible rings."""
    g=Rig(mesh)
    for x in (-5.26,4.16):
        g.rod((x-.73,0,0),(x+.73,0,0),1.86,'ink',40)
        for edge in (-.72,.72):g.roll((x+edge,0,0),1.79,.097,(0,90,0),'band',28)
        g.box((x,0,-1.89),(1.74,2.13,1.4),'band',bevel=.17)
        g.box((x,0,-2.56),(2.65,2.94,.81),'ink',bevel=.19)
        for s in (-1,1):
            g.box((x,s*1.69,0),(1.64,1.34,.55),'band',bevel=.105)
            for u in (-.43,.43):
                g.rod((x+u,s*1.98,.21),(x+u,s*1.98,.4),.22,'bolt',9)
            g.rod((x,s*1.14,-2.39),(x,s*1.71,-2.39),.376,'bolt',8)
            g.rod((x,s*1.68,-2.39),(x,s*1.76,-2.39),.19,'ink',6)

def change_magazine(src,dest):
    """Game-only rubber pull tab, identifiable by its textile wrap."""
    m=Mesh(dest);m.parts=list(src.parts);m.count=src.count
    m.materials=list(src.materials)
    p=np.concatenate([b[0][:,:3] for b in m.parts],axis=0)
    p=p[p[:,2]<p[:,2].min()+2.75]
    lo=p.min(0);hi=p.max(0);x,y,z=(lo+hi)*.5
    w,h=max(2.15,(hi[0]-lo[0])*.51),max(.96,(hi[1]-lo[1])*.515)
    g=Rig(m)
    g.box((x,y,z),(w*2.07,h*2.33,2.54),'web',bevel=.37)
    for a in [-.96,.96]:g.box((x,y,z+a),(w*2.12,h*2.38,.32),'ink',bevel=.125)
    for u in [-1,1]:
        g.box((x+w*.58*u,y,z-1.36),(.77,1.77,2.67),'ink',bevel=.21)
        g.rod((x+w*.58*u,y-h*1.14,z),(x+w*.58*u,y-h*1.32,z),.39,'bolt',12)
    g.box((x,y,z-2.74),(w*1.36,1.97,.81),'ink',bevel=.23)
    m.save()

