from sculpt import *

def fir(g,H=16.,hero=True,lit=True,table=False):
    w=H/16
    # Cut boughs, staggered in whorls. The lowest and uppermost limbs hang differently.
    def width(z):
        return .106+5.16*max(0.,(15.91-z)/14.69)**.936
    tiers=22 if hero else (11 if table else 14)
    g.lathe([0,0,0],np.array([[.34,0],[.29,1.36],[.12,12],[.05,15.9]])*w,'twine',14)
    g.lathe([0,0,0],np.array([[.02,1.08],[4.,1.25],[3.45,4.32],[2.12,8.92],[.92,13.97],[.05,15.85]])*w,'spruce',29)
    for i,z in enumerate(np.linspace(1.22,15.76,tiers)):
        t=i/tiers
        r=width(z)
        count=int((22 if hero else 13)*(1-t*.53))
        for j in range(count):
            th=(j+u(-.142,.142))*tau/count+.7543*i
            d=by(th)
            side=by(th+pi*.5)
            a=r*u(.931,1.038)
            b=pi*max(1.,a)*u(1.12,1.59)/count
            h=u(.42,.64)*(1.-.69*t)
            phi=u(0,tau)
            drop=u(.05,.30)
            def branch(p,f,snow=False):
                q=f*(sin(p*2.33+.26)**.74)
                length=p*a*(1-.18*f*f)+.064*a*sin(p*5+phi)*p*(1-p)
                y=.42*h*sin(p*3.+phi)+q*b
                hole=.21*h*sin(9*p+phi)+.065*h*cos(17*p)
                zz=z+(1-p)*(.35+.238*a)+h*(.23-.99*q*q)+hole-.21*sin(p*pi)+.13*p**6
                zz-=drop-.07*sin(f*3)*p
                if snow:zz+=.103+h*.097*cos(16*p+4*f+phi)
                return (length*d+y*side+zz*Z)*w
            def sample(ps,fs,snow=False):
                return np.array([[branch(p,f,snow) for f in fs] for p in ps])
            vv=sample([.14,.46,.681,.871,1.],[-1,-.53,0,.53,1])
            pine=choose(['pine','spruce','needles','cypress','pine'])
            g.grid(vv,pine,flip=True,shade=u(.81,1.16))
            if hero:
                # Feathery edge shoots and smaller lateral fans.
                for sign in [-1,1]:
                    for k in range(5):
                        p=.38+.123*k
                        mid=branch(p,.29*sign)
                        edge=branch(p,.84*sign)
                        tip=branch(p+.153,.95*sign)-.11*w*Z+side*sign*.18*w
                        back=branch(p+.192,.42*sign)-.14*w*Z
                        g.quad(mid,edge,tip,back,choose(['boxwood',pine,'holly']),u(.71,1.12),sign<0)
                for l in range(4):
                    v0,v1=vv[-1,l],vv[-1,l+1]
                    v2=(v0+v1)*.5+w*(.126*d-u(.12,.29)*Z)
                    g.surfaces([v0,v1,v2],[(0,2,1)],'pine')
            if u(0,1)<.58 or (not lit and u(0,1)<.42):
                mx=u(.84,.96)
                q=u(.13,.52) if hero else .22
                vv=sample([q,q*.5+mx*.5,mx],[-.72,-.22,.31,.74] if hero else [-.75,0,.75],True)
                vv[:,(0,-1),2]-=.061*w
                g.grid(vv,choose(['powder','snowcap','snowcap']),flip=True)
    if not lit:return
    n=12 if hero else (5 if table else 7)
    for i in range(n):
        z=1.42+13.37*i/n
        count=max(3,round(width(z)*1.83))
        spans=7 if hero else 5
        pts=[]
        for a in np.linspace(0,tau,count*spans+1):
            t=a/tau
            v=z+(13.36/n)*t-(.26 if hero else .38)*(.5-.5*cos(count*a))
            pts.append(w*((width(v)+.18)*by(a+i*.29)+Z*v))
        bulbs(g,pts,w*(.196 if hero else .49),w*(.063 if hero else .122),.024*w if hero else .046*w,
              ('light','honey','butter','light','light','butter','light'),5 if hero else 4)
        if hero and i%2==0:
            p2=[pt+.14*w*Z for pt in pts]
            g.tube(p2,.055*w,'gilt',6,False)
            g.orbs(place_on_path(p2,.41*w),.072*w,'pearls',5)
    colors=['apple','lacquer','gilt','jade','champagne','rubygem','gilt']
    for i in range(15 if hero else 8):
        z=1.29+i*(13.81/(15 if hero else 8))
        nn=max(2,int(width(z)*(4.66 if hero else 2.99)))
        for j in range(nn):
            a=tau*(j+u(-.21,.21))/nn+i*.691
            l=z+u(-.342,.31)
            size=w*u(.145,.258)*(1.15-.024*z)*(1 if hero else 1.29)
            p=(by(a)*(width(l)+u(.049,.22))+Z*l)*w
            k=choose(colors)
            if hero and j%8==4 and i%3==1:
                star(g,p,.384*w,degrees(a)+90,i%2==0)
            elif hero and j%10==5 and i%3==0:
                bow(g,p,.643*w,degrees(a)+90,'silk',False)
            else:
                g.orb(p,size,k,8 if hero else 5)
                if hero:
                    g.tube([p+Z*size*.9,p+Z*size*1.28],size*.29,'champagne',6,False)
                    g.orb(p+.81*size*unit(Z+by(a-.6)),size*.17,'pearls',4)
    g.tube([Z*15.66*w,Z*16.64*w],.081*w,'gilt',8)
    star(g,Z*16.75*w,1.23*w,0)
    star(g,Z*16.75*w,1.23*w,90)
    g.orb(Z*16.75*w,.35*w,'light',8)

