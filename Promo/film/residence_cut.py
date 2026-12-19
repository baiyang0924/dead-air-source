"""Conform engine captures to shot lists, master Rec.709 and check deliveries."""
from room_edit import EDL,FPS,SECONDS,NAMES,ROOT,sequence
from room_type import Titles
from pathlib import Path
import os,sys,json,hashlib,shutil,subprocess as sp,re,time
import numpy as np

ART=Path('Runs/graphics240')
AUDIO=Path('Runs/sound240')
EDIT=Path('Runs/edit240')
RELEASE=Path('宣传片')
TAGS=['-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-color_range','tv']
BSF=['-bsf:v','h264_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1:video_full_range_flag=0']
FF=['ffmpeg','-hide_banner','-nostdin','-v','error','-xerror','-y']
VERSION='2.4.0'

def select_profile(film):
    # One process renders one edition, so earlier films retain their original
    # type, graphics, edit lists, poster paths, colour pipelines and credits.
    global ART,AUDIO,EDIT,VERSION,EDL,FPS,SECONDS,NAMES,sequence,Titles
    if film in ('bell','monitor'):
        import bell_edit as edition
        from bell_type import Titles as NewType
        VERSION='2.5.0'
        ART,AUDIO,EDIT=[Path('Runs')/(p+'250') for p in ['graphics','sound','edit']]
        EDL,FPS,SECONDS,NAMES=edition.EDL,edition.FPS,edition.SECONDS,edition.NAMES
        sequence=edition.sequence
        Titles=NewType

def run(*args):
    sp.run(FF+list(map(str,args)),check=True)

def probe(path):
    return json.loads(sp.check_output(['ffprobe','-v','error','-of','json','-show_streams','-show_format',
        '-show_data_hash','sha256',path]).decode('utf8'))

def cube(film):
    """Gentle S curve, neutral whites, different shadow colours for room and radio."""
    n=33
    b,g,r=np.mgrid[0:1:n*1j,0:1:n*1j,0:1:n*1j]
    rgb=np.stack([r,g,b],axis=-1).reshape(-1,3)
    y=rgb@np.array([.2126,.7152,.0722])[:,None]
    home=film in ('home','monitor')
    grey=(1.-y)*y
    sat=1.022 if home else .929
    p=y+(rgb-y)*sat
    p=p+(p*p*(3.-2.*p)-p)*(.145 if home else .205)
    if home:
        p+=grey*np.array([.069,.026,-.026])+(1.-y)**3*np.array([.006,.015,.026])
        p+=y**2*np.array([.006,.001,-.017])
    else:
        p+=grey*np.array([-.103,.009,.074])+(1.-y)**3*np.array([.006,.020,.040])
        p+=y**2.6*np.array([.029,.009,-.039])
        p+=np.clip((rgb[:,0:1]-rgb[:,2:3])*.89,0,1)*np.array([.066,-.007,-.029])
    if film=='bell':
        # Steel shadows with a softer shoulder for the bright core of the cloud.
        p=p*.72+rgb*.28
        p+=np.array([.006,-.004,-.017])*np.clip(3.*(rgb[:,0:1]-rgb[:,2:3]),0.,1.)
        p+=np.array([-.016,-.003,.005])*grey
    if film=='monitor':
        p=.57*p+.43*rgb
        p+=np.array([-.048,-.011,.046])*grey
    with (ART/(film+'.cube')).open('w',encoding='ascii',newline='\n') as f:
        f.write('LUT_3D_SIZE %d\n'%n)
        np.savetxt(f,np.clip(p,0,1),fmt='%.7f')

def stock(film,hud=False):
    return ','.join([
        'zscale=matrixin=709:rangein=limited:matrix=gbr:range=full',
        'format=gbrp16le',f'lut3d=file={ART.as_posix()}/{film}.cube:interp=tetrahedral',
        'zscale=matrixin=gbr:matrix=709:rangein=full:range=limited:dither=ordered',
        'format=yuv444p',('null' if hud else 'vignette=angle=PI/'+('10.6' if film in ('home','monitor') else '8.45')+':dither=0')])

def prepare(film):
    Titles(film).export(ART)
    cube(film)
    (EDIT/film).mkdir(parents=True,exist_ok=True)
    RELEASE.mkdir(exist_ok=True)

