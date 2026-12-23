"""Double exposures for 中侨一键入冬. One continuous lens path for each matched pair.
Run python Promo/Noel/frost.py FirstLook --samples 4 for both sets of stills.
"""
from winter import V,arc,mix,lerp,cue,home,shot,polar,s,clip,write,floors
from math import pi,sin,cos
import argparse,numpy as np

D=[]
# Overlap of the day and night negatives, in 60 Hz frames (exclusive end).
BLENDS=[(16,61), (164,205), (282,325), (405,448), (519,575), (800,836)]
def change(frame):
    for j,(start,end) in enumerate(BLENDS):
        if start<=frame<end:
            u=(frame-start)/(end-start-1)
            return j,1.-u if j==5 else u
    return -1,0.

def arch(t):
    # The gate is a continuous tracking shot split across the loop point.
    eye=V(-.739+.733*t,-36.644+3.144*t,2.414+.177*t)
    aim=V(-.064+.051*t,.27,8.977-.736*t)
    team=None
    if t<0:
        f=(t+3.)/3.
        team=(-29.16+54.29*f,5.36+4.847*f,25.47+3.368*f+.934*sin(2.*pi*f),
                5.6,5.23+3.9*cos(2.*pi*f),-4.63,1.714)
    return cue(eye,aim,46.64+.576*t,t=t+9.7,moon=(.095,.519,.0587),team=team,orientation=-.068,
               aurora=1.611,hour=12.,ev=.257,flurry=.718,bloom=.727)

@shot(D,2.5)
def arrival(u,t):return arch(t)
@shot(D,2.)
def steeple(u,t):
    v=arc(u,.21)
    eye=polar((-32.4,202.74,0.),28.786+6.74*v,-18.25+33.21*v,29.842+9.811*v)
    aim=(-32.298,201.531,45.368+1.918*v)
    return cue(eye,aim,35.45+1.83*u,roll=-2.63+4.385*v,moon=(-1.343,.587,.055),orientation=.113,
               t=10.69+t,hour=11.981+.019*s(u*1.61),ev=.24,bloom=.681,flurry=.583)
@shot(D,2.)
def homecoming(u,t):
    v=arc(u,.255)
    x=29.08311 if len(floors)==14 else 0.
    eye=V(253.18+x+7.032*v,326.715+3.062*v,3.055+3.517*v)
    aim=V(257.863+x+.061*v,343.029,6.936+1.226*v)
    return cue(eye,aim,51.238+1.226*v,roll=-1.66+2.734*v,moon=(.17,.857,.055),
               t=t+3.105,flurry=.638,ev=.293,bloom=.718)
@shot(D,2.)
def cabin(u,t):
    v=arc(u,.355)
    eye=lerp((.147,3.966,.931),(-.073,2.796,1.471),v)
    aim=lerp((-.049,6.091,1.119),(.039,5.681,1.201),v)
    return home(eye,aim,56.2+8.18*v,roll=1.12-2.22*u,t=t+6.67,ev=.18,bloom=.655)
@shot(D,2.5)
def wishes(u,t):
    v=arc(u,.314)
    eye=polar((0.,108.,0.),32.681-8.78*v,-18.69+21.18*v,2.38+1.218*v)
    aim=lerp((-7.41,113.1,8.821),(-2.812,110.631,9.876),v)
    return cue(eye,aim,40.128+1.716*v,t=9.72+t,moon=(-.129,.569,.052),orientation=.04,aurora=1.692,
               kindle=-1.+21.151*arc(clip((u-.113)*2.297),.22),hour=12.,ev=.214,bloom=.849,flurry=.694)
@shot(D,3.)
def overgate(u,t):return arch(t-14.)

def postcards():
    # Hold a photographic view after the star has come up. Leave a gap
    # between the bright moon and the divide on the two-season jacket.
    winter=wishes(.484,9.713)
    winter[11:14]=[-.008,.624,.053]
    winter[23]=99.
    day=winter.copy()
    day[26]=.322
    day[28]=.027
    return [('LawnDay',164,day,True),('LawnNight',187,winter,False)]

def matched(folder):
    """Check both passes use the identical moving lens and pose, all the way to the loop."""
    rows=[line.split() for line in (folder/'camera.txt').read_text('ascii').splitlines()]
    data={row[0]:row[2:] for row in rows}
    common={i for a,b in BLENDS for i in range(a,b)}
    assert len(data)==len(rows)==840+len(common)+2
    # The sky and foliage must also run continuously across the edit.
    assert rows[39][0]=='D00839' and rows[40][:2]==['D00000','1']
    assert data['LawnDay'][-1]=='Ordinary' and len(data['LawnNight'])==38
    assert all(data['LawnDay'][j]==data['LawnNight'][j] for j in range(38) if j not in (26,28))
    for i in range(840):
        primary=data[f'D{i:05d}']
        if i not in common:continue
        ordinary=data[f'E{i:05d}']
        assert ordinary[-1]=='Ordinary' and len(ordinary)==39 and len(primary)==38
        # Only bloom and exposure are allowed to change between passes.
        assert all(primary[j]==ordinary[j] for j in range(38) if j not in (26,28)),i
    first=np.array(data['D00000'][:7],float)
    prior=np.array(data['D00839'][:7],float)
    following=np.array(data['D00001'][:7],float)
    assert np.allclose(first-prior,following-first,rtol=0,atol=4e-7)
    return len(common)

def expose(folder,samples=0,gate_only=False):
    pos=0
    cues=[]
    for j,((fn,span),(p,q)) in enumerate(zip(D,BLENDS,strict=True)):
        end=pos+int(span*60)
        assert pos<=p<q<=end
        def lens(i,ordinary):
            shotdata=fn((i-pos)/(end-pos-1),i/60.)
            if ordinary:
                # Daylight camera filters. Motion and projection stay locked.
                shotdata[26]=.322
                shotdata[28]=.027
            return shotdata
        if samples:
            for k,i in enumerate(np.linspace(pos,end-1,samples).round().astype(int)):
                for day in (True,False):
                    cues.append((f'D{j}_{k}_'+('a' if day else 'b'),140 if not cues else 45,lens(i,day),day))
        else:
            for day in (True,False) if j<5 else (False,True):
                before=(j<5)==day
                for i in range(pos,q) if before else range(p,end):
                    letter='E' if day and p<=i<q else 'D'
                    hold=141 if not cues else 61 if i==(pos if before else p) else 1
                    cues.append((f'{letter}{i:05d}',hold,lens(i,day),day))
        pos=end
    if not samples:
        assert len(cues)==len(set(row[0] for row in cues))==pos+sum(q-p for p,q in BLENDS)
        assert pos==840
        # End and start are one daylight dolly. Recording the two halves
        # together keeps the clouds moving when the video loops.
        end_count=pos-BLENDS[-1][0]
        gate=cues[-end_count:]+cues[:BLENDS[0][1]]
        assert all(row[3] for row in gate)
        gate=[(tag,174 if not i else 1,view,mode) for i,(tag,_,view,mode) in enumerate(gate)]
        cues=gate if gate_only else gate+cues[BLENDS[0][1]:-end_count]+postcards()
    write(folder,cues)
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('name')
    parser.add_argument('--samples',default=0,type=int)
    parser.add_argument('--stills',action='store_true')
    parser.add_argument('--loop',action='store_true')
    args=parser.parse_args()
    if args.stills:write(args.name,postcards())
    else:expose(args.name,args.samples,args.loop)
