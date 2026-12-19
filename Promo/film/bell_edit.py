"""DEAD AIR 2.5. Each shot uses a one-based frame from a 60 Hz client.
A stride of two means half-speed conform at 30 Hz without interpolated frames.
"""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
RATE=48000
FPS={'bell':30,'monitor':60}
SECONDS={'bell':86,'monitor':50}
NAMES={'bell':'白昼','monitor':'试音'}
EDL={
'bell':[
    ('peal',687,42,1),
    ('ash',1044,36,1),
    ('portrait',382,42,1),
    ('dispatch',91,180,1),
    ('dispatch',271,150,1),
    ('peal',48,174,1),
    ('portrait',734,138,1),
    ('chime',32,210,1),
    ('chime',245,180,1),
    ('chime',428,120,1),
    ('peal',499,90,1),
    ('chime',553,60,1),
    ('eave',555,58,2),
    ('peal',596,72,2),
    ('peal',668,90,2),
    ('peal',758,76,1),
    ('chime',835,144,1),
    ('peal',979,174,1),
    ('peal',1153,188,1),
    ('dispatch',721,120,1),
    ('daybreak',36,210,1),
    ('daybreak',255,78,1),
    ('daybreak',344,114,1),
    ('fallout',466,84,1),
    ('fallout',550,66,2),
    ('ash',622,117,2),
    ('fallout',670,66,1),
    ('fallout',737,73,2),
    ('ash',827,84,2),
    ('ash',911,90,1),
    ('daybreak',874,144,1),
    ('daybreak',1022,258,1),
    ('ash',1268,166,1),
    ('ash',1532,174,1),
    ('daybreak',1673,144,1),
    ('dispatch',934,174,1),
    ('evening',413,214,1),
],
'monitor':[
    ('stilllife',298,147,1),
    ('dispatch',99,171,1),
    ('portrait',710,187,1),
    ('portrait',101,151,1),
    ('portrait',316,156,1),
    ('portrait',519,160,1),
    ('steady',312,145,1),
    ('steady',684,214,1),
    ('portrait',913,191,1),
    ('stilllife',842,133,1),
    ('study',134,197,1),
    ('study',382,172,1),
    ('study',587,138,1),
    ('stilllife',463,154,1),
    ('stilllife',97,157,1),
    ('stilllife',649,148,1),
    ('study',1511,160,1),
    ('evening',110,219,1),
],
}
def sequence(film):
    f=0
    for i,(key,start,n,slow) in enumerate(EDL[film]):
        frames=n*FPS[film]*slow//60
        assert frames*60==n*FPS[film]*slow
        yield i,key,start-1,n,slow,f,frames
        f+=frames
    assert f==SECONDS[film]*FPS[film]

# Anchor, dialogue number, intended subtitle duration, text, voice trim in dB.
REMOTE={1,3,5,7,8,9,11,13,15}
CUES={
'bell':[
    (2.18,1,2.63,'北辰，帮我录个声音。',0.),
    (5.45,2,1.47,'什么声音？',.5),
    (7.20,3,3.14,'每天早上，叫醒我们的那个。',0.),
    (10.81,4,1.16,'听。',.7),
    (36.68,5,1.10,'北辰？',.8),
    (38.25,6,1.76,'钟停了。',0.),
    (41.11,7,1.43,'等一下。',.4),
    (47.21,8,2.12,'天怎么又亮了？',1.45),
    (75.75,9,2.07,'你录下来了吗？',0.),
    (79.63,10,2.32,'嗯。你听。',.2)],
'monitor':[
    (2.73,11,1.56,'现在呢？',0.),
    (5.69,12,2.15,'听得很清楚。',0.),
    (27.91,13,2.47,'连这个，也听得见？',.1),
    (39.33,14,2.34,'你又在敲空格。',0.),
    (44.26,15,1.54,'答对了。',0.)]
}
if __name__=='__main__':
    for name in NAMES:
        print(name,[(k,round(f/FPS[name],2)) for _,k,_,_,_,f,_ in sequence(name)])
