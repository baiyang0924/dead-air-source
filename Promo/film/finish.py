"""Measure a full print, trim only the gain, mux, then check the resulting delivery."""
from timing import *
import json,subprocess as sp,hashlib,shutil,re
import numpy as np
from pathlib import Path
def run(cmd):
    out=sp.run(list(map(str,cmd)),stdout=sp.PIPE,stderr=sp.PIPE)
    if out.returncode:
        print(out.stderr[-1400:].decode('utf8','replace'))
        raise RuntimeError(('Failed',cmd,out.returncode))
    return out
def meter(source):
    r=run(['ffmpeg','-hide_banner','-v','info','-nostats','-i',source,'-vn','-filter:a','loudnorm=I=-15.6:TP=-1.6:LRA=11:print_format=json','-f','null','-'])
    return {k:float(v) for k,v in json.loads(re.findall(rb'\{[^{}]+\}',r.stderr)[-1]).items() if k.startswith('input_')}
def inspect(source):
    data=json.loads(run(['ffprobe','-v','error','-show_streams','-show_format','-of','json',source]).stdout)
    vi,au=data['streams']
    assert (vi['width'],vi['height'],int(vi['nb_frames']),vi['codec_name'],vi['pix_fmt'],vi['r_frame_rate'],vi['color_space'])==(3840,2160,2160,'h264','yuv420p','30/1','bt709')
    assert (au['codec_name'],int(au['sample_rate']),au['channels'])==('aac',48000,2)
    assert all(abs(float(x['duration'])-N)<.002 for x in (vi,au,data['format']))
    data['meter']=meter(source)
    print(data['meter'],flush=True)
    return data
title='失频地带-剧情实机预告-4K'
film=DROP/(title+'.mp4')
picture=RUSH/'picture.mp4'
sound=RUSH/'sound.wav'
before=meter(sound)
boost=min(-15.55-before['input_i'],-1.57-before['input_tp'])
print(before,'trim',boost,flush=True)
comment='Zhongqiao · 2.1.0 · Fictional in-engine cinematic and staged gameplay. AI voices. Original score. Adapted assets and credits below.\n'+(ROOT/'CREDITS.txt').read_text('utf8')
for attempt in range(3):
    run(['ffmpeg','-nostdin','-y','-v','error','-i',picture,'-i',sound,'-map','0:v:0','-map','1:a:0',
         '-c:v','copy','-c:a','aac','-b:a','320k','-ac','2','-ar','48000','-af',f'volume={boost:.3f}dB','-movflags','+faststart',
         '-metadata','title=失频地带 DEAD AIR | 剧情实机预告','-metadata','comment='+comment,'-metadata','album=失频地带 · 中侨校区','-t','72',film])
    report=inspect(film)
    if report['meter']['input_tp']<=-1.02:break
    boost-=report['meter']['input_tp']+1.3
assert report['meter']['input_tp']<=-1
print('Verifying playback at full resolution',flush=True)
run(['ffmpeg','-nostdin','-hide_banner','-loglevel','error','-xerror','-i',film,'-f','null','-'])
# Decode the entire edit at reduced resolution for frame cadence, clipped blacks and duplicate checks.
pipe=sp.Popen(['ffmpeg','-nostdin','-hide_banner','-v','error','-xerror','-i',str(film),'-vf','scale=192:108:flags=area,format=gray','-an','-f','rawvideo','pipe:1'],stdout=sp.PIPE)
luma=[];diffs=[];prev=None
for i in range(N*FPS):
    img=np.frombuffer(pipe.stdout.read(192*108),dtype=np.uint8).reshape((108,192)).astype('f')
    luma.append(float(img.mean()))
    if prev is not None:diffs.append(float(np.abs(img-prev).mean()))
    prev=img
assert not pipe.stdout.read() and pipe.wait()==0
assert min(luma[:546]+luma[603:1912])>6
assert min(luma[840:1800])>13
assert not any(x==0 for x in diffs[:540]+diffs[605:1910])
report['summary']={'frames':len(luma),'integrity':'full decode complete','audio_gain_db':boost,
    'low_luma_frames':[i for i,v in enumerate(luma) if v<9],'repeats':[i for i,v in enumerate(diffs) if v==0]}
(RUSH/'verify.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf8')
shutil.copyfile(ROOT/'CREDITS.txt',DROP/'CREDITS.txt')
print('Verified',film,film.stat().st_size,flush=True)

