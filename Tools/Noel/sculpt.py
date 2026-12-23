"""Small batches of hand-authored Christmas props, in the campus metre coordinate system."""
from pathlib import Path
import json,sys,os,random,functools
from math import *
import numpy as np
from contextlib import contextmanager
ROOT=Path(__file__).resolve().parents[2]
os.chdir(ROOT)
sys.path.insert(0,str(ROOT/'Tools'))
from room_mesh import Geo,finish,finishes,unit,orient,serialize,models,BUR,X,Y,Z
V=np.asarray
rnd=random.Random(241225)
u=rnd.uniform
choose=rnd.choice
for key,data in {
    'needles':('104334',.82,0,0,2.3),'pine':('185239',.84,0,0,2.3),
    'spruce':('0B3935',.75,0,0,2.4),'boxwood':('23744A',.69,0,0,2.8),
    'holly':('357746',.48,0,0,2.1),'cypress':('2A6050',.63,0,0,2.1),
    'powder':('E6F6FF',.81,0,0,1.8),'snowcap':('CADFED',.82,0,0,1.6),
    'vanilla':('FFECD0',.64,0,0,2.2),'paper':('F9EFE0',.65,0,0,1.1),
    'snow':('FAF9EE',.87,0,0,3.7),'frost':('C3EFFF',.24,.27,0,12),
    'claret':('970921',.41,.06,0,2.5),'velvet':('DC1525',.68,0,0,7.2),
    'crimson':('BE0A23',.45,0,0,6.4),'silk':('F63331',.33,.11,0,8.3),
    'lacquer':('DF1024',.18,.32,0,9.6),'apple':('FA1921',.185,.23,0,16.8),
    'brass':('CA761F',.34,.66,0,2.2),'champagne':('FFCD74',.26,.64,0,6.),
    'gilt':('FFAD32',.21,.62,0,12.),'jade':('009278',.22,.31,0,6.2),
    'duck':('168F90',.36,.11,0,3.8),'bluecard':('2B6092',.43,.14,0,3.2),
    'twine':('502A1C',.69),'lead':('132023',.44,.38),'dark':('1C1113',.28),
    'coal':('1A1016',.28,.07),'carrot':('FF6719',.45,0,0,4),
    'biscuit':('B05D2B',.84,0,0,2.6),'cocoa':('7A341A',.81,0,0,2.2),
    'cream':('EEC591',.69,0,0,4.3),'blush':('FF7354',.66,0,0,5.8),
    'peach':('FFAD6E',.69,0,0,4.3),'boot':('361B24',.32,.09),
    'roseglow':('FF5241',.23,0,0,776),'sweet':('FF3422',.23,0,0,272),
    'iceglow':('91F2FF',.26,0,0,676),'butter':('FFCA71',.2,0,0,596),
    'light':('FFF1B6',.14,0,0,1190),'honey':('FFA644',.23,0,0,364),
    'pearls':('FFF3CE',.16,.06,0,151),'starheart':('FFF0AD',.25,0,1,733),
    'stargold':('FFB53F',.26,.21,1,189),'stripe':('FFBD5C',.24,.1,1,98),
    'mintglow':('49FFD8',.23,.1,0,420),'rubygem':('FF312A',.18,.27,0,48),
    'spark':('FFDD76',.18,0,0,1724)
}.items():finish('y_'+key,*data)
# Prefix at call time so existing finishes can still be used by other importers.
palette={k[2:]:v for k,v in finishes.items() if k.startswith('y_')}

@functools.lru_cache(maxsize=12)
def sphere_rings(n):
    if n==4:
        pts=np.array([[1,0,0],[0,1,0],[-1,0,0],[0,-1,0],[0,0,-1],[0,0,1]],float)
        idx=np.array([[j,(j+1)%4,5] for j in range(4)]+[[(j+1)%4,j,4] for j in range(4)])
    elif n==5:
        th=np.arange(5)*tau/5
        pts=np.concatenate([[[0,0,-1]],np.column_stack([np.cos(th)*.894427,np.sin(th)*.894427,np.full(5,-.447214)]),np.column_stack([np.cos(th+pi/5)*.894427,np.sin(th+pi/5)*.894427,np.full(5,.447214)]),[[0,0,1]]])
        idx=[]
        for i in range(5):
            j=(i+1)%5
            idx+=[[0,j+1,i+1],[i+1,j+1,6+i],[6+i,j+1,6+j],[6+i,6+j,11]]
        idx=np.array(idx)
    else:
        m=max(4,n//2)
        th,ph=np.meshgrid(np.arange(n)*tau/n,np.arange(1,m)*pi/m-pi/2)
        pts=np.vstack([(0.,0.,-1.),np.column_stack([(np.cos(th)*np.cos(ph)).ravel(),(np.sin(th)*np.cos(ph)).ravel(),np.sin(ph).ravel()]),(0.,0.,1.)])
        idx=[]
        for i in range(n):
            j=(i+1)%n;end=(m-2)*n+1
            idx.extend([[0,j+1,i+1],[end+i,end+j,len(pts)-1]])
            for a in range(1,end,n):idx.extend([[a+i,a+j,a+j+n],[a+i,a+j+n,a+i+n]])
        idx=np.array(idx)
    return pts,idx

def curve(knots,n=21):
    from scipy.interpolate import CubicSpline
    return CubicSpline(np.linspace(0.,1.,len(knots)),np.array(knots,float))(np.linspace(0.,1.,n))
def by(a):return np.array([cos(a),sin(a),0])
def loc3(c):return np.array(c,float)
def vec(c,w):return loc3(c)+loc3(w)
def circle(r,z,n=40):return np.array([r*by(a)+Z*z for a in np.linspace(0,tau,n+1)])
def from_yaw(th):return (0,0,th)
def place_on_path(path,dist):
    p=loc3(path)
    q=np.r_[0,np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))]
    n=max(2,1+round(q[-1]/dist))
    return np.column_stack([np.interp(np.linspace(0,q[-1],n),q,col) for col in p.T])
