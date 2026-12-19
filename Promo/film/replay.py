"""DEAD AIR / A three-angle, normal-speed comparison from six game captures.
Keep the original tick order, and use only the primary camera's audio.
"""
from pathlib import Path
import os,re,sys,time
import numpy as np
from room_type import clock,INK,MILK,CLOUD,COOL,ORANGE,GOLD
from bell_type import Titles
from room_mix import finish_master
import soundfile as sf
from bell_edit import ROOT
import residence_cut as edit

KEY='replay'
TITLE='三机位回放'
FPS=60
# Chapter name, three captures, one-based first frame, number of frames.
ROWS=[('钟楼',('peal','chime','eave'),452,840),
      ('白昼',('daybreak','ash','fallout'),331,1320)]
LENGTH=sum(x[-1] for x in ROWS)//FPS
CUES=[
    (.13,2.97,'［引擎声接近，弹体连续下落］'),
    (3.35,6.41,'［爆响接连传来］'),
    (6.55,9.64,'［楼体坍塌，碎块落地］'),
    (14.15,17.62,'［空中传来逐渐增强的啸声］'),
    (17.70,21.47,'［巨响，持续的低沉轰鸣］'),
    (21.67,25.5,'［多处建筑接连倒塌］'),
    (29.24,34.73,'［余响渐弱］')]

def timeline(_):
    offset=0
    for i,(_,takes,first,n) in enumerate(ROWS):
        yield i,takes[0],first-1,n,1,offset,n
        offset+=n
    assert offset==LENGTH*FPS

def setup():
    edit.select_profile('bell')
    edit.FPS={KEY:FPS}
    edit.SECONDS={KEY:LENGTH}
    edit.NAMES={KEY:TITLE}
    edit.sequence=timeline
    edit.ART.mkdir(exist_ok=True,parents=True)
    edit.AUDIO.mkdir(exist_ok=True,parents=True)
    (edit.EDIT/KEY).mkdir(exist_ok=True,parents=True)
    edit.RELEASE.mkdir(exist_ok=True)
    if not (edit.ART/'bell.cube').exists():edit.cube('bell')

def check_source(folder):
    for i,(_,names,start,n) in enumerate(ROWS):
        for name in names:
            v=edit.probe(folder/(name+'.mp4'))['streams'][0]
            assert (v['width'],v['height'],v['pix_fmt'],v['avg_frame_rate'])==(3840,2160,'yuv444p','60/1')
            assert int(v['nb_frames'])>=start-1+n
            a=sf.info(folder/(name+'.wav'))
            assert (a.channels,a.samplerate,a.frames)==(2,48000,int(v['nb_frames'])*800)

