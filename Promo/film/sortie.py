"""DEAD AIR 2.3 — 抬头. 48 seconds at 60 Hz. Never modifies a gameplay frame
before the editorial pass. Takes are independently encoded on exact cuts.
"""
import argparse, json, os, re, subprocess, sys
from pathlib import Path
BASE=Path(__file__).resolve().parents[2]
os.chdir(BASE)
sys.path.insert(0,str(Path(__file__).resolve().parent/'site'))
import numpy as np
import soundfile as sf
from scipy import signal as dsp

lengths={'traffic':1569,'flightdeck':1523,'sortie':1869,'lookout':879}
ap=argparse.ArgumentParser()
ap.add_argument('--folder',required=True)
ap.add_argument('--width',type=int,choices=[1920,3840],default=3840)
ap.add_argument('--source',type=Path)
ap.add_argument('--take',required=True,choices=[*lengths,'finish','charts'])
args=ap.parse_args()
if not re.fullmatch(r'[a-zA-Z0-9_]{1,23}',args.folder):ap.error('invalid recording tag')
out=Path('Runs')/args.folder
out.mkdir(parents=True,exist_ok=True)
W=args.width;H=W*9//16;K=W//1920
V=Path('Promo/voice');M=Path('Promo/music/masters')
FPS=60;RATE=48000
# Frame indices are zero based. Duration may never exceed the original take.
# 0=observer, 1=player, 2=final title. No time warping or generated in-betweens.
shots=[
 # 0–8  Call sign
 ('traffic',281,120,0,''),
 ('traffic',114,120,0,''),
 ('traffic',760,150,0,''),
 ('traffic',662,90,0,''),
 # 8–12  Fighter
 ('flightdeck',137,102,1,'歼击机  /  垂直起飞'),
 ('flightdeck',310,69,1,'歼击机  /  掠过校区'),
 ('flightdeck',403,69,1,'歼击机  /  座舱视角'),
 # 12–16  Three rotorcraft
 ('flightdeck',508,60,1,'歼击机  /  火箭弹'),
 ('flightdeck',1306,60,0,'通用直升机'),
 ('flightdeck',1036,60,0,'侦察直升机'),
 ('flightdeck',766,60,0,'武装直升机'),
 # 16–20  Engineer
 ('sortie',371,69,1,'工程兵  /  取出火箭筒'),
 ('sortie',468,87,1,'瞄准  /  发射'),
 ('sortie',566,84,1,'装填火箭弹'),
 # 20–24  Assault
 ('sortie',45,156,1,'突击兵  /  投出炸药'),
 ('sortie',260,84,1,'再次点击  /  遥控起爆'),
 # 24–28  Player call-in
 ('lookout',52,183,1,'空中支援  /  标记航线'),
 ('lookout',235,57,1,'按住 V  /  抬头观察'),
 # 28–32  Arrival
 ('sortie',939,132,0,'飞翼轰炸机'),
 ('lookout',413,108,1,'地面视角'),
 # 32–36  Paired release and descent
 ('sortie',1167,155,0,'连续投放  /  14 对弹体'),
 ('lookout',565,85,1,'地面视角'),
 # 36–40  Rolling impacts and air combat
 ('sortie',1329,120,0,'沿航线连续爆炸'),
 ('traffic',916,120,0,'空中交锋  /  AI 驾驶'),
 # 40–44  Coda
 ('lookout',673,168,1,''),
 ('sortie',1587,72,0,''),
 # 44–48
 ('lookout',368,240,2,'')]
begins=np.cumsum([0]+[cut[2] for cut in shots]).tolist()
assert begins[-1]==2880 and all(s+n<=lengths[k] for k,s,n,_,_ in shots)
# Voice start, caption out, copy, radio/direct.
script=[
 (.22,1.93,'北辰，听得见吗？',True),
 (2.25,3.55,'收到。',False),
 (4.21,5.81,'你们到哪儿了？',True),
 (6.62,7.94,'抬头。',False),
 (26.26,27.74,'航线确认。',True),
 (28.18,29.83,'我们接手。',False),
 (40.10,42.18,'北辰，这次别失联了。',True),
 (42.40,43.96,'我一直都在。',False)]
def run(*parts):
    subprocess.run(['ffmpeg','-nostdin','-hide_banner','-v','error','-xerror','-y',*map(str,parts)],check=True)
def probe(p):
    return json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-show_format','-of','json',str(p)]))
def clock(t):
    a=round(t*100)
    return f'0:{a//6000}:{a//100%60:02}.{a%100:02}'
