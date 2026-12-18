"""Small game-only fore-end accessories and adjusted first-person poses.
All coordinates are in the local UE mesh space of the imported artwork.
No animation or map is edited in place.
"""
from detail import Rig
from fieldart import Mesh,GUN
import numpy as np
from scipy.spatial.transform import Rotation

# The glTF GripL markers describe the animation, not a universal accessory
# socket. Use the actual bottom of each fore-end, including the moving pump.
sockets={
 'm4a1':(31.2,0,1.88),'scarl':(30.6,0,3.05),'ak47':(37,0,2.06),
 'mp5a5':(29.1,0,1.56),'vss':(28.2,0,.34),'m24':(43.7,0,-1.25),
 'awm':(41.2,0,-.08),'shotgun':(37.7,-1.92,-1.65)
}

def attachment(out,vertical):
    g=Rig(out)
    g.box((0,0,.18),(9.6,2.34,1.64),'ink',bevel=.29)
    g.box((0,0,-.8),(8.88,2.63,1.05),'band',bevel=.27)
    for s in [-1,1]:
        g.box((0,1.26*s,.08),(9.15,.43,1.67),'ink',bevel=.18)
        for x in [-3.3,3.3]:
            g.rod((x,1.32*s,0),(x,1.68*s,0),.49,'bolt',20)
            g.rod((x,1.67*s,0),(x,1.75*s,0),.24,'ink',6)
            g.rod((x,1.74*s,0),(x,1.78*s,0),.14,'band',6)
    if vertical:
        g.box((0,0,-1.85),(4.77,3.12,2.17),'ink',bevel=.39)
        g.box((.03,0,-5.95),(3.92,2.96,8.31),'band',rot=(0,-5,0),bevel=.82)
        g.box((.41,0,-10.1),(4.46,3.28,1.33),'ink',bevel=.36)
        g.box((.42,0,-10.66),(3.82,2.70,.42),'seal',bevel=.18)
        for i in range(11):
            z=-2.98-.621*i
            x=-.087*(z+5.73)
            g.box((x,0,z),(4.07,3.13,.29),'tire',rot=(0,-5,0),bevel=.132)
    else:
        g.box((0,0,-1.54),(8.88,2.85,1.16),'ink',bevel=.27)
        g.box((-.22,0,-2.69),(9.26,2.87,1.97),'band',rot=(0,-16,0),bevel=.49)
        g.box((-4.08,0,-2.22),(2.63,2.71,2.98),'ink',bevel=.34)
        g.box((4.12,0,-2.04),(1.41,2.83,3.39),'ink',rot=(0,-10,0),bevel=.36)
        for i in range(10):
            x=-4.56+i*.825
            g.box((x,0,-3.6+.284*x),(.39,2.93,.25),'tire',rot=(0,-16,0),bevel=.105)

def foregrips():
    for v,name in enumerate(['A_Rest','A_Handle']):
        out=Mesh(name)
        attachment(out,v)
        out.save()

def poses(model,hand,grip):
    k=model.name
    if k not in sockets:return (0,0,0)
    anchor=np.array(sockets[k])
    def key(name):
        return (model.pose[model.names[name]][:3,3]-grip)@GUN.T*50.
    knuckles=np.array([key('Bone_L.%03i'%i) for i in (5,9,13,17)])
    pivot=knuckles.mean(axis=0)
    wrist=key('Hand_L')
    for v,label in enumerate(['Rest','Handle']):
        mesh=Mesh('W_'+k+'_'+label)
        mesh.materials=hand.materials.copy()
        # Turn around the palm, feather the new wrist rotation up the sleeve
        # and keep the elbow in the same place. The thumb stays clear of the
        # receiver while the curled fingers rest on the moulded pad.
        delta=(anchor+np.array([.54,-2.66,-6.71])-pivot) if v else np.array([0,-.51,-2.68])
        euler=(-51,-4,18) if v else (-11,-10,1)
        rotvec=Rotation.from_euler('xyz',euler,degrees=True).as_rotvec()
        for orig,faces in hand.parts:
            vertices=orig.copy()
            position=vertices[:,:3].astype(float)
            distance=np.linalg.norm(position-wrist,axis=1)
            u=np.clip((distance-2.3)/23.,0,1)*np.clip((wrist[0]+1.-position[:,0])/6.1,0,1)
            w=1-u*u*(3.-2.*u)
            turn=Rotation.from_rotvec(w[:,None]*rotvec)
            vertices[:,:3]=turn.apply(position-pivot)+pivot+w[:,None]*delta
            vertices[:,3:6]=turn.apply(vertices[:,3:6])
            mesh.parts.append((vertices,faces))
            mesh.count+=len(vertices)
        mesh.save()
    return anchor