def wreath(g,c=(0,0,0),r=1.,yaw=0,detail=1):
    with g.at(c,(0,0,yaw)):
        q=np.linspace(0,tau,47)
        pts=np.array([by(a)*r for a in q])[:,[0,2,1]]
        g.tube(pts,r*.202,'needles',8,False)
        count=65 if detail else 33
        for j in range(count):
            a=j*tau/count
            rad=by(a)[[0,2,1]]
            side=by(a+pi/2)[[0,2,1]]
            p=rad*r
            for s in ([-1,0,1] if detail else [-1,1]):
                mid=p+(s*rad*.156-.098*Y)*r
                g.orb(mid,(.12*r,.13*r,.273*r),choose(['spruce','pine','boxwood','cypress']),5,(0,-degrees(a)+s*34,0))
                if detail and s!=0:
                    d=rad*(s*.173)+side*.264-Y*.072
                    g.surfaces([mid+Y*.027*r,mid-Y*r*.156,mid+d*r,mid+side*.077*r+rad*.068*r],[(0,1,2),(1,3,2)],'holly')
            if j%3==0:g.orb(p-Y*.233*r,.088*r,choose(['apple','gilt','lacquer']),8 if detail else 5)
            else:g.orb(p+(rad*.157*cos(j*1.591)-Y*.242)*r,.036*r,'butter',5)
        bow(g,(0,-.251*r,-.86*r),r*.77,0,'silk',bool(detail))
        g.orb((-.144*r,-.322*r,-1.236*r),(.155*r,.13*r,.168*r),'gilt',10)
        g.orb((.144*r,-.322*r,-1.275*r),(.155*r,.13*r,.168*r),'gilt',10)
def garland(g,start,end,drop=.68,r=.16,n=2,detail=1,decor=True):
    x1=loc3(start);x2=loc3(end)
    L=np.linalg.norm(x2-x1)
    def p(t):return (x1*(1.-t)+x2*t)-Z*drop*(1.-(2*abs((t*n)%1-.5))**2)
    length=int(L/r/.71)
    pts=[p(t) for t in np.linspace(0,1,1+n*11)]
    g.tube(pts,r,'spruce',7,False)
    for j,t in enumerate(np.linspace(0,1,length+1)):
        mid=p(t)
        for a in range(2 if detail else 1):
            d=(-1 if (a+j)%2 else 1)
            g.orb(mid+r*loc3([0,-.37,d*.56]),r*loc3([1.412,.79,.67]),choose(['pine','cypress','boxwood','spruce']),5 if detail else 4,(0,30*d,0))
        if j%4==0:g.orb(mid+r*loc3([0,-1.13,.33*cos(j*1.84)]),r*.58,choose(['apple','gilt','lacquer']),7 if detail else 5)
        if j%2:g.orb(mid+r*loc3([0,-1.26,.57*sin(j*1.66)]),r*.317,'butter',5)
    if decor:
        for v in range(n+1):
            bow(g,p(v/n)-Y*r*.99,r*2.52,0,'silk',False)
def lantern(g,c,height=1.2):
    with g.at(c):
        h=height/1.2
        g.lathe((0,0,0),np.array([[.001,.016],[.29,.016],[.29,.115],[.221,.173],[.24,.22],[.164,.22]])*h,'lead',8)
        g.lathe((0,0,0),np.array([[.26,.711],[.27,.77],[.135,.895],[.048,.979],[.008,.982]])*h,'brass',8)
        g.tube([Z*.212*h,Z*.735*h],.192*h,'honey',8)
        for a in np.arange(0,tau-.01,pi/4):
            g.tube([by(a)*.239*h+Z*.196*h,by(a)*.246*h+Z*.72*h],.018*h,'lead',5,False)
        g.ring(Z*1.045*h,Y,.101*h,.02*h,'brass',14)
        g.orb((0,0,.951*h),(.113*h,.115*h,.055*h),'snow',8)
def present_cluster(g):
    rng=random.Random(6)
    for j,(x,y,z,w,h) in enumerate([(-.52,0,0,1.22,.98),(.41,-.15,0,.88,.9),(.14,-.84,0,.63,.49),(-.73,.13,1.016,.649,.72),(-1.07,-.84,0,.72,.463),(1.19,.17,0,.761,1.22),(1.014,-.641,0,.52,.48)]):
        paper,ribbon=[('crimson','gilt'),('duck','champagne'),('vanilla','crimson'),('gilt','velvet'),('bluecard','powder'),('apple','champagne'),('paper','jade')][j]
        gift(g,(x,y,z),w,h,rng.uniform(-13,17),paper,ribbon)
    candy(g,(-.74,.497,0),2.71,-82)
    lantern(g,(.642,-1.18,0),.888)
def main():
    g=Mesh('Fir');fir(g);g.write()
    g=Mesh('FirStreet');fir(g,5.,False,True);g.write()
    g=Mesh('FirFrost');fir(g,4.,False,False);g.write()
    g=Mesh('FirDesk');fir(g,.744,False,True,True);g.write(True)
    g=Mesh('Parcel');present_cluster(g);g.write(True)
    g=Mesh('Wreath');wreath(g);g.write(True)
    g=Mesh('Sprig');wreath(g,detail=0);g.write()
    g=Mesh('Star');star(g,(0,0,0),1.);g.write()
    g=Mesh('Crystal');flake(g,(0,0,0),1.);g.write()
    g=Mesh('Lantern');lantern(g,(0,0,0));g.write(True)
    g=Mesh('Sweet');candy(g,(0,0,0));bow(g,(0,-.069,1.05),.31);g.write(True)
if __name__=='__main__':main()