def source(film,tag,row):
    i,key,a,n,slow,offset,length=row
    fps=FPS[film]
    if key=='black':
        args=['-f','lavfi','-i','color=c=0x020406:s=3840x2160:r=60']
        chain=[f'trim=end_frame={n}','format=yuv444p']
    else:
        plate=Path('Runs')/tag/(key+'.mp4')
        data=probe(plate)['streams'][0]
        assert data['width']==3840 and data['height']==2160 and data['pix_fmt']=='yuv444p'
        assert data['r_frame_rate']=='60/1' and int(data['nb_frames'])>=a+n
        # Seek to a whole second first. All trims are then integer frame indices.
        seek,extra=divmod(a,60)
        args=['-ss',seek,'-i',plate]
        chain=[f'trim=start_frame={extra}:end_frame={extra+n}']
    if fps*slow==30:chain.append(r'select=not(mod(n\,2))')
    else:assert fps*slow==60
    if key!='black':chain.append(stock(film,(film=='bell' and i in (7,20)) or (film=='echo' and i==7) or (film=='monitor' and i in (6,7))))
    step=60000//fps
    chain+=['settb=1/60000',f'setpts=N*{step}+{offset*step}',
            f'ass={ART.as_posix()}/{film}.ass:fontsdir=Game/Content/Type','setpts=PTS-STARTPTS']
    if not i:chain.append(f'fade=in:n={round(.15*fps)}')
    if i==len(EDL[film])-1:
        count=round(fps*.25)
        chain.append(f'fade=out:s={length-count-1}:n={count}')
    chain+=['setsar=1','zscale=filter=lanczos:matrixin=709:matrix=709:rangein=limited:range=limited','format=yuv420p']
    return [*args,'-vf',','.join(chain),'-fps_mode','cfr','-r',fps,'-frames:v',length,'-an']

def test_video(path,fps,n,preview=False):
    data=probe(path)
    video=data['streams'][0]
    assert video['codec_name']=='h264' and video['pix_fmt']=='yuv420p'
    assert (video['width'],video['height'])==((1280,720) if preview else (3840,2160))
    assert video['r_frame_rate']==video['avg_frame_rate']==f'{fps}/1'
    assert int(video['nb_frames'])==n and abs(float(video['duration'])-n/fps)<.0001,(path,video['nb_frames'],video['duration'])
    assert video['color_space']==video['color_transfer']==video['color_primaries']=='bt709'
    assert video['color_range']=='tv' and video['sample_aspect_ratio']=='1:1'
    return data

def pieces(film,tag,indices=None):
    fps=FPS[film]
    for row in sequence(film):
        i,key,a,n,slow,offset,length=row
        if indices is not None and i not in indices:continue
        target=EDIT/film/f'{i:02}.mp4'
        print('begin',film,i,key,a,n,slow,offset,length,flush=True)
        start=time.time()
        run(*source(film,tag,row),'-c:v','h264_nvenc','-preset','p6','-tune','hq','-rc','vbr',
            '-b:v',0,'-cq',15,'-maxrate','142M' if fps==60 else '110M','-bufsize','256M',
            '-profile:v','high','-pix_fmt','yuv420p','-g',fps,'-bf',2,'-spatial-aq',1,
            '-aq-strength',7,'-video_track_timescale',60000,*TAGS,*BSF,'-movflags','+write_colr',target)
        test_video(target,fps,length)
        print('complete',target,target.stat().st_size,round(time.time()-start,1),'s',flush=True)


def name(film,preview=False):
    return RELEASE/('失频地带-'+NAMES[film]+('-720p预览.mp4' if preview else '-4K.mp4'))

def meta(film):
    production='游戏实机，三机位原速回放，游戏原声。' if film=='replay' else '游戏引擎实录，含 AI 合成配音。'
    return ['-map_metadata',-1,'-metadata','artist=baiyang0924',
        '-metadata',f'title=失频地带 DEAD AIR {VERSION} · {NAMES[film]}',
        '-metadata',f'description=游戏制作 baiyang0924。免费游玩，请勿购买或转售。{production}非官方虚构作品。',
        '-metadata','comment=https://github.com/baiyang0924/dead-air']

