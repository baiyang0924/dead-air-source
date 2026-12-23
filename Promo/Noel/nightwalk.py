"""Nine bars on campus. Offscreen UE camera path in site metres, 60 fps."""
from stage import *
import json

def point(start,end,u):
    return np.asarray(start)+(np.asarray(end)-start)*(.84*u+.16*u*u*(3.-2.*u))

def take(n):
    cut,local=divmod(n,120)
    u=local/119.
    t=n/60.+7.11
    def move(a,b,c,d,f,g,roll=0,moon=(.163,.379,.052),**kwargs):
        return cue(point(a,b,u),point(c,d,u),point(f,g,u),roll=roll*(1-u),t=t,moon=moon,**kwargs)
    if cut==0:
        return move((184.4,292.69,2.18),(193.8,295.91,3.48),
                    (194.1,318.,4.797),(194,318,4.454),48.,47.,roll=-1.07,
                    moon=(.361-.352*u,.598,.07),ev=.25,flurry=.739,bloom=.637)
    if cut==1:
        return move((22.33,25.49,26.9),(34.17,36.29,20.72),
                    (54.3,54.5,9.559),(57.31,57.109,10.713),48.,43.,roll=2.669,
                    moon=(.859,.168+.071*u,.049),flurry=.711,bloom=.634,ev=.317)
    if cut==2:
        return move((-305.731,160.03,1.487),(-302.858,158.643,1.64),
                    (-297.371,160.143,2.426),(-297.445,160.082,2.073),52.,52.,
                    moon=(1.421,.642,.061),ev=.116,flurry=.754,bloom=.548)
    if cut==3:
        return move((-315.191,176.881,1.513),(-313.314,178.176,1.597),
                    (-307.879,176.745,2.343),(-307.938,176.657,1.989),54.,55.,
                    moon=(1.741,.619,.054),ev=.12,flurry=.753,bloom=.56)
    if cut==4:
        return move((319.585,216.631,1.931),(320.097,216.73,1.853),
                    (320.336,217.814,1.646),(320.377,217.843,1.509),52.,47.,
                    focus='subject',iris=1.674,ev=.39,flurry=0.,bloom=.667)
    if cut==5:
        return move((160.731,230.969,6.753),(164.819,231.511,7.925),
                    (176.441,231.54,10.723),(173.92,231.51,11.873),53.,47.,
                    ev=.157,flurry=0.,bloom=.58)
    if cut==6:
        return move((-99.66,90.221,1.619),(-109.681,90.198,2.016),
                    (-122,90.201,4.071),(-122.437,90.2,3.38),50.,52.,
                    moon=(-1.54,.423,.047),ev=.17,flurry=.869,bloom=.633)
    if cut==7:
        return move((192.241,304.72,3.364),(200.86,305.095,7.256),
                    (229.62,333.176,13.828),(234.26,335.64,16.336),39.,38.,
                    moon=(.817,.813,.057),flurry=.718,ev=.218,bloom=.601)
    k=.42*u+.58*(1-(1-u)**2)
    sky=.169+u*.156
    return move((188.87,286.821,2.243),(183.86,287.31,1.863),
                (194,318,7.792),(194,318,8.552),44.,44.,
                moon=(sky,.588,.068),team=(177.76+12.52*u,311.,14.41+2.247*k,0.,5.41-4.76*u,-5,1.051),
                ev=.211,flurry=.712,bloom=.716)

def scouts():
    for j in range(9):
        for i in (0,60,119):
            n=120*j+i
            yield ('N%05d'%n,136 if n==0 else 31,take(n))

def film():
    for n in range(1080):
        yield ('N%05d'%n,146 if n==0 else 45 if n%120==0 else 1,take(n))

def album():
    locations=json.loads((root/'Tools/Noel/trail.json').read_text('utf8'))
    for j,(name,eye,look,fov) in enumerate(locations):
        yield ('Trail%02d'%(j+1),167 if not j else 48,cue(eye,look,fov,t=8.29+j*.327,
            ev=.197,bloom=.602,flurry=.88,hour=12,moon=(.203,.441,.051)))

if __name__=='__main__':
    write(sys.argv[1],list({'scouts':scouts,'film':film,'album':album}[sys.argv[2]]()))
