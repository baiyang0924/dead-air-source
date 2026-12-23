"""Build all seasonal geometry and an instance plan independent of the level.
From repository root, use python Tools/Noel/polar.py then python Tools/Noel/atelier.py.
The 44 interior is anchored to the live room and floor, not a fixed floor altitude.
"""
from sculpt import *
import evergreen,midnight,trim,souvenir
rows=[]
def row(*fields):
    rows.append('\t'.join(map(str,fields)))
def put(key,x,y,z=.083,yaw=0,s=1,reach=270,group='Park'):
    assert 'Noel_'+key in models
    scales=[s]*3 if np.isscalar(s) else list(s)
    row('M',group,key,*[round(v,5) for v in (x,y,z,yaw,*scales,reach)])
def city(key,*args,**kwargs):put(key,*args,group='Wall',**kwargs)
def lamp(x,y,z,power=195,reach=7,color='FFAD50',cull=134,group='Park'):
    row('L',group,color,*[round(a,5) for a in (x,y,z,power,reach,cull)])
def yard():
    city('Gate',0,0,0,reach=490)
    city('Tower',-32.4,202.74,0,reach=960)
    city('Portico',0,189,0,reach=590)
    city('Stacks',193.35,231.51,0,-90,reach=520)
    for sign in [-1,1]:
        for y in [23.1,67.76,112.6,157.06]:city('Class',68.8*sign,y,0,reach=485)
        # Two distinct sizes flank the arch, keeping the inscription readable.
        put('FirStreet',sign*7.191,-5.95,.012,sign*17,1.057,312)
        put('FirFrost',sign*9.462,-5.142,.035,sign*14,.811)
        put('Parcel',sign*7.573,-7.346,.029,sign*5,.752,151)
        put('Sweet',sign*6.003,-6.931,.032,-sign*54,1.46,175)
        lamp(sign*7.041,-7.9,2.37,498,6)
        lamp(sign*7.541,-5.321,5.066,211,4)
        lamp(sign*8.443,-6.226,9.11,430,7,'FFC16B')
        for k in range(5):
            put('Lantern',sign*(5.126+.745*k),-8.343-4.74*k,.017,sign*6,.746,149)
            lamp(sign*(5.126+.745*k),-8.343-4.74*k,.629,58,2.81)
        # Campus side of the front arch. The right side of the motto stone is intentionally open.
        put('FirStreet',sign*5.626,23.923,.096,sign*15,.913)
        put('FirFrost',sign*7.782,25.322,.082,9,.766)
        put('Sweet',sign*4.694,21.96,.11,sign*34,1.272)
        lamp(sign*5.5,22.1,1.724,272)
        lamp(sign*1.711,20.412,2.125,385,4.76,'FFE0BE',101)
        put('FirStreet',sign*9.784,186.69,.102,sign*13,1.486,490)
        lamp(sign*9.922,184.521,2.952,642,9)
        put('Parcel',sign*9.663,184.638,.15,sign*14,1.)
        put('FirStreet',146.291,231.51+sign*18.406,.1,-91,1.861)
        put('FirFrost',146.293,231.51+sign*22.407,.1,sign*28,1.018)
        lamp(143.224,231.51+sign*18.426,3.92,1642,12)
        for j in range(18):
            # The line and canopy are independent of the welcome flags.
            x=sign*13.982
            put('Line',x,17.85+7.61*j+3.805*(1-sign),.083,90*sign,1,225)
        for j in range(14):
            y=21.701+9.59*j
            put('Lantern',sign*13.431,y,.082,30,1,168)
            lamp(sign*13.431,y,.753,77,3.32)
        for j in range(9):
            y=32.186+15.252*j
            put('FirStreet',sign*12.063,y,.086,sign*17+j*53,.78+.173*cos(j*4.31),272)
            lamp(sign*10.932,y,1.731,147,5.51)
            put('FirFrost',sign*13.132,y+2.712,.081,23*j,.49+.183*cos(j*5.2))
        for j in range(6):
            y=24.9+17.733*j
            put('Arch',sign*21.32,y,.14,90,1.,204)
        for j in range(11):
            put('Sweet',sign*10.942,40.378+10.368*j,.081,sign*37+90,1.199,144)
        for j in range(4):
            put('FirFrost',sign*28.631,29.331+j*44.6,.094,j*63,1.367)
        city('Crystal',sign*21.492,-3.712,10.656,0,.63,217)
        lamp(sign*13.991,-4.341,8.113,114,3.953)
    put('Post',-3.926,21.78,.139,-17,.857)
    put('Post',3.931,21.973,.11,13,.643)
    put('Parcel',4.511,20.901,.099,-16,.491,136)
    put('Post',3.361,-8.213,.043,11,1.151)
    put('Post',-3.756,-7.89,.043,-21,.841)
    lamp(-3.99,-9.14,1.54,51,3)
    lamp(3.71,-9.76,1.745,74,3)
    lamp(0,-5.533,11.016,156,6.8,'FFD17D')
    lamp(-32.4,202.74,66.43,1022,11,'FFBA53',570)
    # Lawn tree. The central star is a little higher than the flag poles.
    put('Fir',0,108,.096,0,1.,700,'Tree')
    for j in range(8):
        a=tau*j/8-.13
        v=by(a)*5.71
        put('Parcel',v[0],108+v[1],.094,degrees(a)+90,u(.82,1.15),212)
        for k in range(3):
            radius=5.76-k*1.813
            q=by(a+.179*k)*radius
            lamp(q[0],108+q[1],1.62+k*4.34,370 if k==0 else 239,5.45,'FFAF43' if j%3 else 'FF7950',174,'Tree')
    lamp(0,107.31,16.89,1183,7.817,'FFCD67',430,'Tree')
    for j in range(18):
        q=by(j*tau/18)*8.169
        put('Lantern',q[0],108+q[1],.089,13*j,.771,212)
        lamp(q[0],108+q[1],.617,58,3.12)
    put('Post',-3.28,101.218,.089,-14,1.012)
    put('Post',-1.646,100.889,.083,-21,.634)
    put('Sweet',-4.501,101.665,.081,-8,1.818)
    put('Gift',-1.032,100.63,.096,14,.373)
    lamp(-2.694,98.813,2.,128,5.616,'FFD493')
    for x in [-24.21,22.312]:
        put('FirStreet',x,189.406,.132,0,1.711)
        lamp(x,186.03,2.98,467,9.542)
    # Small light installations extend the route to the athletics centre and water.
    for x in [91.12,117.28]:
        put('FirStreet',x,296.41,.112,11,1.747,300)
        put('Parcel',x,294.479,.136,0,1,162)
        lamp(x,294.498,2.01,476,7.5)
    for s in [-1,1]:
        for j in range(-3,4):
            x=104.2+j*7.49
            city('Star' if j%2 else 'Crystal',x,355.2+55.761*s,10.326,90*(1+s),1.162)
    for y in [4.15,45.4,90.2,135,181.11]:
        for s in [-1,1]:
            put('FirFrost',-114.596+9.479*s,y+4.31,.095,0,.782)
            put('FirStreet',-114.596+9.479*s,y-4.662,.095,0,.761)
            lamp(-114.596+8.8*s,y-3.91,2.374,181)
