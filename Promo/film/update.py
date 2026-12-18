"""Cut the 2.2.0 playtest from the game's 60 Hz BGRA and stereo captures.

Run each take with -FieldRoll using Tools/proof.ps1. Set --take Day or Dark to
encode only that take. A saved cut can be reused after retiring its raw frames.
The footer uses the original game wordmarks and includes the creator's credit.
"""
import argparse, json, subprocess, os, re
from pathlib import Path
import numpy as np

BASE = Path(__file__).resolve().parents[2]
os.chdir(BASE)
p = argparse.ArgumentParser()
p.add_argument('--take',choices=['Day','Dark','finish'],required=True)
p.add_argument('--source',type=Path)
p.add_argument('--width',type=int,choices=[1920,3840],default=3840)
p.add_argument('--folder',default='Update220')
args=p.parse_args()
if not re.fullmatch(r"\w{1,32}",args.folder):p.error('invalid output directory')
out=Path('Runs')/args.folder
out.mkdir(exist_ok=True,parents=True)
W=args.width;H=W*9//16;K=W//1920
SAMPLE_RATE=32000
# Camera cuts only. Frame numbers are [in, out), indexed from zero.
shots=[
 ('Dark',1117,1224,'炮弹尾迹'),
 ('Day',1002,1103,'近身掠过'),
 ('Dark',226,396,'载具来弹预警'),
 ('Day',405,600,'炮手视角'),
 ('Day',617,793,'爆炸与建筑破坏'),
 ('Dark',48,91,'子弹曳光'),
 ('Day',1214,1287,'机枪曳光'),
 ('Day',97,217,'敌我倒地标记'),
 ('Day',802,983,'撞倒树木不掉耐久'),
 ('Dark',1316,1523,'人机驾驶直升机'),
 ('Day',1523,1776,'人机驾驶直升机'),
 ('Day',1782,1920,'全校区九点征服'),
 ('Dark',1560,1776,''),
]
total=sum(b-a for _,a,b,_ in shots)
def run(*args):
    subprocess.run(['ffmpeg','-hide_banner','-nostdin','-loglevel','error','-xerror','-y',*map(str,args)],check=True)
def probe(file):
    return json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-show_format','-of','json',str(file)]))
def clock(seconds):
    cs=round(seconds*100)
    return f"0:{cs//6000:02d}:{cs//100%60:02d}.{cs%100:02d}"
