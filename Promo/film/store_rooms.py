"""Retain 4:4:4 at 60 Hz until final delivery. No reference video input."""
from pathlib import Path
import os,sys,subprocess as sp,json,re
BASE=Path(__file__).resolve().parents[2]
os.chdir(BASE)
sys.path.insert(0,str(BASE/'Promo/film/site'))
import numpy as np
import soundfile as sf
from scipy import signal

def run(*args):
    sp.run(['ffmpeg','-hide_banner','-nostdin','-loglevel','error','-xerror','-y',*map(str,args)],check=True)

def encode(tag,kind,width,n):
    assert re.fullmatch('[0-9a-zA-Z_]{1,24}',tag) and re.fullmatch('[a-z]+',kind)
    h=width*9//16
    key=tag+'_'+kind
    seat=Path('Runs')/('User_'+key)/'Saved/FieldQA'/key
    out=Path('Runs')/tag
    out.mkdir(exist_ok=True)
    media=out/(kind+'.mp4')
    test=(seat/'test.txt').read_text('utf8')
    src=seat/'image.bgra'
    assert 'failed=0' in test and (seat/'finished.txt').is_file()
    assert 'recording %d %dx%d 60fps'%(n,width,h) in test
    assert src.stat().st_size==n*4*width*h, (src,src.stat().st_size,n)
    pcm=np.fromfile(seat/'sound.s16',dtype='<i2').reshape(-1,2)
    assert len(pcm)==n*32000//60
    audio=signal.resample_poly(pcm.astype('f4')/32768,3,2,axis=0)
    # UE writes floor(n*32000/60) stereo samples. For n % 3 == 2 this
    # leaves exactly one unrepresented 48 kHz sample at the very end.
    missing=n*800-len(audio)
    assert missing==int(n%3==2)
    if missing:audio=np.pad(audio,((0,missing),(0,0)),mode='constant')
    assert len(audio)==n*800 and np.isfinite(audio).all()
    sf.write(media.with_suffix('.wav'),audio,48000,subtype='FLOAT')
    print('encoding',kind,n,width,h,'audio peak',np.abs(audio).max(),flush=True)
    vf='scale=out_color_matrix=bt709:out_range=tv:in_range=full,setsar=1,format=yuv444p'
    run('-f','rawvideo','-video_size',f'{width}x{h}','-pixel_format','bgra','-framerate',60,
        '-i',src,'-vf',vf,'-an','-frames:v',n,'-c:v','h264_nvenc','-preset','p5','-tune','hq',
        '-rc','constqp','-qp',9,'-profile:v','high444p','-g',60,'-bf',2,'-video_track_timescale',60000,
        '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',
        '-bsf:v','h264_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1:video_full_range_flag=0',
        '-movflags','+write_colr',media)
    stream=json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-of','json',media]))['streams'][0]
    assert (stream['width'],stream['height'],stream['pix_fmt'],stream['r_frame_rate'],int(stream['nb_frames']))==(width,h,'yuv444p','60/1',n)
    assert all(stream['color_'+x]=='bt709' for x in ('space','transfer','primaries'))
    run('-i',media,'-f','null','-')
    print('verified',media,media.stat().st_size,flush=True)

if __name__=='__main__':
    encode(sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]))
