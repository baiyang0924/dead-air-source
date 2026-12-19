"""Rebuild only the add-on for the 44-family towers. Run from the game root."""
import argparse
from suite import *
from room_mesh import *

def slab(g,x0,x1,y0,y1,top=0,depth=.151,k='chalk'):
    between(g,(x0,y0,top-depth),(x1,y1,top),k,solid=(4,8))

def deck():
    g=Geo('Deck')
    w=W/2-.06
    y=EDGE-.02
    # Upper slabs leave two real open stairwells. The landing is contiguous
    # with the corridor and has the same collision source as the floor.
    slab(g,-w,w,-y,2.04)
    Xs=xbay(STAIRS[1]);r=WIDTH-.036
    for a,b in [(-w,-Xs-r),(-Xs+r,Xs-r),(Xs+r,w)]:slab(g,a,b,2.04,y)
    for x in [-Xs,Xs]:slab(g,x-r,x+r,6.673,y)
    for s in [-1,1]:
        x=s*(w-.061)
        g.box((x,0,H/2),(.081,y*2,H+.028),'white',solid=(0,1))
        g.box((x-s*.047,0,1.624),(.02,1.4,1.51),'pale')
        g.box((x-s*.06,0,1.618),(.03,.04,1.535),'alloy')
        for k in [-1,1]:
            g.box((x-s*.057,k*.718,1.606),(.031,.071,1.57),'alloy')
    return g

def shell_ends(g,top,ground=False):
    for s in [-1,1]:
        if ground:
            # Transparent doors remain at the sides of the open main entrance.
            for a,b in [(-32.93,-1.034),(1.034,32.93)]:
                between(g,(a,EDGE-.151,0),(b,EDGE-.011,top),'white',solid=(0,1))
            g.box((0,EDGE-.064,2.931),(2.151,.126,.788),'white',solid=(0,1))
            for k in [-1,1]:
                g.box((k*1.051,EDGE+.279,1.266),(.043,.866,2.521),'alloy',solid=(0,4))
                g.box((k*1.102,EDGE+.262,1.318),(.058,.059,2.589),'chrome')
            g.box((0,EDGE+.276,2.547),(2.102,.872,.051),'alloy')
            g.box((0,EDGE+.255,-.014),(2.155,.88,.032),'slate')
            g.box((0,EDGE+.142,-.077),(7.705,5.55,.142),'pave',solid=(4,1))
            g.box((0,EDGE+1.69,3.553),(8.058,3.288,.365),'chalk',solid=(4,1))
            for k in [-1,1]:g.box((3.2*k,EDGE+1.887,1.73),(.471,.521,3.46),'warm',solid=(2,1))
        else:g.box((0,EDGE-.085,1.62),(65.95,.137,top),'wall',solid=(0,1))
        # Apply the same boxes to the opposite face.
        if s<0:
            for _,_,a,_ in g.parts:a[:,[0,1,3,4]]*=-1
            g.boxes=[([-x,-y,z],d,k,m) for (x,y,z),d,k,m in g.boxes]