def join(film):
    dest=EDIT/film
    fps=FPS[film]
    lines=['ffconcat version 1.0']
    codec=set()
    for i,_,_,_,_,f,n in sequence(film):
        piece=dest/f'{i:02}.mp4'
        data=test_video(piece,fps,n)
        codec.add(data['streams'][0]['extradata_hash'])
        lines+=['file '+piece.name,f'duration {n/fps:.9f}']
    assert len(codec)==1,codec
    script=dest/'play.ffconcat'
    script.write_text('\n'.join(lines)+'\n',encoding='ascii')
    master=AUDIO/(film+'_master.wav')
    run('-f','concat','-safe',1,'-auto_convert',0,'-i',script,'-i',master,
        '-map','0:v','-map','1:a','-c:v','copy','-video_track_timescale',60000,'-c:a','aac',
        '-b:a','320k','-ar',48000,*meta(film),'-movflags','+faststart+write_colr',name(film))
    test_video(name(film),fps,fps*SECONDS[film])
    subtitle='声响' if film=='replay' else '对白'
    shutil.copyfile(ART/(film+'.srt'),RELEASE/f'失频地带-{NAMES[film]}-{subtitle}.srt')
    film_credits()
    print('Master prepared',name(film),name(film).stat().st_size,flush=True)

def film_credits():
    credits=Path('CREDITS.txt').read_text(encoding='utf-8-sig')
    film_only="""06   2.4.0 短片《回寝》《余响》

    游戏制作  baiyang0924    /    免费游玩，请勿购买或转售。
    两支影片均使用游戏画面，含专为短片编排的镜头和 AI 合成中文配音。剧情为虚构演绎。
    《余响》含预设操作、不同对局中的实机跟拍和部分半速回放。
    《回寝》使用游戏中的智慧宿舍场景，未采用实拍画面或原声。
    中文对白使用 Qwen3-TTS 1.7B CustomVoice 的 Serena 与 Uncle_Fu 预设声音。
    配乐为两支短片单独制作，使用合成音色及 Versilian Studios 的 VSCO 2 Community Edition 采样。
    VSCO 2 Community Edition   ·   CC0 1.0   ·   https://github.com/sgossner/VSCO-2-CE
"""
    if VERSION=='2.5.0':
        film_only+="""
07   2.5.0 短片《白昼》《试音》及《三机位回放》

    游戏制作  baiyang0924    /    免费游玩，请勿购买或转售。
    两支短片均从本版 Windows 游戏客户端录制。人物为游戏虚构角色。
    《白昼》含两次独立对局的实机画面、预设操作、引擎剧情、跟拍及部分半速回放。
    《试音》含游戏内的角色、第一人称、装备和室内近景。未使用宿舍原视频与原声。
    《三机位回放》使用同一版本、同一预设操作的分机位录制，每章按模拟帧同步。声音取自主画面的客户端录音，未加配音或配乐。
    配音使用 Qwen3-TTS 1.7B CustomVoice 的 Serena 与 Uncle_Fu 合成预设声音。
    配乐单独制作，使用合成音色和 Versilian Studios 的 VSCO 2 Community Edition 采样。
    VSCO 2 Community Edition   ·   CC0 1.0   ·   https://github.com/sgossner/VSCO-2-CE
"""
    (RELEASE/'CREDITS.txt').write_text(credits.rstrip()+'\n\n'+film_only,encoding='utf-8-sig')

def preview(film):
    down=(r'select=not(mod(n\,2)),' if FPS[film]==60 else '')+'zscale=w=1280:h=720:filter=lanczos:dither=ordered,format=yuv420p'
    run('-i',name(film),'-map','0:v','-map','0:a','-vf',down,'-fps_mode','cfr','-r',30,
        '-c:v','libx264','-preset','slow','-threads',8,'-crf',17.7,'-profile:v','high','-level:v','4.0',
        '-g',60,'-maxrate',('3950k' if film=='bell' else '5400k'),'-bufsize','7200k','-video_track_timescale',60000,*TAGS,
        '-c:a','copy',*meta(film),'-movflags','+faststart+write_colr',name(film,True))
    test_video(name(film,True),30,30*SECONDS[film],True)
    assert name(film,True).stat().st_size<50_000_000
    print('Preview prepared',name(film,True),name(film,True).stat().st_size,flush=True)