class Mesh(Geo):
    def __init__(self,name):
        super().__init__(name)
        self.name='Noel_'+name
    def surfaces(self,v,f,k,n=None,uv=None,shade=1.,tag=None):
        super().surfaces(v,f,'y_'+k,n=n,uv=uv,shade=shade,tag=tag)
        a=self.parts[-1][2]
        if a[0,15]>45 and a[0,14]<.99:a[:,14]=u(.02,.98)
    def orb(self,c,r,k,n=12,rot=None,shade=1.):
        self.orbs([c],r,k,n,rot,shade)
    def orbs(self,cs,r,k,n=5,rot=None,shade=1.):
        if not len(cs):return
        pts,idx=sphere_rings(n)
        radii=np.broadcast_to(np.array(r), (len(cs),3))
        R=orient(rot)
        v=(pts[None,:,:]*radii[:,None,:])@R.T+loc3(cs)[:,None,:]
        normals=unit(pts[None,:,:]/radii[:,None,:])@R.T
        f=idx[None,:,:]+(len(pts)*np.arange(len(cs)))[:,None,None]
        self.surfaces(v.reshape(-1,3),f.reshape(-1,3),k,normals.reshape(-1,3),shade=shade)
        a=self.parts[-1][2]
        if a[0,15]>45 and a[0,14]<.99:
            a[:,14]=np.repeat([u(.02,.98) for _ in cs],len(pts))
    def cushion(self,c,d,k,ex=.48,n=16,rot=None):
        # Closed, soft-edged superellipsoids for the sleigh and ribbon knots.
        # The generic furniture builder differs between residence layouts.
        a=np.linspace(0.,tau,n+1)[None,:]
        b=np.linspace(-1.566,1.566,max(7,1+n//2))[:,None]
        def power(x):return np.copysign(np.abs(x)**ex,x)
        cloud=np.empty((len(b),n+1,3))
        cloud[:,:,0]=power(np.cos(a))*power(np.cos(b))
        cloud[:,:,1]=power(np.sin(a))*power(np.cos(b))
        cloud[:,:,2]=power(np.sin(b))
        cloud[0,:,:]=[0.,0.,-1.]
        cloud[-1,:,:]=[0.,0.,1.]
        cloud*=np.asarray(d)*.5
        du,dv=np.gradient(cloud,axis=(1,0))
        normal=unit(np.cross(du,dv))
        normal[0]=-Z
        normal[-1]=Z
        seam=unit(normal[:,0]+normal[:,-1])
        normal[:,0]=normal[:,-1]=seam
        basis=orient(rot).T
        self.grid(cloud@basis+loc3(c),k,normal@basis)
    def lathe(self,c,profile,k,n=24,rot=None):
        grid=np.array([circle(r,z,n) for r,z in profile])
        self.grid(grid@orient(rot).T+loc3(c),k)
    def write(self,ao=False,sdf=0):
        vs=[];fs=[];offset=0
        for _,k,q,t in self.parts:
            vs.append(q);fs.append(np.column_stack([t+offset,np.zeros(len(t),int)]));offset+=len(q)
        a=np.concatenate(vs)
        b=np.concatenate(fs)
        v=a[b[:,:3],:3]
        m=np.linalg.norm(np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]),axis=1)
        b=b[m>1.e-9]
        if ao:
            from room_mesh import ambient
            ambient(a,b,23)
            a[a[:,15]>36,11]=1.
            a[:,11]=np.clip(.30+.70*a[:,11],.32,1.)
        assert np.max(np.abs(a[:,:3]))<1000 and len(b)
        serialize(self.name,a,b,['Yule'],sdf)
        self.parts.clear()

def bulbs(g,p,spacing,radius,wire=.0,colors=('light','butter','light','honey'),n=5):
    if wire:g.tube(p,wire,'brass',5,False)
    q=place_on_path(p,spacing)
    for k in dict.fromkeys(colors):
        points=[v for i,v in enumerate(q) if colors[i%len(colors)]==k]
        g.orbs(points,radius,k,n)