def foyer(entry):
    g=Geo('Lobby' if entry else 'Commons')
    top=3.28
    shell_ends(g,top,entry)
    if entry:slab(g,-32.93,32.93,-9.201,9.201,0,.219,'tile')
    if entry:
        for s in [-1,1]:g.box((32.927*s,0,1.62),(.129,18.353,3.315),'white',solid=(0,1))
    for sign in [-1,1]:
        with g.at(rotation=(0,0,0 if sign>0 else 180)):
            for j in range(18):
                x=xbay(j)
                if sign==1 and j in STAIRS:continue
                if entry and j in (8,9):continue
                g.box((x,9.042,1.715),(2.105,.043,1.914),'slate')
                g.box((x,9.011,1.721),(1.995,.022,1.821),'pale')
                for dx in [-.494,.494]:g.box((x+dx,8.987,1.734),(.931,.022,1.39),'stripe')
                g.box((x,8.96,.779),(2.211,.271,.049),'quartz')
                if (j%3)==2 or j in (7,10):
                    g.box((x+WIDTH-.165,4.553,1.653),(.286,6.605,3.306),'blue' if j%2 else 'warm',solid=(0,5))
                    g.box((x+WIDTH-.16,1.28,1.537),(.304,.112,3.074),'maple')
                for dx in [-.9,.9]:
                    g.box((x+dx,4.94,2.99),(.094,2.59,.043),'light')
                if j%2:
                    for xx in [-1,1]:
                        g.box((x+xx*.699,6.362,.423),(1.311,1.073,.827),'oak',solid=(0,3))
                        g.box((x+xx*.699,6.362,.844),(1.365,1.128,.052),'maple')
                        g.box((x+xx*.699,6.362,1.01),(1.301,.034,.38),'blue')
                        for yy in [-1,1]:
                            g.box((x+xx*.699,6.362+yy*.839,.25),(.492,.53,.468),'enamel',solid=(0,6))
                            g.box((x+xx*.699,6.362+yy*1.063,.637),(.5,.097,.568),'wash')
                else:
                    for yy in [3.38,5.56]:
                        g.box((x,yy,.314),(2.38,.808,.517),'slate',solid=(0,6))
                        g.box((x,yy+(.319 if yy>5 else -.319),.649),(2.407,.141,.514),'denim')
                        g.box((x,yy,.55),(2.327,.697,.133),'wash')
                    g.box((x,4.485,.254),(1.476,.637,.429),'oak',solid=(0,3))
                    g.box((x,4.485,.487),(1.508,.686,.047),'milk')
                g.box((x,2.275,.011),(2.717,.061,.015),'oak')
            if entry:
                for x in [-3.483,3.483]:
                    g.box((x,6.17,1.533),(.305,4.54,3.266),'maple',solid=(2,3))
                    g.box((x,3.886,1.508),(.34,.083,3.056),'gold')
                    for k in range(4):g.box((x+(.16 if x<0 else -.16),5.891+k*.47,1.61),(.09,.333,1.247),'milk')
                g.box((0,6.318,3.031),(3.964,.137,.066),'light')
                g.box((0,3.822,3.031),(3.964,.137,.066),'light')
    for x in np.linspace(-31.,31.,24):
        g.box((x,0,.004),(1.291,1.852,.008),'tile')
    return g

def stair():
    g=Geo('Stair')
    r=WIDTH-.052
    hi=.5*H
    for sign in [-1,1]:
        g.box((sign*(WIDTH-.042),5.119,H*.5),(.078,8.007,H),'white',solid=(0,5))
        g.box((sign*(WIDTH-.105),4.538,1.245),(.024,6.656,.23),'blue')
    g.box((0,6.673,H*.5),((WIDTH-.033)*2,.061,H),'warm',solid=(0,1))
    g.box((0,6.633,2.767),(1.335,.021,.089),'light')
    g.box((0,EDGE-.103,H*.5),(WIDTH*2,.189,H),'white',solid=(0,1))
    slab(g,-r,r,5.24,6.671,hi,.14,'pave')
    for j in range(10):
        for s in [-1,1]:
            u=j if s<0 else 9-j
            y=2.04+(u+.5)*.32
            h=(0 if s<0 else hi)+hi*(j+1)/10
            x=s*(r*.5+.038)
            g.box((x,y,h-.138),(r-.081,.32,.276),'pave',solid=(4,1))
            g.box((x,y+.129*s,h-.008),(r-.093,.054,.019),'quartz')
            if j%2==0:g.rod((s*.069,y,h-.131),(s*.069,y,h+.878),.018,'nickel')
    g.box((0,3.609,1.57),(.119,3.329,3.155),'white',solid=(0,4))
    for s in [-1,1]:
        x=s*(r-.096)
        g.rod((x,2.143,.98 if s<0 else H+.928),(x,5.112,hi+.977),.033,'oak3',11)
        for i in range(3):
            y=2.392+i*1.228
            h=(y-2.04)/3.2*hi;z=.871+(h if s<0 else H-h)
            g.rod((x,y,z),(x+s*.143,y,z),.021,'chrome')
    return g