def full_check(film,small=False):
    fps=30 if small else FPS[film]
    frames=fps*SECONDS[film]
    path=name(film,small)
    data=test_video(path,fps,frames,small)
    v,a=data['streams']
    assert (a['codec_name'],a['sample_rate'],a['channels'])==('aac','48000',2)
    assert all(abs(float(t['duration'])-SECONDS[film])<.0001 for t in [v,a,data['format']])
    tags=data['format']['tags']
    assert tags['artist']=='baiyang0924' and '免费' in tags['description'] and NAMES[film] in tags['title']
    pts=sp.check_output(['ffprobe','-v','error','-select_streams','v','-show_entries','packet=pts_time','-of','csv=p=0',path])
    times=np.sort(np.array(pts.splitlines(),dtype=np.float64))
    assert len(times)==frames and np.max(abs(times-np.arange(frames)/fps))<.00001
    log=sp.run(['ffmpeg','-hide_banner','-nostdin','-xerror','-i',path,'-vn','-af',
        'loudnorm=I=-15.1:LRA=10:TP=-1.85:print_format=json','-f','null','-'],check=True,stderr=sp.PIPE).stderr
    stats=json.loads(re.findall(rb'\{[^{}]*"input_i"[^{}]+\}',log)[-1])
    assert -16.9<float(stats['input_i'])<-13.7 and float(stats['input_tp'])<-.7,stats
    print(path,'I',stats['input_i'],'LRA',stats['input_lra'],'true peak',stats['input_tp'],flush=True)
    # Full decode with small luma proxies for blank, frozen and off-by-one frames.
    file=EDIT/film/('web' if small else 'delivery')
    video=FF+['-i',path,'-an','-vf','scale=320:180:flags=area,format=gray',
              '-fps_mode','passthrough','-f','rawvideo','-']
    cuts=[];deltas=[];first=older=None;dark=[];anomalies=[];hold=tie=0
    with sp.Popen(video,stdout=sp.PIPE) as dec, file.with_suffix('.y').open('wb') as grey:
        for n in range(frames):
            raw=dec.stdout.read(320*180)
            assert len(raw)==320*180,n
            grey.write(raw)
            pix=np.frombuffer(raw,dtype=np.uint8).astype('i2')
            t=n/fps
            if pix.max()<27 or pix.std()<2.4:
                dark.append(t)
                assert t<.19 or t>SECONDS[film]-.30 or (film=='echo' and 35.4<t<36.2),(n,t)
            if first is not None:
                delta=np.abs(first-pix).mean()
                if delta>18:cuts.append(n)
                hold=hold+1 if delta<.056 else 0
                if t<SECONDS[film]-3.46:tie=max(tie,hold)
                if len(deltas)>0 and min(delta,deltas[-1])>1.:
                    # A transient occlusion can have a big difference to both
                    # adjacent frames while its two neighbours still match.
                    outside=np.abs(older-pix).mean()
                    if min(delta,deltas[-1])>2.*outside+.65:
                        anomalies.append(n-1)
                deltas.append(float(delta))
            older,first=first,pix
        assert not dec.stdout.read(1)
        assert dec.wait()==0
    assert tie<fps*1.25,('Unexpected freeze',tie)
    assert not anomalies,('Check single-frame discontinuities',anomalies)
    expected=[round(f*fps/FPS[film]) for _,_,_,_,_,f,_ in sequence(film)][1:]
    print(path,'cuts',cuts,'planned transitions',expected,flush=True)
    report=dict(frames=frames,frame_rate=fps,stats=stats,cuts=cuts,expected=expected,dim=dark,deltas=deltas,max_hold=tie,discontinuities=anomalies)
    file.with_suffix('.json').write_text(json.dumps(report),'ascii')
    with path.open('rb') as fd:sha=hashlib.file_digest(fd,'sha256').hexdigest()
    print('PASS',path,'frames',frames,'duration',SECONDS[film],'dark',len(dark),'max static',tie,'sha256',sha,flush=True)

if __name__=='__main__':
    os.chdir(ROOT)
    film,tag=sys.argv[1:3]
    select_profile(film)
    assert re.fullmatch('[0-9a-zA-Z_]{1,24}',tag) and film in NAMES
    jobs=sys.argv[3:] or ['cut','join','web','review']
    for job in jobs:
        if job=='cut' or job.startswith('cut='):
            prepare(film)
            pieces(film,tag,None if job=='cut' else list(map(int,job[4:].split(','))))
        elif job=='join':join(film)
        elif job=='web':preview(film)
        elif job=='review':
            for small in [False,True]:full_check(film,small)
        else:raise ValueError('Unknown step '+job)
