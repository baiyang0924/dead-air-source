"""Original flight line and hand props. Mesh positions are UE artwork centimetres.
Uses the same first-person grip origin and PBR channel mapping as equipment.py.
Running this file alone builds only the new actors. No map inputs are touched.
"""
import json, math
from functools import lru_cache
import numpy as np
import trimesh
from scipy import ndimage as nd
from PIL import Image
from fieldart import Mesh, cache, spec, content, tex
from detail import Rig

@lru_cache(None)
def aircraft_paint(key):
    # Panel seams, flush fasteners, rough edge wear and subtle patches.
    palette = {
        'haze':((111,125,135),.56,.42),'dark':((49,57,65),.57,.47),
        'iron':((79,89,93),.48,.48),'forest':((83,90,75),.71,.27),
        'glass':((23,53,64),.145,.63),'teal':((61,206,204),.28,.15),
        'fire':((255,82,19),.37,.05),'rubber':((36,40,42),.83,.08),
    }
    rgb,rough,metal=palette[key]
    n=512
    y,x=np.indices((n,n))
    rng=np.random.default_rng(sum(map(ord,key))*471)
    def noise(s):
        f=nd.gaussian_filter(rng.standard_normal((n,n)),s,mode='wrap')
        return f/f.std()
    broad,grain,smear,fine=noise(34),noise(3),noise((16,1.85)),noise(0)
    dx=np.minimum(x%256,256-x%256)
    dy=np.minimum(y%256,256-y%256)
    edge=np.minimum(dx,dy)
    dots=(((dx-9)**2+(y%37-18)**2<4)|((dy-8)**2+(x%34-17)**2<4))
    seam=np.exp(-.89*edge**2)
    panel=.024*((x//256)^((y//256)%2))
    albedo=.056*broad+.024*grain+.012*smear+.018*fine-.49*seam+panel
    relief=.006*fine+.015*grain+.014*broad-.36*seam
    albedo+=.16*(edge==2)-.25*dots+.36*((grain+fine*.83>1.8)&(edge<6))
    relief+=.075*dots
    if key=='forest':
        albedo+=(broad+.29*grain>.69)*.14-(broad+.31*grain<-.56)*.20
    if key in ('glass','rubber','teal','fire'):
        albedo=.032*grain+.028*fine+.062*broad
        relief=.008*grain+.005*smear
    dy,dx=np.gradient(relief)
    xyz=np.stack([-dx,dy,1+np.zeros_like(dy)],2);xyz/=np.linalg.norm(xyz,axis=2,keepdims=True)
    diffuse=np.float32(rgb)*(1+albedo[:,:,None])
    orm=np.stack([.97-.13*seam+.009*fine,rough+.21*albedo,metal+.016*grain],2)
    out='I_Air_'+key
    spec['materials'][out]=[tex(Image.fromarray(np.clip(a,0,255).astype('uint8')),kind,'T_Air_'+key+'_'+kind)
                          for kind,a in [('D',diffuse),('N',127.5+xyz*127.48),('P',orm*255)]]
    return out

def shell(g,sections,mat,smooth=True):
    v=np.array(sections,dtype=float)
    n,k,_=v.shape;tri=[]
    for i in range(n-1):
        for j in range(k):
            a=i*k+j;b=i*k+(j+1)%k
            tri.extend([(a,b,a+k),(a+k,b,b+k)])
    for j in range(1,k-1):
        end=(n-1)*k
        tri.extend([(0,j+1,j),(end,end+j,end+j+1)])
    obj=trimesh.Trimesh(v.reshape(-1,3),np.array(tri),process=False)
    obj.fix_normals()
    g.add(obj,mat,smooth=smooth)

def loft(g,stops,mat='air_iron',sides=24,square=1,y=0,smooth=True):
    sections=[]
    for rec in stops:
        x,z,w,h,*skew=rec
        ring=[]
        for i in range(sides):
            r=math.tau*i/sides
            a,b=math.cos(r),math.sin(r)
            ring.append((x,y+math.copysign(abs(a)**square,a)*w+(skew or [0])[0],z+math.copysign(abs(b)**square,b)*h))
        sections.append(ring)
    shell(g,sections,mat,smooth)

def blade(g,stations,d,mat,tail=False):
    sections=[]
    # Each airfoil has bevels on the leading edge and a tapered trailing edge.
    for side,x1,x2,z,t in stations:
        ring=[]
        for a,b in [(0,0),(.04,.75),(.32,1),(.85,.45),(1,.08),(1,-.08),(.77,-.43),(.34,-.82),(.085,-.65)]:
            p=x2+(x1-x2)*a
            ring.append((p,d*(z+t*b),side) if tail else (p,side*d,z+t*b))
        sections.append(ring)
    shell(g,sections,mat,False)

def sphere(g,c,r,k='air_glass',level=2):
    geo=trimesh.creation.icosphere(level,1.)
    geo.apply_scale(np.array(r,dtype=float));g.add(geo,k,c,smooth=True)

def nozzle(g,x,y,z,r,sign=-1,inner='ink'):
    # Fluted shroud, scalloped nozzle rim and recessed exhaust cone.
    g.rod((x-1.09*r*sign,y,z),(x,y,z),r,'air_iron',28)
    g.rod((x-.12*r*sign,y,z),(x+.03*r*sign,y,z),r*.84,inner,32)
    g.roll((x+.08*sign*r,y,z),r*.84,r*.065,(0,90,0),'bolt',28)
    g.roll((x+.04*sign*r,y,z),r*.54,r*.045,(0,90,0),'band',24)
    for i in range(16):
        a=math.tau*i/16
        g.rod((x-sign*r*.89,y+math.sin(a)*r,z+math.cos(a)*r),
              (x+sign*r*.155,y+math.sin(a)*r*.94,z+math.cos(a)*r*.94),r*.056,'bolt',6)

def lamp(g,at,size,color):
    sphere(g,at,(size,size*.81,size*.67),'seal')
    sphere(g,(at[0],at[1],at[2]+size*.35),(size*.82,size*.85,size*.52),color,1)

def gear(g,x,y,z,diam=47):
    d=1 if y>=0 else -1
    r=diam*.5
    g.rod((x-15,y*.74,z),(x,y,r),3.8,'bolt')
    g.rod((x+28,y*.85,z),(x,y,r+12),3.1,'band')
    g.rod((x-11,y*.83,z*.74),(x,y,r+5),5.18,'air_iron')
    g.rod((x,y-12,r),(x,y+13,r),r*.54,'bolt',20)
    g.roll((x,y+d*5,r),r*.745,r*.255,(90,0,0),'tire',28)
    g.rod((x,y+d*10,r),(x,y+d*14,r),r*.34,'seal',18)
    for k in range(6):
        a=k*math.tau/6
        dx=x+.425*r*math.cos(a);dz=r+.425*r*math.sin(a)
        g.rod((dx,y+12*d,dz),(dx,y+14*d,dz),r*.051,'bolt',6)

def optic_head(g,x,z,r):
    sphere(g,(x,0,z),(r,r,r*.92),'band')
    g.box((x+r*.73,0,z),(r*.52,r*1.44,r*.93),'seal',bevel=2)
    for d in (-1,1):
        g.rod((x+.81*r,d*.32*r,z),(x+1.1*r,d*.32*r,z),r*.31,'ink',18)
        g.rod((x+1.09*r,d*.32*r,z),(x+1.12*r,d*.32*r,z),r*.254,'air_glass',18)
    g.roll((x,0,z+.71*r),r*.61,2.2,(0,0,0),'bolt')

def pylon(g,x,y,z,size=1.0):
    g.box((x,y,z+20*size),(77*size,9*size,36*size),'air_dark',(0,3,0),2.4)
    g.rod((x-74*size,y,z),(x+61*size,y,z),10*size,'air_haze',16)
    for i in (-1,1):
        g.box((x-54*size,y+i*12*size,z),(31*size,23*size,2.1*size),'air_iron',(0,0,24*i),1.)
        g.rod((x+i*35*size,y,z),(x+(i*35+3)*size,y,z),10.25*size,'ring',16)
    g.box((x-54*size,y,z+8*size),(21*size,2.2*size,27*size),'air_iron',(0,24,0),1.)
    sphere(g,(x+61*size,y,z),(22*size,10*size,10*size),'ivory',2)
    g.rod((x-75*size,y,z),(x-74*size,y,z),8*size,'ink',16)

def numbers(g,base,side,idx,scale=1):
    # Fictional two digit fleet codes painted in broken stencil strokes.
    x,y,z=base
    for k,code in enumerate(str(idx)):
        for bar in ['abcdef','bc','abged','abgcd','fgbc','afgcd','afgecd','abc','abcdefg','afgbcd'][int(code)]:
            dx,dy,w,h={'a':(0,12,13,3),'b':(-6,6,3,10),'c':(-6,-6,3,10),
                       'd':(0,-12,13,3),'e':(6,-6,3,10),'f':(6,6,3,10),'g':(0,0,13,3)}[bar]
            g.box((x+side*(dx-19*k)*scale,y,z+dy*scale),(w*scale,.72*scale,h*scale),'ivory')

def airframe_part(name,part,offset=(0,0,0)):
    mounts.append((name,part,*offset))
    mesh=Mesh('V_'+name+'_'+str(part))
    return mesh,Rig(mesh,offset)


def falcon():
    mesh,g=airframe_part('Jet',0)
    # Blended chines, ogive nose and high-visibility forward canopy.
    loft(g,[(-499,156,36,23),(-450,154,79,43),(-342,149,124,59),(-151,143,148,65),
            (31,143,140,77),(153,152,89,78),(252,158,67,69),(353,156,53,52),
            (443,153,37,33),(551,149,12,11),(602,147,1.2,1.4)],'air_haze',24,.74)
    loft(g,[(418,154,42,39),(487,150,29,27),(555,149,13,12),(605,147,.94,.88)],'air_iron',20,.79)
    g.rod((603,0,147),(631,0,147),.85,'bolt')
    loft(g,[(28,204,32,9),(109,222,47,37),(173,226,54,53),(228,223,51,49),
            (309,199,38,34),(363,184,8,6)],'air_glass',28,.86)
    for x,z,w,h in [(129,223,52,44),(239,220,51.5,50.4)]:
        g.loop([(x+math.cos(a)*3,w*math.cos(a),z+h*math.sin(a)) for a in np.linspace(0,math.pi,19)],2.18,'air_dark')
    for d in (-1,1):
        g.loop([(363,0,185),(289,43*d,202),(219,52*d,217),(136,d*51,219),(54,33*d,213)],2,'air_dark')
        blade(g,[(43,-431,327,156,43),(134,-411,121,148,28),(241,-379,27,152,18),
                 (475,-330,-226,168,6),(494,-316,-247,170,3.6)],d,'air_haze')
        blade(g,[(75,-519,-288,168,18),(138,-534,-333,184,13),(286,-501,-455,202,5)],d,'air_iron')
        blade(g,[(156,-475,-164,117,12),(251,-486,-279,156,8),(394,-473,-414,211,5)],d,'air_iron',True)
        blade(g,[(366,-477,-388,201,8.3),(394,-474,-413,212,5.5)],d,'air_dark',True)
        g.loop([(-471,d*160,257),(-394,d*201,356),(-400,d*211,387)],1.9,'bolt')
        g.loop([(-330,d*124,175),(-293,d*340,172),(-292,d*469,174)],1.72,'air_dark')
        g.loop([(-254,d*147,174),(-235,d*221,171),(-261,d*448,171)],1.27,'air_iron')
        g.loop([(-201,d*186,167),(-301,d*321,176),(-320,d*322,176)],1.36,'bolt')
        # Side inlet and long vent spine.
        loft(g,[(-437,157,51,46),(-357,151,67,61),(-95,145,71,72),
                (86,146,61,67),(135,143,53,55)],'air_iron',18,.69,d*95)
        loft(g,[(123,141,54,52),(145,141,58,54),(155,142,56,48)],'air_dark',16,.71,d*96)
        loft(g,[(150,143,47,42),(158,144,44,39)],'ink',16,.69,d*97)
        for x in range(7):
            g.box((64-x*12,d*111,204+x*1.15),(7.3,51,2.4),'air_dark',(d*-12,0,d*17),.9)
        nozzle(g,-480,d*91,157,48)
        for x in (-428,-394,-373,-294):
            g.roll((x,d*93,153),52 if x<-410 else 59,1.7,(0,90,0),'air_dark',28)
        g.loop([(-281,d*85,211),(-114,d*114,213),(20,d*99,217)],1.57,'air_haze')
        g.loop([(8,d*148,154),(151,d*117,175),(244,d*61,173),(393,d*43,159)],2.46,'air_dark')
        lamp(g,(-278,d*492,171),6.4,'air_teal' if d>0 else 'air_fire')
        g.box((-275,d*474,173),(77,12,5),'air_iron',(0,0,0),1.25)
        pylon(g,-147,d*251,109,.84)
        pylon(g,-210,d*373,128,.62)
        g.box((230,d*68,154),(37,2,10),'air_dark',(0,-4,-d*9),.67)
        for i in range(4):
            g.box((112-i*7,d*149,121),(2.3,5,18),'ring',(0,13,0),.41)
        g.rod((339,d*45,163),(413,d*55,159),1.29,'bolt',8)
    # Dorsal lift fan doors, antennas and strakes.
    g.rod((-36,0,217),(-36,0,227),59.7,'air_dark',32)
    g.rod((-36,0,227),(-36,0,229),55.4,'air_haze',32)
    g.roll((-36,0,229),50.5,1.08,(0,0,0),'bolt',40)
    g.box((-36,0,230),(116,1.98,2),'air_iron')
    g.box((-286,0,210),(46,4.2,26),'air_iron',(0,-14,0),1.4)
    mesh.save()
    for i in (1,2):
        # The wheel sets stow separately into the fuselage in flight.
        original=(280,0,111) if i==1 else (-127,0,108)
        mesh,g=airframe_part('Jet',i,original)
        if i==1:gear(g,280,0,109,41)
        else:
            for d in (-1,1):
                gear(g,-129,d*119,113,51)
                g.box((-138,d*132,82),(84,4,53),'air_iron',(10*d,4,0),.8)
        mesh.save()

def joists(g,stops,d,depth,mat):
    for (x1,w1,z1),(x2,w2,z2) in zip(stops,stops[1:]):
        g.rod((x1,d*w1,z1),(x2,d*w2,z2),depth,mat,10)

def bomber():
    mesh=Mesh('V_Vesper');g=Rig(mesh)
    # Two stepped trailing edges, a broad central body and four blended
    # nacelles. The belly hardpoints match the animation's twin bay offsets.
    loft(g,[(-942,12,65,18),(-824,12,181,93),(-634,8,332,122),(-220,0,459,138),
            (220,-2,402,126),(490,2,304,111),(740,4,203,88),(991,8,32,29),(1042,7,5,4)],
            'air_iron',24,.78)
    loft(g,[(349,95,107,44),(492,119,148,72),(650,115,132,51),(807,72,78,23),(835,63,12,4)],'air_iron',20,.8)
    loft(g,[(548,163,87,30),(631,150,110,37),(761,111,81,17),(804,85,27,12)],'air_glass',16,.61)
    for d in (-1,1):
        blade(g,[(0,-889,988,14,119),(335,-1119,670,3,116),(661,-871,357,8,91),
                 (898,-1072,125,12,71),(1059,-890,-21,26,53),(1508,-1028,-469,41,33),
                 (1925,-1003,-866,68,13),(1982,-978,-937,71,8)],d,'air_iron')
        blade(g,[(987,-952,-904,9,20),(1490,-1054,-870,57,13),(1921,-1023,-927,70,11)],d,'air_iron')
        blade(g,[(5,-959,-481,464,19),(135,-1048,-721,509,12),(279,-1030,-906,569,5)],d,'air_iron',True)
        for y in (461,647):
            loft(g,[(-739,65,61,55),(-618,83,105,97),(-329,81,112,94),
                    (59,95,97,78),(225,91,87,64)],'air_iron',20,.77,d*y)
            nozzle(g,-785,d*y,78,73)
            nozzle(g,231,d*y,91,69,1)
        for side in (368,487,648,963,1188,1368,1538):
            x=1001-side
            g.rod((x,d*side,30),(x-191,d*side,37),3.2,'air_iron')
        joists(g,[(-821,210,-62),(-711,591,-83),(-861,875,-42),(-714,1136,-12),(-873,1685,31)],d,3.5,'air_iron')
        joists(g,[(650,107,146),(730,54,131),(797,11,106)],d,5,'air_iron')
        # Recessed underside panels, fairings and identification stripes.
        for x in (-540,-284,-21,237,503):
            g.box((x,d*93,-129+abs(x)*.042),(206,94,14),'air_iron',bevel=6)
            for k in (-1,1):
                g.rod((x-92,d*93+k*34,-137+abs(x)*.042),(x+92,d*93+k*34,-137+abs(x)*.042),2.2,'bolt',8)
        for n in range(4):
            g.box((-865,d*(1460+n*34),6.),(131.,17.,4.),'air_haze',(0.,-4.,d*18.))
        for k in range(6):
            g.box((-213+k*78,d*362,-146),(37,9,8),'ring',bevel=3)
        g.box((-34,d*302,-129),(516,109,28),'ink',bevel=11)
        g.box((-34,d*360,-127),(509,13,29),'air_iron',bevel=5)
        for i in range(13):
            g.box((-291+i*38,d*407,122),(17,37,5),'ink',(0,0,d*19),1.)
        lamp(g,(-931,d*1949,70),16,'air_teal' if d==1 else 'air_fire')
        g.loop([(-891,d*823,-36),(-801,d*779,-40),(-768,d*747,-48)],4.1,'bolt')
    mesh.save()
    mesh=Mesh('V_VesperDoor');g=Rig(mesh)
    g.box((0,-49,0),(504,100,9),'air_iron',bevel=3.4)
    for x in range(-219,228,45):
        g.box((x,-47,4),(5,93,13),'air_dark',(0,0,0),1.8)
    mesh.save()
    # High contrast bands make the animated payload readable against cloud.
    mesh=Mesh('V_Payload');g=Rig(mesh)
    loft(g,[(-111,0,14,14),(-84,0,18,18),(32,0,18,18),(78,0,14,14),(112,0,3,3)],'air_haze',16)
    for k in range(4):
        a=k*math.pi/2
        g.box((-85,math.sin(a)*22,math.cos(a)*22),(46,3.7,24),'air_dark',(-k*90,0,0),1.4)
    for x in (-103,46,62):
        g.rod((x,0,0),(x+6,0,0),18.6 if x==46 else 16.5,'amber',16)
    g.rod((-115,0,0),(-111,0,0),14,'air_fire',12)
    mesh.save()


def rotor(g,offset,radius,blades):
    x,y,z=offset
    g.rod((x,y,z-15),(x,y,z+7),18,'air_iron',24)
    g.rod((x,y,z+6),(x,y,z+13),12,'ink',16)
    for j in range(blades):
        a=math.tau*j/blades;axis=np.array([math.cos(a),math.sin(a),0]);side=np.array([-axis[1],axis[0],0])
        def local(s,t,h):
            return np.array(offset)+axis*s+side*t+[0,0,h]
        g.rod(local(7,0,1),local(radius*.21,0,0),5,'bolt')
        g.rod(local(21,-10,-10),local(radius*.23,-7,0),2.1,'ring')
        for r in (38,59):g.rod(local(r,0,-5),local(r,0,4),8,'air_dark')
        def sail(a,b,mat):
            sections=[]
            for size in (a,b):
                h=-5*size**2;w=(.024-.007*size)*radius;v=-size**2*.047*radius
                sections.append([local(size*radius,v+w*p,h+k*1.85) for p,k in ((-1,-.1),(-.75,.86),(.6,1),(1,0),(.62,-.69),(-.83,-.67))])
            shell(g,sections,mat,False)
        sail(.151,.937,'ink');sail(.937,.965,'ring');sail(.965,1,'air_dark')

def gunship():
    mesh,g=airframe_part('Gunship',0)
    # Tandem stepped cockpit, coaxial rotors, stub wings and low twin booms.
    loft(g,[(-388,148,32,23),(-289,147,72,51),(-179,135,104,90),(-27,132,116,105),
            (89,122,96,91),(152,121,66,85),(267,114,45,64),(356,111,42,40),
            (393,110,24,28),(418,105,2,4)],'air_forest',20,.71)
    loft(g,[(5,186,58,33),(54,210,69,63),(118,211,57,64),(182,186,51,41),
            (221,172,42,32),(275,162,41,51),(338,154,34,35),(373,143,20,8)],'air_glass',20,.73)
    loft(g,[(-681,204,11,16),(-595,182,36,43),(-289,154,45,53),(-194,150,69,52)],'air_forest',20,.73)
    for a in ((119,212,58,64),(191,185,54,39),(281,164,41,48),(313,163,41,43)):
        x,z,r,h=a
        g.loop([(x-18*math.sin(theta),r*math.cos(theta),z+h*math.sin(theta)) for theta in np.linspace(-.08,math.pi+.08,18)],3.14,'air_dark')
    for d in (-1,1):
        joists(g,[(54,68,209),(117,60,204),(179,54,177),(275,45,158),(340,37,146),(382,23,132)],d,3.25,'air_iron')
        joists(g,[(131,64,199),(168,61,130),(230,53,113),(284,47,127),(357,39,116)],d,2.13,'air_iron')
        g.box((190,d*61,123),(36,6,6),'air_dark',(0,0,-7*d),2.3)
        g.box((126,d*66,105),(39,4,9),'air_dark',(0,0,-8*d),1.8)
        g.rod((131,d*69,135),(214,d*61,126),1.6,'bolt')
        loft(g,[(-296,181,27,29),(-184,173,52,56),(-73,173,47,51),(26,174,36,37)],'air_iron',16,.78,102*d)
        nozzle(g,-303,d*102,181,30)
        nozzle(g,37,d*104,175,31,1)
        for x in range(12):g.box((-109-6*x,150*d,191),(3.2,6,26),'air_dark',(d*-12,-12,0),.91)
        g.box((-81,d*109,122),(115,17,51),'air_dark',(0,0,0),4.9)
        numbers(g,(-69,d*118,126),d,72,1.12)
        g.box((-37,d*118,126),(10,2,26),'amber')
        for x in range(9):g.box((-171+x*27,104*d,91),(9.2,5,5.3),'bolt',(0,0,0),.8)
        blade(g,[(79,-161,82,108,24),(167,-122,41,106,17),(319,-101,-38,88,7)],d,'air_forest')
        blade(g,[(16,-671,-489,199,18),(181,-672,-601,228,6)],d,'air_forest')
        blade(g,[(173,-697,-534,128,9),(264,-657,-543,148,7),(335,-658,-591,173,5)],d,'air_dark',True)
        g.loop([(-673,d*44,221),(-621,d*118,235),(-609,d*169,238)],1.44,'bolt')
        g.box((-53,249*d,88),(75,8,34),'air_iron',bevel=2.3)
        g.rod((-118,d*250,60),(27,d*250,60),24,'air_iron',26)
        g.rod((26,d*250,60),(31,d*250,60),25,'air_dark',26)
        for j in range(8):
            a=j*math.tau/8
            g.rod((30,d*250+math.cos(a)*16,60+math.sin(a)*16),(32,d*250+math.cos(a)*16,60+math.sin(a)*16),4.5,'ink',10)
        pylon(g,-31,d*174,79,.68)
        lamp(g,(-73,d*311,94),6,'air_teal' if d>0 else 'air_fire')
        gear(g,62,d*128,111,46)
        g.rod((299,d*46,100),(379,d*57,104),2.2,'bolt')
        g.loop([(-179,d*98,70),(-173,d*127,58),(69,d*132,54),(107,d*89,67)],2.9,'air_dark')
        g.loop([(-283,d*42,186),(-535,d*31,213),(-625,d*24,231)],1.7,'bolt')
    gear(g,-579,0,158,31)
    optic_head(g,345,55,27)
    g.rod((185,0,41),(403,0,37),4.8,'air_dark')
    g.rod((282,0,40),(342,0,39),6,'bolt')
    for x in (-225,-210,328,336):
        g.rod((x,0,191 if x<0 else 133),(x-38,0,254 if x<0 else 184),1.12,'air_dark')
    g.rod((-66,0,214),(-66,0,334),13.5,'bolt',24)
    for h,r in [(231,54),(245,39),(269,26),(308,19)]:
        g.rod((-66,0,h),(-66,0,h+12),r,'air_dark',18)
    sphere(g,(-66,0,347),(43,43,19),'air_iron')
    mesh.save()
    for i,z in enumerate((277,323),1):
        off=(-66,0,z);mesh,g=airframe_part('Gunship',i,off);rotor(g,off,606,3);mesh.save()

def swift():
    mesh,g=airframe_part('Scout',0)
    loft(g,[(-221,117,32,46),(-123,123,76,79),(1,121,91,91),(92,117,89,86),(175,115,75,76),
            (223,100,45,48),(234,99,6,11)],'air_iron',22,.81)
    loft(g,[(-553,167,9,18),(-475,158,15,20),(-247,131,24,26),(-155,132,41,41)],'air_iron',16,.85)
    loft(g,[(4,128,91,82),(74,128,94,84),(133,128,87,80),(192,123,72,73),
            (227,110,51,59),(251,108,21,31),(258,104,4,6)],'air_glass',26,.93)
    for x,z,w,h in ((32,127,94,88),(146,126,87,83)):
        g.loop([(x-13*math.sin(a),w*math.cos(a),z+h*math.sin(a)) for a in np.linspace(-.8,math.pi+.8,21)],3.27,'air_dark')
    g.loop([(13,0,207),(93,0,214),(148,0,207),(202,0,190),(234,0,166),(251,0,140),(259,0,107),(243,0,77)],3.43,'air_iron')
    for d in (-1,1):
        joists(g,[(6,86,94),(63,91,99),(141,84,101),(215,61,104),(252,26,112)],d,2.32,'air_iron')
        joists(g,[(16,84,175),(114,81,168),(157,76,154),(191,70,142),(223,49,143)],d,1.66,'air_dark')
        g.loop([(-173,113*d,11),(120,114*d,11),(198,114*d,14),(221,114*d,29)],5.3,'air_dark')
        for x in (-103,111):
            g.loop([(x,58*d,59),(x,94*d,47),(x,108*d,13)],4.2,'bolt')
        g.box((-75,82*d,124),(98,14,72),'air_haze',bevel=9)
        g.box((-55,89*d,135),(51,4,22),'air_dark',bevel=1.25)
        for k in range(6):g.box((-80+k*9,92*d,135),(2.6,2.7,20),'bolt',(0,16,0))
        g.rod((-179,60*d,165),(-89,60*d,164),23,'air_dark',18)
        nozzle(g,-190,60*d,165,20)
        g.box((-13,113*d,81),(67,82,7),'air_iron',bevel=1.2)
        g.rod((-47,139*d,65),(69,139*d,65),9,'air_dark')
        g.rod((65,139*d,65),(114,139*d,65),5,'bolt')
        g.rod((113,139*d,65),(154,139*d,65),4,'ink')
        blade(g,[(4,-494,-371,168,9),(110,-501,-438,181,3)],d,'air_haze')
        lamp(g,(-479,d*109,185),5,'air_teal' if d==1 else 'air_fire')
        g.box((-342,d*22,145),(65,4,28),'air_dark',bevel=2)
        numbers(g,(-336,d*24,145),d,41,.91)
    blade(g,[(118,-564,-504,0,7),(178,-550,-488,0,8),(255,-551,-514,0,5)],1,'air_haze',True)
    g.rod((-526,0,187),(-526,24,187),8,'air_dark')
    g.box((-523,0,248),(37,11,15),'amber')
    g.rod((-41,0,175),(-41,0,252),7,'bolt')
    g.rod((-41,0,196),(-41,0,224),23,'air_dark')
    optic_head(g,203,39,20)
    g.rod((-189,3,143),(-260,1,225),1.2,'ink')
    mesh.save()
    off=(-41,0,247);mesh,g=airframe_part('Scout',1,off);rotor(g,off,471,4);mesh.save()
    off=(-526,24,187);mesh,g=airframe_part('Scout',2,off)
    g.rod((-526,10,187),(-526,34,187),7.5,'bolt')
    for a in (0,120,240):
        angle=math.radians(a)
        for length,w,mat in ((43,76,'ink'),(81,9,'amber')):
            g.box((-526+length*math.cos(angle),26,187-length*math.sin(angle)),(w,3.1,10.6),mat,(0,a,0),.9)
    mesh.save()


def pack_prop():
    # A fictional padded game pickup. Soft panels, seams and strap hardware
    # are geometry, so they remain legible at first-person viewing distances.
    mesh=Mesh('W_Satchel');g=Rig(mesh)
    loft(g,[(-8.5,3.1,4.25,2.6),(-8,3.1,5.46,2.97),(-6.8,3.13,5.76,3.1),
            (-5.3,3.13,5.38,2.85),(-3.5,3.15,5.81,3.19),(-.7,3.15,5.91,3.22),
            (3.1,3.15,5.88,3.17),(5.4,3.13,5.35,2.88),(7,3.12,5.72,3.1),
            (8.22,3.1,5.37,2.93),(8.57,3.11,4.28,2.55)],'web',28,.36)
    for d in (-1,1):
        g.box((0,d*5.65,3.18),(15.3,.35,2.52),'band',bevel=.15)
        g.rod((-7.8,d*5.87,4.35),(7.82,d*5.87,4.35),.117,'dust')
        for k in range(25):
            g.box((-7.3+k*.607,d*5.969,4.37),(.31,.06,.065),'web')
        g.box((d*5.38,0,3.2),(2.22,11.87,6.41),'air_rubber',bevel=1.02)
        g.box((d*5.38,0,3.23),(1.79,12.13,6.66),'case',bevel=.81)
        for k in (-1,1):
            y=d*3.7+k*.59
            g.rod((d*5.39-1.11,y,6.95),(d*5.39+1.11,y,6.95),.153,'bolt')
            g.rod((d*5.39+k*1.12,d*3.7-.61,6.95),(d*5.39+k*1.12,d*3.7+.61,6.95),.156,'bolt')
            g.rod((d*5.39-k*.63,-5.27,6.56),(d*5.39-k*.63,5.27,6.56),.048,'dust')
        g.box((d*5.38,3*d,7.01),(1.7,1.91,.32),'ink',bevel=.13)
        for k in range(6):
            g.box((d*5.38,3*d-.61+k*.24,7.18),(1.29,.078,.061),'band')
        for k in range(3):
            g.box((8.46*d,-2.9+k*2.9,3.24),(.45,2.91,4.54),'shell',bevel=.19)
    g.box((0,0,6.82),(7.25,7.71,1.62),'air_rubber',bevel=.65)
    g.box((0,0,7.58),(6.42,6.93,.72),'air_iron',bevel=.28)
    g.box((.2,-.9,7.97),(4.71,2.7,.22),'ink',bevel=.102)
    for k in range(4):g.box((-1.31+.92*k,-.91,8.1),(.62,1.6,.09),'air_teal' if k==0 else 'band')
    for d in (-1,1):
        for other in (-1,1):
            g.rod((d*2.77,other*2.96,7.9),(d*2.77,other*2.96,8.06),.182,'bolt',10)
    g.box((0,2,7.96),(5.18,1.43,.2),'amber',bevel=.083)
    for k in range(7):g.box((-2.12+k*.688,2,8.09),(.31,1.4,.098),'ink',(0,0,-20))
    g.loop([(-2.17,-5.68,5.26),(-2.46,-6.33,4.26),(-1.73,-6.64,1.72),(1.59,-6.7,1.6),
            (2.09,-6.4,4.4),(2,-5.68,5.17)],.26,'air_rubber')
    g.rod((-1.71,-6.6,1.72),(1.57,-6.69,1.58),.46,'band',14)
    mesh.save()

def press_hand():
    # Pose the existing licensed glove in bone space. Preserve the finger
    # lengths while straightening the index. Mirror for the free left hand.
    from fieldart import Model,resolve,uv_of,GUN
    from scipy.spatial.transform import Rotation
    m=Model('m1911');grip=m.pose[m.names['GripR']][:3,3]
    chain=[m.names['Bone_R.'+label] for label in ('005','006','007','007_end')]
    joints=[(m.pose[j][:3,3]-grip)@GUN.T*50. for j in chain]
    offsets=[joints[0]]
    transforms={}
    for k,(a,b) in enumerate(zip(joints,joints[1:])):
        axis=(b-a)/np.linalg.norm(b-a)
        goal=np.array([1.,-.08,-.08-.12*k]);goal/=np.linalg.norm(goal)
        ortho=np.cross(axis,goal);ortho/=np.linalg.norm(ortho)
        rot=Rotation.from_rotvec(ortho*np.arccos(np.clip(goal@axis,-1,1))).as_matrix()
        transforms[chain[k]]=(a,offsets[-1],rot)
        offsets.append(offsets[-1]+rot@(b-a))
    transforms[chain[-1]]=transforms[chain[-2]]
    obj=Mesh('W_Contact')
    for i,l,t,v,n,uv,f,j,w in m.primitives():
        if j is None:continue
        lhs=(w*((j<=6)|((j>=14)&(j<=39)))).sum(1)
        faces=f[np.mean(lhs[f],axis=1)<=.5][:,::-1]
        if not len(faces):continue
        pos=(v-grip)@GUN.T*50;norm=n@GUN.T;p=pos.copy();nn=norm.copy()
        for bone,(a,b,rot) in transforms.items():
            wt=np.sum(w*(j==bone),1)[:,None]
            p+=(((pos-a)@rot.T+b)-pos)*wt
            nn+=(norm@rot.T-norm)*wt
        nn/=np.maximum(np.linalg.norm(nn,axis=1)[:,None],.0001)
        mirror=np.array([1.,-1.,1.])
        obj.add(resolve(m,t),(p-offsets[-1])*mirror,nn*mirror,uv_of(m,t,uv),faces)
    obj.save()

def controls():
    for name in ('Trigger','Pointer'):
        mesh=Mesh('W_'+name);g=Rig(mesh)
        design=name=='Pointer'
        # Handheld radio and thumb switch have different grip profiles.
        g.box((.18,0,-.6),(4.8,4.42,10.7),'air_rubber',(0,-10,0),.69)
        for k in range(6):
            g.box((-1.55+.23*k,0,2.1-k*1.46),(2,4.8,.48),'band',(0,-10,0),.21)
        w,h=(13.4,8.1) if design else (7.84,6.1)
        r=3.53+h*.5
        g.box((-.72,0,r),(5.35,w,h),'air_dark',bevel=.67)
        for d in (-1,1):
            g.box((-1,d*(w*.5-.46),r-1.8),(4.65,1.82,h*.75),'air_rubber',bevel=.57)
            for j in range(3):
                g.box((-1,d*(w*.5+.36),r-3.31+.7*j),(3.44,.31,.27),'bolt',bevel=.11)
            for k in range(3):
                g.box((-3.81,d*(w*.5-.76),r+.18+1.1*k),(.31,.67,.69),'bolt',bevel=.14)
        for j in range(3):
            g.box((1.5-j*.76,1.81,r+h*.5),(.39,2.18,.27),'air_haze',bevel=.11)
        g.box((-3.33,0,r),(.59,w-.53,h-.48),'band',bevel=.22)
        g.box((-3.67,0,r+.4),(.37,w-1.55,h-2.14),'ink',bevel=.17)
        g.box((-3.89,0,r+.4),(.05,w-1.88,h-2.45),'air_glass')
        for d in (-1,1):
            g.box((-.28,d*w*.49,r),(4.9,.61,h-.56),'air_rubber',bevel=.17)
            for s in (-1,1):
                y=d*(w*.5-.7);z=r+s*(h*.5-.88)
                g.rod((-3.77,y,z),(-3.45,y,z),.145,'bolt',8)
            for j in range(8):g.box((.18,d*(w*.5+.08),r-1.69+j*.51),(2.53,.41,.21),'seal',bevel=.08)
        for j in range(4):
            g.box((-3.96,-1.45+j*.73,r-h*.5+.91),(.37,.51,.39),'ring' if j<3 else 'amber',bevel=.11)
        if design:
            for k in range(11):
                g.box((-3.944,k-5,r+.49),(.07,.018,h-2.6),'seal')
            for k in range(5):g.box((-3.947,0,r-1.56+k),(.06,w-2.11,.023),'seal')
            for j in range(8):
                g.box((-4.007,-4.8,r-1.37+j*.47),(.105,.48 if j%2==0 else .28,.09),'air_teal')
            for d in (-1,1):
                g.rod((1.58,d*3.14,r),(7.14,d*3.14,r),2.53,'ink',24)
                g.roll((7.12,d*3.14,r),2.32,.24,(0,90,0),'bolt',22)
                g.rod((6.84,d*3.14,r),(7.13,d*3.14,r),2.03,'air_glass',22)
            for k in range(4):g.box((-3.985,3.8+k*.31,r+2.44),(.1,.15,.15+k*.15),'air_teal')
        else:
            g.rod((-.14,2.5,r+2.56),(-.14,2.5,r+4.4),.63,'bolt',14)
            g.rod((-.14,2.5,r+4.23),(-.14,2.5,r+11.9),.33,'ink',14)
            g.box((-4,0,r+.201),(.16,4.4,.21),'air_iron')
            for s in (-1,1):
                g.box((-4.01,1.67*s,r+.451),(.17,.33,1.65),'ring')
            g.box((-4.11,-1.47,r-1.41),(.54,2.23,.76),'air_rubber',bevel=.19)
            g.box((-4.11,-1.47,r-1.41),(.64,1.75,.28),'amber')
            g.rod((-.63,-.84,r+3),(-.63,-.84,r+4.14),1.45,'bolt',22)
        mesh.save()
    # Animated display layer. Its rotation is controlled by the active
    # support heading and the player's own view, not a baked-on symbol.
    obj=Mesh('W_Dial');g=Rig(obj)
    g.roll((0,0,0),2.26,.043,(0,90,0),'air_teal',48)
    for j in range(8):
        a=math.pi*j/4.
        g.rod((0,math.cos(a)*2.28,math.sin(a)*2.28),(0,math.cos(a)*2.49,math.sin(a)*2.49),.049,'air_teal',6)
    for d in (-1,1):
        for k in range(6):g.box((-.04,d*.34,k*.59-1.68),(.1,.09,.38),'air_teal')
        g.rod((-.05,.81*d,.97),(-.05,0,1.89),.103,'ivory')
    g.box((-.04,0,-1.68),(.1,1.37,.15),'air_fire')
    sphere(g,(-.02,0,0),(.085,.223,.223),'ivory',1)
    obj.save()
    obj=Mesh('W_Switch');g=Rig(obj)
    g.rod((-.63,-.84,10.2),(-.63,-.84,11.61),1.27,'air_fire',24)
    g.roll((-.63,-.84,11.49),.78,.063,(0,0,0),'ring',24)
    g.box((-4.08,0,6.96),(.16,2.6,.39),'air_fire')
    for k in range(12):
        ang=math.pi*k/6
        g.rod((-.63+math.cos(ang)*1.27,-.84+math.sin(ang)*1.27,10.43),
              (-.63+math.cos(ang)*1.27,-.84+math.sin(ang)*1.27,11.39),.072,'med',6)
    obj.save()
    obj=Mesh('W_TubeRing');g=Rig(obj)
    for x in (13.6,25.7):
        g.box((x,0,15.89),(1.73,1.63,4.21),'band',bevel=.32)
        g.roll((x,0,19.56),3.28,.35,(0,90,0),'air_dark',40)
        g.roll((x+.43,0,19.56),3.16,.15,(0,90,0),'bolt',40)
    for d in (-1,1):
        g.box((13.7,d*2.34,19.56),(.31,1.21,.26),'ring')
        g.box((13.7,0,19.56+d*2.34),(.31,.26,1.21),'ring')
    obj.save()
    # Spare round appears only during the re-shoulder animation.
    obj=Mesh('W_Refill');g=Rig(obj)
    loft(g,[(-19,0,3.61,3.61),(8,0,3.71,3.71),(16,0,3.37,3.37),(22,0,.4,.4)],'case',18)
    for x in (-17,4,9):g.rod((x,0,0),(x+1.4,0,0),3.81,'ring',18)
    obj.save()

def instrument():
    obj=Mesh('V_Interior_Jet');g=Rig(obj)
    for d in (-1,1):
        g.loop([(63,56*d,-36),(65,47*d,-17),(69,d*40,11),(66,d*34,22),(68,d*22,31),(68,d*14,33)],1.61,'ink',12)
        g.loop([(63,54*d,-36),(65,45*d,-17),(69,d*38,11),(66,d*32,22),(68,d*20,31)],.38,'bolt')
        g.box((64,37*d,-27),(21,35,21),'air_dark',(9*d,0,0),1.5)
        g.box((64,17*d,-28),(22,21,18),'ink',bevel=1.1)
        for i in range(7):
            g.box((52.55,d*(9+2*i),-20),(.91,1.56,1.16),'band' if i%4 else 'amber',bevel=.26)
            for k in range(4):
                g.box((52.1,d*(9+2*i),-21.2-.41*k),(.12,1.17,.131),'air_teal')
        g.loop([(62,d*14,-24),(64,d*12,-10),(64,d*8,-6)],.59,'seal')
    g.box((62,0,-26),(19,30,20),'air_rubber',bevel=1.3)
    g.box((62,0,-16),(21,24,4),'ink',bevel=.73)
    g.box((57,0,-16),(18,20,1.84),'air_iron',bevel=.56)
    for i in range(11):g.box((52.49,-8+i*1.65,-17.2),(.37,1.15,.38),'air_teal' if i<7 else 'band')
    obj.save()

mounts=[]
def build():
    mounts.clear()
    falcon();bomber();gunship();swift();controls();instrument();pack_prop();press_hand()
    path=content/'mounts.tsv'
    names={v[0] for v in mounts}
    lines=[t for t in path.read_text('utf8').splitlines() if t.split('\t')[0] not in names]
    lines.extend('%s\t%d\t%.4f\t%.4f\t%.4f'%row for row in mounts)
    path.write_bytes(('\n'.join(lines)+'\n').encode('utf8'))

if __name__=='__main__':
    build()
    path=content/'models.list'
    names=set(path.read_text('utf8').splitlines())
    names.update(spec['models'])
    path.write_bytes(('\n'.join(sorted(names))+'\n').encode('utf8'))
    (cache/'hangar.json').write_text(json.dumps(spec,indent=1),'utf8')
    print('Hangar models:',len(spec['models']),'new fleet joints:',len(mounts))
