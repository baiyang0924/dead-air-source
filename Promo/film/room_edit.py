"""One-based UE frame marks, matched dialogue cuts and mastering durations."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
RATE=48000
FPS={'home':60,'echo':30}
SECONDS={'home':60,'echo':48}
NAMES={'home':'回寝','echo':'余响'}
# Take, first UE frame, length at capture rate, speed denominator.
EDL={
'home':[
    ('entry',91,1560,1),('study',91,1590,1),
    ('evening',91,240,1),('evening',421,210,1)],
'echo':[
    ('evening',982,120,1),                    # corridor, open channel
    ('dispatch',91,180,1),('dispatch',271,180,1),
    ('peal',65,150,1),                       # pact, clock face
    ('traffic',162,90,1),('traffic',306,90,1),('traffic',661,90,1),
    ('chime',32,210,1),                      # 15.0 HUD and actual input
    ('chime',245,180,1),('chime',429,120,1),('chime',552,60,1),
    ('eave',589,60,2),('eave',664,60,2),     # 24.5 first roof
    ('peal',500,90,1),                       # 28.5 rear of aircraft
    ('peal',600,120,2),('peal',757,90,1),    # 30.0 tower, engine collision
    ('black',1,30,1),                        # 35.5 loss of carrier
    ('dispatch',601,90,1),('dispatch',691,240,1),
    ('dispatch',931,180,1),('evening',412,210,1)]
}
def sequence(film):
    f=0
    for i,(key,start,n,slow) in enumerate(EDL[film]):
        frames=n*FPS[film]*slow//60
        assert frames*60==n*FPS[film]*slow
        yield i,key,start-1,n,slow,f,frames
        f+=frames
    assert f==SECONDS[film]*FPS[film]
# Start, preset line id, trim in/out, subtitle lifetime, text, gain.
WORDS={
'home':[
(.84,1,0.,1.61,1.83,'妈，我到啦。',0),
(3.13,1,1.655,4.45,3.04,'你总问我，新宿舍长什么样。',0),
(7.31,1,4.46,5.84,1.99,'来，我带你转一圈。',0),
(13.63,2,0.,2.05,2.96,'一开门，左边就是衣柜。',.6),
(17.15,2,2.055,3.41,1.96,'这一格是我的。',.6),
(20.16,2,3.42,4.96,2.31,'右边呢，是洗手间。',.6),
(26.71,3,0.,1.036,1.74,'我们四个人，',0),
(30.36,3,1.04,2.263,1.80,'床在上面，',0),
(33.04,3,2.264,3.98,2.09,'底下是各自的书桌。',0),
(35.24,3,3.985,5.52,1.94,'我挑了靠窗的这张。',0),
(42.37,4,0.,.68,1.04,'你看，',.5),
(43.50,4,.691,3.69,3.01,'洗衣机、烘干机，还有台小冰箱。',.5),
(47.23,4,3.70,5.2,1.90,'对面还能洗漱。',.5),
(50.37,5,0.,2.37,2.81,'好了，她们叫我去吃饭啦。',0),
(53.45,5,2.4,4.64,2.82,'放心吧，我在这儿挺好的。',.4)],
'echo':[
(1.13,12,0.,1.84,2.22,'北辰，能听见吗？',0),
(3.79,13,0.,.48,1.05,'能。',.7),
(5.17,14,0.,1.60,1.85,'要是又断了呢？',0),
(7.15,15,0.,1.12,1.29,'老规矩。',0),
(8.76,16,0.,1.04,1.43,'敲两下。',.3),
(18.95,17,0.,1.28,2.16,'空中支援已进场。',1.7),
(35.92,18,0.,.88,1.18,'北辰？',0),
(37.27,19,0.,1.20,1.45,'北辰，回话！',.2),
(41.70,20,0.,.96,1.75,'收到。',-.4)]
}
TAPS=(37.5+(770-691)/60,37.5+(794-691)/60)
if __name__=='__main__':
    for film in EDL:
        print(film,[(k,round(f/FPS[film],2)) for _,k,_,_,_,f,_ in sequence(film)])
