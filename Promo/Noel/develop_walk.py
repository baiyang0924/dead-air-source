"""Develop the night-tour short, print its cover and export the route gallery."""
import sys, subprocess as sp
import json
import numpy as np
from PIL import Image
from finish import ROOT, RUN, Lab, lookahead, video_pipe
from jacket import TITLE, POSTERS, jacket, emit

dest=ROOT/'宣传片'/'圣诞夜游'
name=TITLE['N']
def images(folder,total):
    src=RUN/('User_'+folder)/'Saved'/'Noel'
    log=(src/'done.txt').read_text('utf-8-sig')
    assert log.startswith(f'frames={total} ') and 'missing=0' in log
    return src

def develop(folder):
    import cv2
    cv2.setNumThreads(1)
    origin=images(folder,1080)
    temp=RUN/'NoelCut'/folder
    temp.mkdir(exist_ok=True,parents=True)
    dest.mkdir(exist_ok=True,parents=True)
    track=temp/'video.mp4'
    sound=RUN/'Yule'/'Nocturne.wav'
    assert sound.is_file()
    def load(n):
        path=origin/('N%05d.png'%n)
        bgr=cv2.imdecode(np.fromfile(path,np.uint8),cv2.IMREAD_COLOR)
        assert bgr is not None and bgr.shape==shape,path
        return bgr
    w,h=Image.open(origin/'N00000.png').size
    assert w*16==h*9 and w>=1080
    shape=(h,w,3)
    size=(1080,1920)
    lab=Lab((w,h),size)
    pipe=video_pipe(track,size,False)
    try:
        for i,bgr in lookahead(range(1080),load):
            rgb=lab.run(bgr,'N',i)
            pipe.stdin.write(rgb)
            if i==POSTERS['N']:
                still=Image.frombytes('RGB',size,rgb)
                still.save(temp/('N%05d.png'%i))
                cover=jacket(still,'N')
                emit(cover,dest/(name+'.jpg'))
                emit(cover.crop((0,240,1080,1680)),ROOT/'Release'/'圣诞夜游'/'三比四封面.jpg')
            if i%120==119:print('Frames',i+1,flush=True)
    finally:
        lab.close()
        pipe.stdin.close()
        if pipe.wait():raise RuntimeError('Video encoding failed')
    sp.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-i',str(track),'-i',str(sound),'-map','0:v',
            '-map','1:a','-c:v','copy','-c:a','aac','-b:a','256k','-ar','48000','-ac','2','-movflags','+faststart',
            '-metadata','title='+name[3:],str(dest/(name+'.mp4'))],check=True)

def album(folder,baseline=None):
    marks=json.loads((ROOT/'Tools/Noel/trail.json').read_text('utf8'))
    src=images(folder,len(marks))
    original=images(baseline,len(marks)) if baseline else None
    table=['# 圣诞夜游','',
           '[看竖屏短片](05-中侨圣诞夜游.mp4)　·　[下载封面](05-中侨圣诞夜游.jpg)　·　[游戏操作](../../Docs/圣诞中侨.md)','',
           '下载本目录后双击 **看夜游.html**，拖动分界线可以对照同一位置改动前后的两个圣诞版本。','',
           '从圣诞版首页按 **K** 出发。左右方向键换站，按 **H** 隐藏界面。下图由游戏内相机在这 24 个位置拍摄，雪花、月亮与极光随镜头变化。','',
           '| | |','| --- | --- |']
    cells=[]
    for j,(label,*_) in enumerate(marks,1):
        path='夜游/%02d.jpg'%j
        plate=Image.open(src/('Trail%02d.png'%j)).convert('RGB')
        assert plate.size==(1920,1080)
        (dest/path).parent.mkdir(exist_ok=True,parents=True)
        plate.save(dest/path,quality=92,subsampling=0,optimize=True)
        if original:
            with Image.open(original/('Trail%02d.png'%j)) as before:
                assert before.size==plate.size
                (dest/'初版').mkdir(exist_ok=True)
                before.convert('RGB').save(dest/('初版/%02d.jpg'%j),quality=90,optimize=True)
        cells.append(f'[![{label}]({path})]({path})<br>{j:02d}　{label}')
        if len(cells)==2:
            table.append('| '+' | '.join(cells)+' |')
            cells=[]
    (dest/'README.md').write_text('\n'.join(table)+'\n',encoding='utf8',newline='\n')

if __name__=='__main__':
    {'film':develop,'album':album}[sys.argv[1]](*sys.argv[2:])
