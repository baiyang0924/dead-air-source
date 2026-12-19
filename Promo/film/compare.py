"""Pair actual frames from two 4K Windows recordings. No reconstruction or interpolation."""
import argparse, base64, json, subprocess as sp
from pathlib import Path
from functools import lru_cache

# Use the same one-based simulation frames for each pair. The last view of
# the clock has a different camera in each edition, so do not align those.
ITEMS=[
 ('peal',774,'钟面脱落','旧版塔顶起火，钟面还在。新版的塔冠已经翻落，外墙从楼板上剥离。',False),
 ('peal',955,'塔身与连楼','旧版还能看见塔身和底楼。新版镜头向下跟到柱廊，倒塌扬起的烟尘已经贴近地面。',False),
 ('peal',579,'投放','两次录制用同一条跟拍路径。注意机尾下方的弹体和尾迹。',True),
 ('dispatch',136,'停步','镜头位置相同。旧版队员反复进入腾空动作，新版在地面站稳。',True),
 ('dispatch',233,'接听','观察手套接触耳机时，躯干、枪身和头盔的位置。',True),
 ('dispatch',728,'护目镜','近景换了护目镜、面罩和领口。两次录制中的站姿和补光有变化。',True),
 ('dispatch',879,'持枪','同一个镜头稍后几秒。对照枪身的位置、瞄具和握持姿势。',True),
 ('study',295,'四人间','从玄关朝阳台看。床架、椅子和走道沿用原来的布局。',True),
 ('study',633,'书架','观察下层书架的书脊、桌灯的边框和插座。',True),
 ('study',732,'书桌','对照键帽、鼠标和桌垫。连接线越过桌垫，插入桌面扩展坞。',True),
 ('study',1175,'洗烘设备','对照控制面板上的旋钮、时间和洗涤程序，再看舱门边缘。',True)]
RUNS=Path('Runs')

@lru_cache(maxsize=None)
def validate(path):
    s=json.loads(sp.check_output(['ffprobe','-v','error','-select_streams','v:0',
        '-show_entries','stream=width,height,r_frame_rate,nb_frames','-of','json',path]))['streams'][0]
    assert (s['width'],s['height'],s['r_frame_rate'])==(3840,2160,'60/1'),path
    return int(s['nb_frames'])

def frame(folder,key,n,width):
    src=RUNS/folder/(key+'.mp4')
    assert n in range(1,validate(src)+1)
    dest=RUNS/'compare'/folder
    dest.mkdir(parents=True,exist_ok=True)
    image=dest/f'{key}-{n}-{width}.webp'
    if not image.exists() or image.stat().st_mtime_ns<src.stat().st_mtime_ns:
        tmp=image.with_suffix('.tmp.webp')
        scale=f'scale={width}:-2:flags=lanczos:in_color_matrix=bt709:in_range=tv:out_color_matrix=bt601:out_range=tv,format=yuv420p'
        sp.run(['ffmpeg','-nostdin','-v','error','-threads','4','-y','-ss',f'{(n-1)/60:.9f}',
               '-i',src,'-frames:v','1','-vf',scale,'-c:v','libwebp','-quality','92' if width==3840 else '83',
               '-compression_level','4',tmp],check=True)
        assert tmp.read_bytes()[8:12]==b'WEBP'
        tmp.replace(image)
    print(image, image.stat().st_size,flush=True)
    return 'data:image/webp;base64,'+base64.b64encode(image.read_bytes()).decode('ascii')

def main():
    p=argparse.ArgumentParser()
    p.add_argument('original')
    p.add_argument('current')
    p.add_argument('--prepare',action='store_true')
    args=p.parse_args()
    data=[]
    for key,n,name,caption,same in ITEMS:
        if args.prepare and not (RUNS/args.current/(key+'.mp4')).is_file():continue
        pair=[frame(folder,key,n,3840) for folder in [args.original,args.current]]
        data.append(dict(id=key,frame=n,label=name,note=caption,aligned=same,pictures=pair))
    if args.prepare:return
    assert len(data)==len(ITEMS)
    src=Path(__file__).with_suffix('.html').read_text('utf-8')
    assert src.count('__DATA__')==1
    path=Path('宣传片/2.5.0-实机对比.html')
    path.write_text(src.replace('__DATA__',json.dumps(data,separators=(',',':'),ensure_ascii=False)),'utf8')
    assert path.stat().st_size<48*1024**2
    print(path,len(ITEMS),'pairs',path.stat().st_size,'bytes')

if __name__=='__main__':main()