def star(g,c,r,ang=0,lit=True):
    # Five-point cut-glass star, ten alternately lit facets on each half.
    ring=[(sin(i*pi/5)*r*(.45 if i%2 else 1),0,cos(i*pi/5)*r*(.45 if i%2 else 1)) for i in range(10)]
    with g.at(c,(0,0,ang)):
        for s in [1,-1]:
            for i,a in enumerate(ring):
                b=ring[(i+1)%10]
                k=('starheart' if i%2 else 'stargold') if lit else ('champagne' if i%2 else 'gilt')
                g.surfaces([a,b,(0,s*.246*r,0)],[(0,1,2) if s>0 else (1,0,2)],k)
        g.tube(ring+ring[:2],.028*r,'gilt',6,False)
def flake(g,c,r,ang=0,k='iceglow'):
    with g.at(c,(0,0,ang)):
        for i in range(6):
            with g.at(rotation=(0,60*i,0)):
                g.tube([(0,0,0),(0,0,r)],.024*r,k,5,False)
                for h in [.51,.74]:
                    for s in [-1,1]:
                        g.tube([(0,0,h*r),(s*r*.176,0,(h+.197)*r)],.022*r,k,5,False)
        g.orb((0,0,0),.095*r,'light',8)
def bow(g,c,s,yaw=0,k='velvet',trim=True):
    # Pinched velvet with a second, folded surface visible inside each loop.
    with g.at(c,(0,0,yaw)):
        for sign in (-1,1):
            ring=np.linspace(0,tau,17)
            p=np.column_stack([sign*(.46-.405*np.cos(ring)),.212*np.sin(ring)-.025,.083-.13*np.cos(ring)])*s
            wide=(.131-.079*np.cos(ring)+.023*np.sin(3*ring))*s
            edge=np.column_stack([-.115*sign*wide,np.sin(ring)*wide*.12,wide])
            g.grid(np.stack([p-edge,p-.041*s*Y,p+edge],axis=1),k)
            if trim:
                for a in [-.9,.9]:g.tube(p+edge*a,.011*s,'champagne',4,False)
            t=np.linspace(0,1,13)
            v=np.column_stack([sign*(.08+.476*t+.073*np.sin(t*6.74)),-.145+.106*np.sin(t*6),-.90*t-.02])*s
            side=np.column_stack([sign*(.117+.052*t),.032*np.cos(t*8),.076+.018*t])*s
            v[-1,2]+=.046*s
            g.grid(np.stack([v-side,v-.034*s*Y,v+side],axis=1),k)
            if trim:g.tube(v+side*.91,.014*s,'gilt',5,False)
        g.cushion((0,-.147*s,0),(.375*s,.41*s,.363*s),k,.61,12)
        g.orb((0,-.32*s,0),.088*s,'gilt',8)
def gift(g,c,w,h=None,angle=0,paper='crimson',ribbon='champagne',fancy=True):
    h=h or w*.87
    with g.at(c,(0,0,angle)):
        d=w*.893
        g.box((0,0,h*.44),(w,d,h*.88),paper,.029*w)
        g.box((0,0,h*.913),(w*1.045,d*1.043,h*.177),paper,.019*w)
        for a,b in [(w*.143,d*1.057),(w*1.057,d*.156)]:
            g.box((0,0,h*.511),(a,b,h*1.021),ribbon,.007*w)
        if fancy:
            for j in (-1,1):
                for i in (-1,1):
                    t=np.linspace(0,tau,14)
                    v=np.column_stack([(1-np.cos(t))*.155*i,(1-np.cos(t))*.099*j,np.sin(t)*.087+h/w+.062-.089*np.cos(t)])*w
                    edge=loc3([-.021*i,.046*j,0])*w
                    g.grid(np.stack([v-edge,v+edge],axis=1),ribbon)
            g.orb((0,0,h*1.091),w*.089,ribbon,10)
        else:
            g.orbs([(w*.113*j,0,h+w*.069) for j in (-1,1)],(w*.172,w*.087,w*.078),ribbon,7)
def candy(g,c,h=1.7,ang=0):
    with g.at(c,(0,0,ang)):
        r=.048*h
        arc=np.linspace(0,pi*.96,20)
        pts=np.vstack([np.column_stack([np.zeros(18),np.zeros(18),np.linspace(.012,.79,18)]),np.column_stack([.16*(1.-np.cos(arc)),np.zeros(20),.79+.16*np.sin(arc)])]) * h
        pts=np.delete(pts,18,axis=0)
        # The red and cream spirals share edges. Overlaid cylinders used to
        # intersect and flicker on the curved part of the candy cane.
        q=place_on_path(pts,h*1.28/163)
        a=np.linspace(0,19*pi,len(q))[:,None]
        normals=unit(np.cross(np.gradient(q,axis=0),Y))
        for start,end,key in [(0.,2.73,'lacquer'),(2.73,tau,'vanilla')]:
            axis=V([np.cos(a+t)*normals+np.sin(a+t)*Y for t in np.linspace(start,end,9)])
            g.grid(q+r*axis,key,norm=axis)
        g.orbs([pts[0],pts[-1]],r,'vanilla',8)
