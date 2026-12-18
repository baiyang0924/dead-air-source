"""Rebuild the signed release end card, preserving the original picture and audio."""
from pathlib import Path
import hashlib, json, subprocess, sys
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
DROP=ROOT/'宣传片'
ORIGINAL=DROP/'失频地带-剧情实机预告-4K.mp4'
SIGNED=DROP/'失频地带-剧情实机预告-4K-署名版.mp4'
TEMP=ROOT/'Runs'/'trailer-byline'
TEMP.mkdir(exist_ok=True,parents=True)
TITLE=TEMP/'byline.mp4'
PREFIX=TEMP/'head.mp4'
CONCAT=TEMP/'join.ffconcat'
STAGING=TEMP/'signed.mp4'
AUTHOR='baiyang0924'
CUT=2050
def cmd(*args):
    return subprocess.check_output([str(a) for a in args])
def probe(path,*args):
    return json.loads(cmd('ffprobe','-v','error',*args,'-of','json',path))
def video_sps(path):
    return probe(path,'-select_streams','v:0','-show_entries','stream=extradata_hash','-show_data_hash','sha256')['streams'][0]['extradata_hash']
def packets(path,st):
    return cmd('ffprobe','-v','error','-select_streams',st,'-show_entries','packet=pts,dts,duration,flags,data_hash','-show_data_hash','sha256','-of','compact=p=0:nk=1',path).splitlines()
def ff(*args):
    return cmd('ffmpeg','-nostdin','-v','error','-y','-xerror',*args)
def assemble():
    credits=(ROOT/'CREDITS.txt').read_text(encoding='utf-8-sig')
    assert AUTHOR in credits and '免费' in credits
    cmd(sys.executable,HERE/'compose.py','--signed-tail','--out',TITLE)
    assert video_sps(ORIGINAL)==video_sps(TITLE),'Incompatible H.264 headers'
    ff('-i',ORIGINAL,'-map','0:v:0','-frames:v',CUT,'-c:v','copy','-map_metadata','-1',PREFIX)
    CONCAT.write_text(f"ffconcat version 1.0\nfile '{PREFIX.name}'\nduration {CUT/30:.6f}\nfile '{TITLE.name}'\n",encoding='ascii')
    ff('-auto_convert',0,'-f','concat','-i',CONCAT,'-i',ORIGINAL,'-map','0:v:0','-map','1:a:0',
       '-c','copy','-map_metadata','-1','-movflags','+faststart',
       '-metadata',f'artist={AUTHOR}','-metadata',f'album_artist={AUTHOR}',
       '-metadata','title=失频地带 DEAD AIR | 剧情实机预告',
       '-metadata','album=失频地带 · 中侨校区',
       '-metadata','description=baiyang0924 制作。免费游玩，请勿购买或转售。如已付费，请联系卖家或交易平台退款。',
       '-metadata','comment=Zhongqiao · 2.1.1 · Fictional in-engine cinematic and staged gameplay. AI voices. Original score. Adapted assets and credits below.\n'+credits,
       STAGING)
    data=probe(STAGING,'-show_streams','-show_format')
    v,a=data['streams']
    tags=data['format']['tags']
    assert tags['artist']==AUTHOR and '免费' in tags['description'] and credits in tags['comment']
    assert (v['codec_name'],v['width'],v['height'],v['nb_frames'],v['r_frame_rate'],v['color_space'])==('h264',3840,2160,'2160','30/1','bt709')
    assert (a['codec_name'],a['channels'],int(a['sample_rate']))==('aac',2,48000)
    assert all(abs(float(x['duration'])-72)<.002 for x in (v,a,data['format']))
    orig=packets(ORIGINAL,'v:0')
    signed=packets(STAGING,'v:0')
    assert len(orig)==len(signed)==2160
    assert orig[:CUT]==signed[:CUT]
    assert packets(ORIGINAL,'a:0')==packets(STAGING,'a:0')
    print(f'{len(signed)} frames, first {CUT} original video packets and whole audio identical.',flush=True)
    ff('-ss',69.6,'-i',STAGING,'-frames:v',1,TEMP/'signed-card.png')
    ff('-ss',69.6,'-i',STAGING,'-vf','scale=1504:-2','-frames:v',1,TEMP/'preview.png')
    ff('-i',STAGING,'-f','null','-')
    digest=hashlib.file_digest(STAGING.open('rb'),'sha256').hexdigest()
    record={'bytes':STAGING.stat().st_size,'sha256':digest,'video_packets_preserved':CUT,'audio_bit_exact':True,'full_decode':True}
    (TEMP/'check.json').write_text(json.dumps(record,indent=2),encoding='utf8')
    STAGING.replace(SIGNED)
    print(record,flush=True)
if __name__=='__main__':assemble()