def titles(folder):
    c=Titles('bell')
    interval=(0,LENGTH+.5)
    c.logo(interval,'title-cn',43,29,178,fade=(0,0))
    c.shape(interval,253,29,2,47,'35444D',1.,fade=(0,0))
    c.text(interval,285,52,40,TITLE,align=4,tracking=2.,fade=(0,0))
    c.text(interval,1875,51,30,'游戏实机    /    预设操作    /    原速','Text',6,CLOUD,.7,(0,0))
    c.text(interval,44,1025,28,'游戏制作    baiyang0924','Text',4,MILK,1.,(0,0))
    c.text(interval,435,1025,26,'免费游玩   ·   非官方虚构游戏','Text',4,CLOUD,.6,(0,0))
    c.text(interval,1875,1025,26,'F7 进入    Tab 切机位','Body',6,MILK,.9,(0,0))
    # Each rail is an envelope of the game recording actually heard.
    samples=[]
    for i,source,a,n,_,offset,_ in timeline(KEY):
        start=offset/FPS;end=(offset+n)/FPS
        t=start,end
        chapter=ROWS[i][0]
        tint=ORANGE if not i else COOL
        c.shape(t,817,34,8,36,tint,fade=(0,0))
        c.text(t,854,51,32,'0'+str(i+1),'EN',4,tint,1.,(0,0))
        c.text(t,939,52,46,chapter,'Body',4,MILK,4.,(0,0))
        for idx,(x,y) in enumerate([(35,143),(1235,143),(1235,583)]):
            c.shape(t,x,y,82,48,'060C11',.78,fade=(0,0))
            c.shape(t,x,y,4,48,tint,fade=(0,0))
            c.text(t,x+43,y+24,26,chr(65+idx),'EN',5,MILK,0.,(0,0))
        raw,rate=sf.read(folder/(source+'.wav'),start=a*800,frames=n*800,dtype='float32')
        assert raw.shape==(n*800,2) and rate==48000
        raw[:2400]*=np.linspace(0,1,2400)[:,None]
        tail=7200 if i==0 else 23400
        raw[-tail:]*=np.linspace(1,0,tail)[:,None]
        samples.append(raw)
        part=np.array_split(raw,112)
        energy=np.array([np.mean(chunk**2)**.25 for chunk in part])
        energy/=max(1.e-5,energy.max())
        for k,y in enumerate(energy):
            top=round(2.+23.*y)
            x=873+k*6
            c.shape(t,x,1025-top,3,top*2,'35444D',fade=(0,0))
            c.shape((start+(end-start)*k/len(part),end),x,1025-top,3,top*2,tint,fade=(0,0),z=3)
        # Position the counter at tenth-second boundaries. The video itself
        # includes every source frame, including both halves of each tenth.
        for tenth in range(n//6):
            a0=start+tenth/10.
            c.text((a0,a0+.1),1256,53,30,'%02d.%01d s'%divmod(tenth,10),'EN',6,tint,.6,(0,0))
    c.save_ass(edit.ART/'replay.ass')
    sf.write(edit.AUDIO/'replay_full.wav',np.concatenate(samples),48000,subtype='PCM_24')
    finish_master(edit.AUDIO,KEY,LENGTH*48000)
    srt='\n\n'.join(f'{i}\n{clock(a,True)} --> {clock(b,True)}\n{s}' for i,(a,b,s) in enumerate(CUES,1))
    (edit.ART/'replay.srt').write_text(srt+'\n','utf-8-sig')

def graph(folder,i,frame=None):
    _,names,first,n=ROWS[i]
    args=['-filter_complex_threads',9]
    chains=[]
    base=sum(x[-1] for x in ROWS[:i])
    now=0 if frame is None else frame-first
    assert 0<=now<n
    seek,extra=divmod(first-1+now,60)
    count=n if frame is None else 1
    for j,k in enumerate(names):
        # Three separately captured views. Trim in frame units before
        # stacking, without interpolation or a second camera-time remap.
        args+=['-threads',4,'-ss',seek,'-i',folder/(k+'.mp4')]
        width,height=(2400,1744) if j==0 else (1424,864)
        chains.append(f'[{j}:v]trim=start_frame={extra}:end_frame={extra+count},settb=1/60000,setpts=N*1000,'
            f'zscale=w={3100 if j==0 else 1536}:h={height}:filter=lanczos,'
            f'crop={width}:{height},setsar=1[v{j}]')
    chain=['[v0][v1][v2]xstack=inputs=3:layout=0_0|2416_0|2416_880:fill=0x091117:shortest=1',
           edit.stock('bell',True),'pad=3840:2160:0:208:0x081117','setsar=1',
           'settb=1/60000',f'setpts=N*1000+{(base+now)*1000}',
           f'ass={edit.ART.as_posix()}/replay.ass:fontsdir=Game/Content/Type','setpts=PTS-STARTPTS']
    if frame is None:
        if i==0:chain+=['fade=in:n=6']
        else:chain+=[f'fade=out:s={count-14}:n=13']
        chain+=['zscale=matrixin=709:matrix=709:rangein=limited:range=limited:filter=lanczos','format=yuv420p']
    else:chain+=['zscale=matrixin=709:rangein=limited:matrix=gbr:range=full','format=gbrp','format=rgb24']
    chains.append(','.join(chain)+'[finish]')
    return [*args,'-filter_complex',';'.join(chains),'-map','[finish]','-an','-frames:v',count]

def frame(folder,chapter,f,path):
    edit.run(*graph(folder,chapter,f),'-update',1,path)
    v=edit.probe(path)['streams'][0]
    assert (v['width'],v['height'],v['pix_fmt'])==(3840,2160,'rgb24')
    print('Replay still',chapter+1,f,path,flush=True)

def encode(folder):
    for i,_,_,n,*_ in timeline(KEY):
        dest=edit.EDIT/KEY/f'{i:02}.mp4'
        t=time.time()
        print('Rendering',dest,flush=True)
        edit.run(*graph(folder,i),'-fps_mode','cfr','-r',60,'-c:v','h264_nvenc','-preset','p6','-tune','hq',
            '-rc','vbr','-b:v',0,'-cq',15,'-maxrate','142M','-bufsize','256M',
            '-profile:v','high','-pix_fmt','yuv420p','-g',60,'-bf',2,'-spatial-aq',1,
            '-aq-strength',7,'-video_track_timescale',60000,*edit.TAGS,*edit.BSF,'-movflags','+write_colr',dest)
        edit.test_video(dest,FPS,n)
        print('Rendered',dest,n,'frames',round(time.time()-t,1),'s',flush=True)

if __name__=='__main__':
    os.chdir(ROOT)
    tag=sys.argv[1]
    assert re.fullmatch('[a-zA-Z0-9_]{1,24}',tag)
    src=Path('Runs')/tag
    setup()
    check_source(src)
    for mode in sys.argv[2:] or ['prepare','encode','cover','join','web','review']:
        if mode=='prepare':titles(src)
        elif mode=='stills':
            for i,f in [(0,530),(0,748),(0,981),(1,612),(1,814),(1,1120)]:
                frame(src,i,f,edit.EDIT/KEY/f'p{i}_{f:04}.png')
        elif mode=='cover':frame(src,1,814,edit.RELEASE/f'失频地带-{TITLE}-横屏封面.png')
        elif mode=='encode':encode(src)
        elif mode=='join':edit.join(KEY)
        elif mode=='web':edit.preview(KEY)
        elif mode=='review':
            for small in [False,True]:edit.full_check(KEY,small)
        else:raise ValueError(mode)
