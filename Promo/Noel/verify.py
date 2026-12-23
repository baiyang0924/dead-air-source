"""Check stream identity, full frame cadence, transitions, codecs, loudness and both crops."""
from finish import *
import json,hashlib
from PIL import Image

def stream(path):
    data=sp.check_output(['ffprobe','-v','error','-show_format','-show_streams','-of','json',str(path)])
    return json.loads(data)

def sound(path):
    p=sp.run(['ffmpeg','-v','info','-nostats','-xerror','-i',str(path),'-map','0:a:0','-af',
              'loudnorm=I=-15:TP=-1.5:LRA=11:print_format=json','-f','null','-'],stdout=sp.DEVNULL,stderr=sp.PIPE,check=True)
    data,_=json.JSONDecoder().raw_decode('{'+p.stderr.decode('utf8',errors='replace').rsplit('{',1)[-1])
    return [float(data[k]) for k in ('input_i','input_tp','input_lra')]

def inspection(path,k):
    from winter import A,B,C
    from frost import D
    edits=np.rint(np.cumsum([length for fn,length in dict(A=A,B=B,C=C,D=D)[k]])[:-1]*FPS).astype(int)
    p=sp.Popen(['ffmpeg','-v','error','-xerror','-threads','6','-i',str(path),'-an','-vf','scale=90:160:flags=area',
                '-f','rawvideo','-pix_fmt','rgb24','-'],stdout=sp.PIPE)
    diff=[];luma=[];n=0
    while b:=p.stdout.read(90*160*3):
        frame=np.frombuffer(b,np.uint8).astype('f4').reshape(160,90,3)
        luma.append(float((frame@np.array([.2126,.7152,.0722],'f4')).mean()))
        if n:diff.append(np.abs(frame-prev).mean())
        else:first=frame.copy()
        prev=frame
        n+=1
    assert p.wait()==0 and n==COUNT[k],(k,n)
    dv=np.array(diff)
    assert min(luma)>15 and max(luma)<208, (min(luma),max(luma))
    assert dv.min()>.06,(k,dv.argmin(),dv.min())
    assert np.all(dv[edits-1]>16),(edits,dv[edits-1])
    unplanned=np.setdiff1d(np.where(dv>28.)[0]+1,edits)
    assert not unplanned.size,('Inspect cuts',unplanned)
    # The fourth film should come back to its first lens position at speed.
    seam={}
    if k=='D':
        error=float(np.abs(frame-first).mean())
        assert .06<error<6.5,('Inspect gate on loop',error)
        seam['loop_pixel_change']=round(error,3)
    return {**seam,'frames':n,'edits':edits.tolist(),'light_range':[round(min(luma),2),round(max(luma),2)],
            'within_shot_change':[round(float(dv.min()),3),round(float(np.delete(dv,edits-1).max()),3)]}

def validate(k):
    name=TITLE[k]
    output={}
    essence=[]
    for fx,base in [(False,MOVIES),(True,DELIVERY/'仅环境音')]:
        path=base/(name+'.mp4')
        print(path.name,'fx' if fx else 'master',flush=True)
        meta=stream(path)
        v,a=meta['streams']
        assert (v['width'],v['height'],v['codec_name'],v['pix_fmt'],v['color_space'],v['color_range'])==(1080,1920,'h264','yuv420p','bt709','tv')
        assert v['r_frame_rate']==v['avg_frame_rate']=='60/1' and int(v['nb_frames'])==COUNT[k]
        assert a['codec_name']=='aac' and int(a['sample_rate'])==48000 and a['channels']==2
        assert all(abs(float(s['duration'])-COUNT[k]/FPS)<.023 for s in (v,a,meta['format']))
        assert all(abs(float(s.get('start_time','0')))<.015 for s in (v,a))
        size=path.stat().st_size
        assert 2000000<size<99*1024**2
        with path.open('rb') as f:head=f.read(2*1024**2)
        assert 0<head.find(b'moov')<head.find(b'mdat')
        essence.append(sp.check_output(['ffmpeg','-v','error','-xerror','-i',str(path),'-c','copy','-map','0:v:0','-f','hash','-']).strip())
        lu,pk,lra=sound(path)
        assert -24<lu<-12 and pk<=-1.,(lu,pk)
        output['sound_only' if fx else 'master']={'LUFS':lu,'dBTP':pk,'LU':lra,'bytes':size,'sha256':hashlib.sha256(path.read_bytes()).hexdigest()}
        if not fx:output.update(inspection(path,k))
    assert essence[0]==essence[1]
    archive=ROOT/'Release'/'圣诞中侨剪辑素材'
    native=archive/'高码率母版'/(name+'.mp4')
    if native.exists():
        original=stream(native)
        v,a=original['streams']
        assert (v['codec_name'],v['codec_tag_string'],v['pix_fmt'])==('hevc','hvc1','yuv420p10le')
        assert v['width']*16==v['height']*9 and v['width']>=1080 and int(v['nb_frames'])==COUNT[k]
        assert v['avg_frame_rate']=='60/1' and a['codec_name']=='aac'
        assert abs(float(a['duration'])-COUNT[k]/FPS)<.023
        sp.run(['ffmpeg','-v','error','-xerror','-threads','6','-i',str(native),'-f','null','-'],check=True)
        output['original']={'width':v['width'],'height':v['height'],'size':native.stat().st_size}
        for sub in ['混音','原创配乐','环境音效']:
            st=stream(archive/sub/(name+'.wav'))['streams'][0]
            assert st['codec_name']=='pcm_s16le' and st['channels']==2 and st['sample_rate']=='48000'
            assert abs(float(st['duration'])-COUNT[k]/FPS)<.00003
    for base,height in [(MOVIES,1920),(DELIVERY/'封面'/'三比四',1440)]:
        with Image.open(base/(name+'.jpg')) as im:
            assert im.size==(1080,height) and im.mode=='RGB'
            im.verify()
    print(k,json.dumps(output,ensure_ascii=False))
    (RUN/'NoelCut').mkdir(exist_ok=True,parents=True)
    (RUN/'NoelCut'/(k+'.json')).write_text(json.dumps(output,indent=2,ensure_ascii=False)+'\n','utf8')
if __name__=='__main__':
    for key in sys.argv[1] if len(sys.argv)>1 else 'ABCD':validate(key)