def homes():
    for x,y,a,s,h in [(-256.4,207.1,0,1,1),(-171.12,207.1,0,1,1),(-256.4,161.8,0,1,1),(-171.12,161.8,0,1,1),(-226.7,115.72,0,1,1),(-154.81,115.72,0,.857,1),(-218.21,69.8,0,.857,1),(-154.81,69.8,0,.857,1),(-159.12,23.74,0,1,1),(-272.28,305.65,28.5,.857,.957),(-213.27,337.31,28.5,.857,.957)]:
        city('River',x,y,0,a,[s,1,h],339)
    for x,y in [(25.7,473.1),(96,512.1),(-159.22,366.53)]:
        city('House',x,y,0,28.5,[1 if x>0 else .784,1,1.075],424)
    for idx,(x,y,s,h) in enumerate([(394.7,221.6,.841,.982),(310.75,294.53,1,1),(286.27,354.4,1,.982),(247.93,414.4,1,1),(202.71,471.8,1,1)]):
        city('House',x,y,0,0,[s,1,h],504)
        for sign in [-1,1]:
            dx=x+sign*19.81*s
            put('FirStreet',dx,y-13.52,.081,7,1.02,207)
            lamp(dx,y-14.296,1.841,289,6.18)
        for j in range(3):
            yy=y-11.22
            city('Wreath',x+(j-1)*16.1*s,yy,32.11*h,0,1.427,262)
        entry=x-29.08311*s
        put('Door',entry,y-13.104,.222*h,0,[s,1,h],195,'Court')
        for sign in [-1,1]:
            dx=entry+sign*3.953*s
            put('FirStreet',dx,y-13.831,.082,sign*25,.686,184,'Court')
            put('Parcel',dx,y-14.71,.086,sign*11,.479,102,'Court')
            lamp(dx,y-14.551,1.776,252,4.8,'FFAD50',136,'Court')
        put('Post',entry+2.933*s,y-14.348,.087,18,.677,137,'Court')
        for j in range(3):
            put('FirFrost',x-34.821,y-8.36+j*7.551,.112,41*j,.951,203)
    # The gift seen landing by the snowman is there for a visitor to find.
    put('Gift',258.516,339.12,.085,-23,.792,157,'Delivered')
    lamp(258.202,338.221,1.329,25,2.7,'FFCC88',99,'Delivered')
    # The room and the hall are both relative to the fourth floor in the running build.
    put('Loft',0,0,0,0,1,68,'Room')
    # Leave the frame, door swing and red cabinet clear on both sides of the hall.
    put('Sprig',.463,-.129,1.855,0,.196,72,'Room')
    put('FirDesk',-.572,6.224,.014,36,1.257,65,'Room')
    put('Parcel',-.539,5.954,.013,-9,.121,64,'Room')
    put('Post',.497,6.107,.015,11,.211,62,'Room')
    lamp(0,5.437,1.361,26,2.87,'FFBE6E',31,'Room')
    lamp(0,2.816,2.318,12,2.287,'FFB05B',26,'Room')
    for j in range(-8,8):
        for sign in [-1,1]:
            dx=j*3.635388889
            put('Corridor',dx,sign*.914-1.12,-.309,0 if sign==1 else 180,1.,76,'Room')
            if j%2==0 and j and abs(j)<7:
                put('Sprig',dx+.463,sign*.991-1.12,1.798,0 if sign==1 else 180,.189,57,'Room')
        if j%3==0:lamp(dx,-1.12,2.168,25,3.196,'FFBC70',44,'Room')
    # Left desk below the first loft. The case and the contents are separate.
    put('Souvenir',-1.352,4.326,.786,81.,.113,26,'Room')
    put('Nook',-1.352,4.326,.786,90.,1.,21,'Room')
    put('Globe',-1.352,4.326,.786,81.,.113,26,'Room')
    lamp(-1.156,4.231,1.028,4.28,.74,'FFCA83',15,'Room')
    lamp(-1.465,4.498,1.034,2.45,.57,'85D9FF',13,'Room')
    lamp(-1.457,4.025,1.108,2.12,.53,'FF923A',14,'Room')
    # Only the later 44 insert contains the ground-floor common room.
    put('Sprig',.068,-8.921,1.874,180,.522,74,'Lounge')
    put('FirDesk',.109,-8.421,.021,171,1.919,63,'Lounge')
    put('Parcel',-.392,-8.141,.026,150,.287,46,'Lounge')
    put('Corridor',0,-8.904,.031,180,.911,63,'Lounge')
    lamp(0,-7.99,1.761,74,3.42,'FFC270',52,'Lounge')
def build():
    BUR.mkdir(parents=True,exist_ok=True)
    evergreen.main();midnight.main();trim.main();souvenir.main()
    (BUR/'noel.json').write_text(json.dumps(dict(models=models),indent=2),'utf8')
    yard();homes()
    (ROOT/'Game/Content/FieldData/noel.tsv').write_text('\n'.join(rows)+'\n','ascii',newline='\n')
    print(len(models),'meshes',len(rows),'placements')
if __name__=='__main__':build()