def corridor():
    g=Geo('Hall')
    # Parallel timber fins and inset line lights as in the opening shot.
    for i in range(-272,273):
        g.box((i*.12,0,2.866),(.063,2.186,.163),'ceiling',shade=.93+.075*math.cos(i*2.47))
    g.box((0,0,2.969),(65.671,2.095,.079),'seal')
    for i in range(-13,14):
        x=i*2.4
        for y in [-.502,.502]:
            g.box((x,y,2.792),(.083,.942,.067),'alloy')
            g.box((x,y,2.752),(.042,.858,.021),'light')
    for i in range(-40,41):
        g.box((i*.808,0,.006),(.806,1.653,.013),'tile',shade=1-.019*math.sin(i))
    for s in [-1,1]:
        g.box((0,s*.931,.006),(65.69,.21,.017),'border')
        for i in (-3,-1,1,3):
            x=2*i*BAY
            k='gold' if i in [-1,3] else 'white'
            g.box((x,s*.987,1.365),(.395,.132,2.724),k)
            if s>0:
                g.box((x,0,2.66),(.417,2.089,.311),k)
                for y in [-.473,.473]:g.box((x,y,2.499),(.067,.67,.029),'light')
                g.rod((x-.099,0,2.495),(x-.099,0,2.529),.054,'light',13)
        for i in [-3,-1,1,3]:
            x=2*i*BAY+2.197
            g.box((x,1.038*s,.251),(.32,.039,.164),'ink')
            g.box((x,1.016*s,.251),(.297,.012,.146),'green')
            g.box((x,1.006*s,.252),(.16,.008,.026),'led')
            for a in [-1,1]:g.box((x+s*.071,1.*s,.251+a*.023),(.075,.008,.018),'led',rot=(0,40*a*s,0))
        for i in (-1,1):
            x=xbay(6 if i<0 else 11)+s*1.233
            g.box((x,s*1.029,1.136),(.687,.096,1.179),'alloy')
            g.box((x,s*.976,1.142),(.613,.041,1.117),'ruby')
            for j in range(3):
                g.box((x+(j-1)*.175,s*.952,1.209),(.145,.008,.439),'white')
                g.box((x+(j-1)*.175,s*.944,1.274),(.101,.008,.128),'ruby')
                for z in [1.,1.053,1.105]:
                    g.box((x+(j-1)*.175,s*.944,z),(.093,.009,.013),'grey')
            g.rod((x+.253,s*.933,1.007),(x+.253,s*.933,1.276),.012,'chrome')
    return g

def stair_cap():
    g=Geo('StairCap')
    for s in [-1,1]:g.box((s*(WIDTH-.042),5.119,H*.5),(.078,8.007,H),'white',solid=(0,5))
    g.box((0,6.673,H*.5),((WIDTH-.033)*2,.061,H),'warm',solid=(0,1))
    g.box((0,EDGE-.103,H*.5),(WIDTH*2,.189,H),'white',solid=(0,1))
    for x,y,w,d in [(-WIDTH*.5,2.019,WIDTH,.067),(0,3.432,.073,2.88)]:
        g.box((x,y,.504),(w,d,1.04),'slate',solid=(0,4))
        g.box((x,y,1.027),(w+.033,d+.033,.059),'maple')
    return g

def utility():
    g=Geo('Utility')
    g.box((0,D*.5,1.56),(BAY-.02,D-.061,3.12),'white',solid=(0,1))
    for j in range(2):
        g.box(((j-.5)*.716,.014,1.11),(.692,.051,2.216),'alloy')
        for k in range(10):g.box(((j-.5)*.711,-.018,.198+.046*k),(.572,.024,.012),'slate')
        g.box(((j-.5)*.089,-.049,1.099),(.019,.032,.366),'chrome')
    return g

def distant():
    g=Geo('Distant')
    # Occlude the distant recessed windows with the same door and balcony
    # dimensions as the near mesh. No invisible volumes in playable space.
    g.box((0,-.01,1.546),(BAY,.067,3.081),'blue')
    for s in [-1,1]:
        g.box((s*A,4,1.5),(.06,8,3.14),'white')
        g.box((s*1.348,4.761,1.244),(.812,4.193,2.312),'maple')
        g.box((s*1.303,L-.035,1.49),(.637,.146,3.02),'pale')
        g.box((s*1.047,L-.099,1.325),(.395,.126,2.65),'curtain')
        g.box((s*1.406,D-.635,1.142),(.626,1.095,2.273),'slate' if s<0 else 'oak')
    g.box((0,D-.073,.565),(2*A,.128,1.126),'warm')
    g.box((0,D-.073,2.91),(2*A,.129,.518),'white')
    g.box((-.526,L,.991),(.973,.027,2.459),'glass')
    g.box((0,L,1.201),(.065,.045,2.502),'ink')
    return g

def assemble():
    return [*roomset(),deck(),stair(),foyer(True),foyer(False),corridor(),utility(),distant(),stair_cap()]

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--geometry',action='store_true',help='only prepare meshes')
    cli.add_argument('--atlas',action='store_true',help='only rebuild collision')
    cli.add_argument('--archive',action='store_true',help='export the private .glb reference')
    arg=cli.parse_args()
    parts=assemble()
    if not arg.atlas:
        frame_shell()
        texture()
        rp.store_prints()
        for g in parts:
            g.save(sdf=.55 if g.name in ('Home_Suite','Home_Deck','Home_Stair','Home_Lobby','Home_Commons') else 0,
                   occlude=g.name not in ['Home_Reveal','Home_Distant'])
        save_manifest()
        if arg.archive:
            from home_archive import export
            export(parts)
    if not arg.geometry:
        from home_cells import augment
        augment(parts)