def captions(index,title,duration):
    block=r"""[Script Info]
ScriptType: v4.00+
PlayResX: 1920
PlayResY: 1080
ScaledBorderAndShadow: yes
YCbCr Matrix: TV.709
[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: CN,Shore Heading,46,&H00EFF6F8,&H00FFFFFF,&H600C100F,&H8B050607,0,0,0,0,100,100,0,0,1,0,0,7,0,0,0,1
Style: Tag,Shore Interface,25,&H00C3CFCF,&H00FFFFFF,&H750C100F,&H8B050607,0,0,0,0,100,100,0,0,1,0,0,7,0,0,0,1
Style: Latin,Campus Medium,22,&H00F8DED3,&H00FFFFFF,&H690C100F,&H8B050607,0,0,0,0,100,100,1.2,0,1,0,0,7,0,0,0,1
[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""
    def add(text,style='CN',start=0,layer=1):
        nonlocal block
        block+=f"Dialogue: {layer},{clock(start)},{clock(duration)},{style},,0,0,0,,{text}\n"
    def shape(drawing,x,y,col,alpha='00',fade=50):
        add(r"{\an7\pos("+str(x)+","+str(y)+r")\bord0\shad0\p1\1c&H"+col+r"&\1a&H"+alpha+r"&\fad("+str(fade)+r",50)}"+drawing,'CN',0,0)
    if title:
        shape('m 0 0 l 405 0 405 84 387 102 0 102',41,38,'14150F','32')
        shape('m 0 0 l 4 0 4 102 0 102',41,38,'FFDDD0')
        shape('m 0 0 l 9 0 9 9 0 9',67,59,'2863FF')
        add(r'{\pos(87,50)\fs21\fsp1.4\1c&HF4E6CD&\fad(60,45)}DEAD AIR    /    2.2.0','Latin')
        add(r'{\pos(315,47)\fs26\1c&HBBC6C2&\fad(60,45)}实机测试','Tag')
        add(r'{\pos(64,76)\fs51\1c&HE8F4F9&\fad(70,45)}'+title)
    else:
        add(r'{\an5\pos(960,236)\fsp4.5\fs26\1c&HFFDDD0&\fad(240,260)}ZHONGQIAO    /    2.2.0','Latin',.18)
        shape('m 0 0 l 82 0 82 4 0 4',919,679,'2863FF','00',300)
        add(r'{\an5\pos(960,751)\fs50\fsp1.0\fad(200,250)}游戏制作  baiyang0924',start=.26)
        add(r'{\an5\pos(960,817)\fs41\1c&HFFDDD0&\fad(200,250)}免费游玩　请勿购买或转售','Tag',.34)
        add(r'{\an5\pos(960,888)\fs30\fsp1.5\1c&HE8F4F9&\fad(200,250)}github.com/baiyang0924/dead-air','Latin',.42)
        add(r'{\an5\pos(960,994)\fs29\1c&HCAD3CC&\fad(200,250)}非官方虚构作品　·　实机演示采用预设操作和 AI 队员','Tag',.45)
    path=out/f'{index:02}.ass'
    path.write_text(block,'utf8')
    return 'ass='+path.as_posix()+':fontsdir=Game/Content/Type'
def encode(take):
    raw=args.source or Path('Runs')/('Raw_roll'+take)
    picture=raw/'image.bgra'
    assert picture.stat().st_size==1920*W*H*4
    assert 'failed=0' in (raw/'test.txt').read_text('utf8')
    snd=np.fromfile(raw/'sound.s16',dtype='<i2').reshape(-1,2)
    assert len(snd)==1920*SAMPLE_RATE//60
    for i,(kind,a,b,title) in enumerate(shots):
        if take!=kind:continue
        print(i,kind,title or 'signed end card',b-a,flush=True)
        part=out/f'{i:02}.mp4'
        vf=captions(i,title,(b-a)/60)
        spec=['-f','rawvideo','-video_size',f'{W}x{H}','-pixel_format','bgra','-framerate',60,
              '-skip_initial_bytes',a*W*H*4,'-i',picture]
        base='scale=out_color_matrix=bt709:out_range=tv:in_range=full,setsar=1,format=yuv420p'
        if not title:
            spec+=['-i','Promo/film/title-cn.png','-i','Promo/film/title-en.png']
            vf=(f'[0:v]crop=iw*0.61:ih*0.61,scale={W}:{H}:out_color_matrix=bt709:out_range=tv:in_range=full,'
                f'setsar=1,format=yuv420p,boxblur={16*K}:2,eq=brightness=-0.112:saturation=0.58,'
                'drawbox=c=0x07161c@0.48:t=fill[dim];'
                f'[1:v]scale={996*K}:-2:flags=lanczos,format=rgba[cn];[2:v]scale={593*K}:-2:flags=lanczos,format=rgba[en];'
                f'[dim][cn]overlay=x=(main_w-overlay_w)/2:y={304*K}[log];'
                f'[log][en]overlay=x=(main_w-overlay_w)/2:y={556*K},'
                +vf+f',fade=in:n=12,fade=out:s={b-a-21}:n=21[v]')
            spec+=['-filter_complex',vf,'-map','[v]']
        else:spec+=['-vf',base+','+vf+(',fade=in:n=7' if i==0 else '')]
        run(*spec,'-an','-frames:v',b-a,'-c:v','h264_nvenc','-preset','p6','-tune','hq','-rc','vbr','-b:v','0',
            '-cq',16,'-maxrate','135M' if K==2 else '48M','-bufsize','240M','-profile:v','high',
            '-pix_fmt','yuv420p','-g',60,'-bf',2,'-spatial-aq',1,'-aq-strength',8,
            '-video_track_timescale',60000,'-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',part)
        info=probe(part)['streams'][0]
        if (info['width'],info['height'],int(info['nb_frames']))!=(W,H,b-a):raise RuntimeError(info)
        snd[a*SAMPLE_RATE//60:b*SAMPLE_RATE//60].tofile(out/f'{i:02}.pcm')
def finish():
    listing=['ffconcat version 1.0'];pieces=[]
    for i,(_,a,b,title) in enumerate(shots):
        f=out/f'{i:02}.mp4'
        v=probe(f)['streams'][0]
        assert (v['width'],v['height'],int(v['nb_frames']))==(W,H,b-a)
        listing.extend(['file '+f.name,f'duration {(b-a)/60:.9f}'])
        pcm=np.fromfile(f.with_suffix('.pcm'),dtype='<i2').reshape(-1,2).astype('float32')
        ramp=min(len(pcm)//4,320)
        pcm[:ramp]*=np.linspace(0,1,ramp)[:,None]
        tail=ramp if title else 56000
        pcm[-tail:]*=np.linspace(1,0,tail)[:,None]
        pieces.append(pcm)
    m=out/'shots.ffconcat';m.write_text('\n'.join(listing)+'\n','ascii')
    pcm=np.concatenate(pieces)
    assert abs(len(pcm)-total*SAMPLE_RATE//60)<12
    pcm=np.clip(pcm*(28100/max(1,float(abs(pcm).max()))),-30000,30000)
    pcm.astype('<i2').tofile(out/'stereo.s16')
    target=out/'gameplay.mp4'
    # Keep the stereo image intact. Oversample the true-peak limiter and
    # compensate its look-ahead so the sharp attacks stay on the right frame.
    levels='aresample=192000,volume=7.0dB,alimiter=limit=0.77:attack=6:release=110:level=false:latency=true,aresample=48000'
    run('-auto_convert',0,'-f','concat','-i',m,'-f','s16le','-ar',32000,'-ac',2,'-i',out/'stereo.s16',
        '-map','0:v','-map','1:a','-map_metadata',-1,'-c:v','copy','-video_track_timescale',60000,
        '-af',levels,'-c:a','aac','-b:a','256k','-ar',48000,'-movflags','+faststart',
        '-metadata','artist=baiyang0924','-metadata','title=失频地带 DEAD AIR 2.2.0 · 对局更新实机',
        '-metadata','description=游戏制作 baiyang0924。免费游玩，请勿购买或转售。实机测试采用预设操作与 AI 队员。非官方虚构游戏。',
        '-metadata','comment=https://github.com/baiyang0924/dead-air',target)
    v,a=probe(target)['streams']
    assert int(v['nb_frames'])==total and abs(float(a['duration'])-total/60)<.05
    print(target,target.stat().st_size,total,round(total/60,2),'seconds')
if __name__=='__main__':
    if args.take=='finish':finish()
    else:encode(args.take)