def ass(i):
    _,_,length,kind,tag=shots[i]
    dur=length/FPS
    start=begins[i]/FPS
    text=r"""[Script Info]
ScriptType: v4.00+
PlayResX: 1920
PlayResY: 1080
ScaledBorderAndShadow: yes
YCbCr Matrix: TV.709
[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Body,Shore Heading,46,&H00F6F9FA,&H00FFFFFF,&H630B0C0D,&H78060709,0,0,0,0,100,100,0,0,1,0,0,7,0,0,0,1
Style: Info,Shore Interface,28,&H00F6F9FA,&H00FFFFFF,&H450B0C0D,&H8908090C,0,0,0,0,100,100,0,0,1,0,0,7,0,0,0,1
Style: En,Campus Medium,24,&H00F1EDD4,&H00FFFFFF,&H690C100F,&H8B050607,0,0,0,0,100,100,1.6,0,1,0,0,7,0,0,0,1
[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""
    def cue(line,style='Body',a=0,b=dur,z=2):
        nonlocal text
        text+=f'Dialogue: {z},{clock(a)},{clock(b)},{style},,0,0,0,,{line}\n'
    def shape(x,y,w,h,color,alpha='00',fade=40):
        cue(r'{\pos('+str(x)+','+str(y)+r')\an7\p1\bord0\shad0\1c&H'+color+r'&\1a&H'+alpha+r'&\fad('+str(fade)+',35)}m 0 0 l '+f'{w} 0 {w} {h} 0 {h}',z=0)
    if kind==2:
        shape(917,677,86,4,'305DFF',fade=260)
        cue(r'{\an5\pos(960,214)\fs31\fsp5\1c&HFFDFC1&\fad(250,240)}ZHONGQIAO    /    2.3.0','En',.11)
        cue(r'{\an5\pos(960,747)\fs47\fsp1\fad(240,240)}游戏制作  baiyang0924',a=.20)
        cue(r'{\an5\pos(960,810)\fs39\1c&HFFDFC1&\fad(240,240)}免费游玩　请勿购买或转售','Info',.27)
        cue(r'{\an5\pos(960,876)\fs32\fsp1.2\1c&HF1EFF0&\fad(240,240)}github.com/baiyang0924/dead-air','En',.36)
        cue(r'{\an5\pos(960,982)\fs27\1c&HE0D6D2&\fad(240,240)}非官方虚构游戏　·　预设操作与 AI 队员　·　含 AI 合成配音','Info',.42)
    else:
        top='实机操作' if kind==1 else '引擎镜头'
        tone='F7E4A8' if kind==1 else '4778FF'
        h=94 if tag else 43
        w=max(342,46+sum(31 if ord(c)>127 else 12 for c in tag))
        shape(57,52,w,h,'130F0B','40')
        shape(57,52,4,h,tone)
        cue(r'{\pos(80,61)\fs24\fsp2.7\fad(35,29)}DEAD AIR  /  2.3','En')
        cue(r'{\pos(284,58)\fs26\1c&H'+tone+r'&\fad(35,30)}'+top,'Info')
        if tag:cue(r'{\pos(78,92)\fs40\fad(60,39)}'+tag)
        for a,b,line,radio in script:
            if a>=start+dur or b<=start:continue
            t0=max(0,a-start-.04);t1=min(b-start,dur)
            fade_in=66 if a>=start else 0
            fade_out=75 if b<=start+dur else 0
            style=r'{\an5\pos(960,920)\fs51\bord2.3\blur.72\shad2.9\fad('+str(fade_in)+','+str(fade_out)+')}'
            cue(style+line,'Body',t0,t1,4)
    path=out/f'{i:02}.ass'
    path.write_text(text,'utf8')
    return 'ass='+path.as_posix()+':fontsdir=Game/Content/Type'


def check(part,frames):
    stream=probe(part)['streams'][0]
    if (stream['width'],stream['height'],stream['r_frame_rate'],int(stream['nb_frames']))!=(W,H,'60/1',frames):
        raise RuntimeError((part,stream))
    if any(stream.get(key)!='bt709' for key in ('color_space','color_primaries','color_transfer')):
        raise RuntimeError('incomplete BT.709 signalling')
def encode(kind,raw):
    picture=raw/'image.bgra'
    count=lengths[kind]
    test=(raw/'test.txt').read_text('utf8')
    if 'failed=0' not in test or not (raw/'finished.txt').is_file():raise RuntimeError('recording checks did not pass')
    if picture.stat().st_size!=count*W*H*4:raise RuntimeError((count,picture.stat().st_size/(W*H*4)))
    if kind=='traffic':
        # Preserve the original game frame for the landscape cover before
        # the subtitles, colour conversion and H.264 compression.
        still=out/'overflight.png'
        run('-f','rawvideo','-video_size',f'{W}x{H}','-pixel_format','bgra','-framerate',FPS,
            '-skip_initial_bytes',724*W*H*4,'-i',picture,'-frames:v',1,
            '-pix_fmt','rgb24','-compression_level',4,'-update',1,still)
        info=probe(still)['streams'][0]
        assert (info['width'],info['height'])==(W,H)
    snd=np.fromfile(raw/'sound.s16',dtype='<i2').reshape(-1,2)
    if len(snd)!=count*32000//FPS:raise RuntimeError('incorrect PCM duration')
    snd=dsp.resample_poly(snd.astype(np.float32)/32768.,3,2,axis=0)
    for i,(k,a,n,mode,tag) in enumerate(shots):
        if k!=kind:continue
        path=out/f'{i:02}.mp4'
        print('cut',i,k,a,n,tag,flush=True)
        source=['-f','rawvideo','-video_size',f'{W}x{H}','-pixel_format','bgra','-framerate',FPS,
            '-skip_initial_bytes',a*W*H*4,'-i',picture]
        base='scale=out_color_matrix=bt709:out_range=tv:in_range=full,setsar=1,format=yuv420p'
        titles=ass(i)
        if mode==2:
            source+=['-i','Promo/film/title-cn.png','-i','Promo/film/title-en.png']
            nodes=(f'[0:v]crop=iw*0.58:ih*0.58,scale={W}:{H}:out_color_matrix=bt709:out_range=tv:in_range=full,'
                   f'setsar=1,format=yuv420p,boxblur={22*K}:2,eq=brightness=-0.137:saturation=0.53,'
                   'drawbox=c=0x06131b@0.62:t=fill[dim];'
                   f'[1:v]scale={966*K}:-2:flags=lanczos,format=rgba[cn];[2:v]scale={592*K}:-2:flags=lanczos,format=rgba[en];'
                   f'[dim][cn]overlay=x=(main_w-overlay_w)/2:y={298*K}[logo];'
                   f'[logo][en]overlay=x=(main_w-overlay_w)/2:y={548*K},'
                   +titles+f',fade=in:n=9,fade=out:s={n-20}:n=20[v]')
            source+=['-filter_complex',nodes,'-map','[v]']
        else:
            source+=['-vf',base+','+titles+(',fade=in:n=7' if not i else '')]
        run(*source,'-an','-frames:v',n,'-c:v','h264_nvenc','-preset','p6','-tune','hq','-rc','vbr',
            '-b:v','0','-cq',15,'-maxrate','148M' if K==2 else '53M','-bufsize','256M',
            '-profile:v','high','-pix_fmt','yuv420p','-g',60,'-bf',2,'-spatial-aq',1,'-aq-strength',7,
            '-video_track_timescale',60000,'-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',
            '-bsf:v','h264_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1:video_full_range_flag=0',
            '-movflags','+write_colr',path)
        check(path,n)
        run('-i',path,'-f','null','-')
        chunk=snd[a*800:(a+n)*800]
        if len(chunk)!=n*800 or not np.isfinite(chunk).all():raise RuntimeError('invalid audio')
        sf.write(path.with_suffix('.wav'),chunk,RATE,subtype='FLOAT')
def render_voice(i):
    # The line stems are selected locally and independent of the speech model.
    if i==2:samples,s=sf.read(V/'dry'/'02.wav',stop=39360,dtype='float32')
    elif i==9:samples,s=sf.read(V/'title'/'dry'/'11.wav',dtype='float32')
    else:samples,s=sf.read(V/'sortie'/f'{i:02}.wav',dtype='float32')
    if s!=RATE or samples.ndim!=1:raise ValueError((s,samples.shape))
    return samples
def fade(x,head=.009,tail=.018):
    for leading,length in [(True,head),(False,tail)]:
        n=min(len(x)//2,int(RATE*length))
        if n<2:continue
        ramp=np.linspace(0,1,n,dtype=np.float32)
        if x.ndim>1:ramp=ramp[:,None]
        if leading:x[:n]*=ramp
        else:x[-n:]*=ramp[::-1]
    return x
def filt(x,lo,hi):
    return dsp.sosfilt(dsp.butter(3,(lo,hi),fs=RATE,btype='bandpass',output='sos'),x,axis=0)
def rms(x):
    return np.sqrt(np.mean(x*x)+1e-12)
def db(x):return 10**(x/20.)
def dbfs(x):return 20*np.log10(np.maximum(x,1.e-10))
def volume(x,target,maxgain):
    return x*min(db(target)/rms(x),db(maxgain))
def mix():
    count=begins[-1]*800
    t=np.arange(count)/RATE
    mus,s=sf.read(M/'DEAD_AIR_Full.wav',dtype='float32')
    assert s==RATE and len(mus)==72*s
    score=fade(mus[20*s:68*s],.2,1.24)
    dialog=np.zeros_like(score)
    effects=np.zeros_like(score)
    ducks=np.zeros(len(score))
    rng=np.random.default_rng(230)
    for i,cut in enumerate(shots):
        _,_,frames,mode,_=cut
        x,s=sf.read(out/f'{i:02}.wav',dtype='float32')
        assert x.shape==(800*frames,2) and s==RATE
        if mode==2:continue
        # Keep the actual sound of each camera, including panning and distance.
        y=volume(x,-23.5 if mode else -22.3,17.)
        i0=begins[i]*800
        effects[i0:i0+len(x)]=fade(y,.016,.025)
        print(i,'camera rms',round(dbfs(rms(x)),1),round(dbfs(rms(y)),1))
    for i,(at,end,line,radio) in enumerate([*script,(44.74,47.43,'失频地带',False)],1):
        x=render_voice(i)
        b=round(at*RATE)
        x=filt(x,90 if i!=9 else 65,14500)
        x=np.tanh(volume(x,-15.6,22.)*1.44)
        if i!=9:
            air=filt(x,330,3590)
            air=filt(np.tanh(air*2.08),240,4900)
            air+=rng.normal(0,.004,len(x))
            air=volume(air,-14,12.)
            k=.59 if radio else .24
            x=x*(1.-k)+air*k
        x=fade(volume(x,-16.6 if i!=9 else -15.9,15.),.009,.037)
        if b+len(x)>int((end+.02)*RATE):raise ValueError(('line too long',line,len(x)/RATE))
        pan=-.043 if radio else .033
        dialog[b:b+len(x)]+=x[:,None]*np.sqrt([1.-pan,1.+pan])
        for lag,gain in [(.054,.12),(.092,.055),(.153,.031)]:
            k=b+round(lag*s)
            dialog[k:k+len(x)]+=x[:,None]*gain*np.array([1,.6] if lag==.054 else [.48,1.])
        a=b/RATE;e=a+len(x)/RATE
        ducks=np.maximum(ducks,np.interp(t,[a-.13,a,e,e+.28],[0,1,1,0]))
        print(i,line,round(a,3),round(e,3))
    for file,at in [('12',.02),('13',39.94)]:
        y,s=sf.read(V/'fx'/(file+'.wav'),dtype='float32')
        if y.ndim==1:y=y[:,None]
        b=int(at*RATE)
        effects[b:b+len(y)]+=fade(y)*.56
    score*=np.interp(t,[0,8,16,24,32,40,43.9,44,48],[.98,.84,.72,.84,.78,.7,.93,.87,.66])[:,None]
    score*=db((-5.8*ducks)[:,None])
    effects*=db((-5.*ducks)[:,None])
    effects*=np.interp(t,[0,7.9,8,27.7,28,39.95,40.3,43.6,44.],[.92,.98,1.21,1.21,1.17,1.16,.53,.38,0])[:,None]
    track=score+effects+dialog
    assert np.isfinite(track).all()
    for k,x in [('music',score),('live',effects),('voice',dialog),('mix',track)]:
        print(k,'rms',round(dbfs(rms(x)),2),'peak',round(dbfs(np.max(abs(x))),2))
        sf.write(out/(k+'.wav'),x,RATE,subtype='FLOAT')
def finish():
    seq=['ffconcat version 1.0']
    for i,(_,_,n,_,_) in enumerate(shots):
        clip=out/f'{i:02}.mp4'
        check(clip,n)
        seq.extend(['file '+clip.name,f'duration {n/FPS:.9f}'])
    path=out/'play.ffconcat'
    path.write_text('\n'.join(seq)+'\n','ascii')
    mix()
    target=out/'gameplay.mp4'
    levels='aresample=192000,volume=0.90dB,alimiter=limit=0.774:attack=5:release=96:level=false:latency=true,aresample=48000'
    run('-auto_convert',0,'-f','concat','-i',path,'-i',out/'mix.wav',
        '-map','0:v','-map','1:a','-map_metadata',-1,'-c:v','copy','-video_track_timescale',60000,
        '-af',levels,'-c:a','aac','-b:a','288k','-ar',RATE,'-movflags','+faststart',
        '-metadata','artist=baiyang0924','-metadata','title=失频地带 DEAD AIR 2.3.0 · 抬头',
        '-metadata','description=游戏制作 baiyang0924。免费游玩，请勿购买或转售。引擎镜头与实机操作，含 AI 合成配音。非官方虚构游戏。',
        '-metadata','comment=https://github.com/baiyang0924/dead-air',target)
    check(target,begins[-1])
    v,a=probe(target)['streams']
    assert abs(float(a['duration'])-begins[-1]/FPS)<.004
    print(target,target.stat().st_size,begins[-1],begins[-1]/FPS,'seconds')
if __name__=='__main__':
    if args.take=='finish':finish()
    elif args.take=='charts':
        for i,shot in enumerate(shots):print(i,begins[i]/60,shot,ass(i))
    else:encode(args.take,args.source)
