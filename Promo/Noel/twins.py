"""Create a single-file, offline, draggable day/night comparison from the fourth take."""
from pathlib import Path
from io import BytesIO
import argparse,base64,hashlib,json
import cv2,numpy as np
from PIL import Image
from finish import Lab,RUN,MOVIES
from frost import BLENDS,matched
ITEMS=[
    (42,'南门','从校门上的两颗星星，找到通往草坪的那条路。'),
    (184,'钟楼','十二点，花环、灯带和塔尖的星星都亮了。'),
    (304,'44 号楼','门边的两棵小树守着入口，阳台上的灯串一直连到楼上。'),
    (423,'智慧宿舍','左边是挂满彩球的小树，右边有个守在窗前的雪人。'),
    (573,'大草坪','沿着树梢往上看，钟楼那边的天也换了颜色。')]
def encode(image,quality):
    buf=BytesIO()
    image.save(buf,format='JPEG',subsampling=0,quality=quality,optimize=True)
    return 'data:image/jpeg;base64,'+base64.b64encode(buf.getvalue()).decode('ascii')
def make(take,sample=None):
    source=RUN/('User_'+take)/'Saved'/'Noel'
    if 'missing=0' not in (source/'done.txt').read_text('utf-8-sig'):raise ValueError(take)
    if sample is None:matched(source)
    lab=None
    data=[]
    for j,(frame,name,line) in enumerate(ITEMS):
        lo,hi=BLENDS[j]
        assert lo<=frame<hi
        pair=[]
        for prefix,style in [('E','a'),('D','b')]:
            stem=f'{prefix}{frame:05d}' if sample is None else f'D{j}_{sample}_{style}'
            if sample is None and j==4:stem='LawnDay' if style=='a' else 'LawnNight'
            pix=cv2.imdecode(np.fromfile(source/(stem+'.png'),np.uint8),1)
            height,width=pix.shape[:2]
            if sample is None:assert width>=1080 and width*16==height*9
            dims=(width,height)
            if lab is None:lab=Lab(dims,(1080,1920))
            plate=Image.frombytes('RGB',(1080,1920),lab.run(pix,'D',frame))
            pair.append(encode(plate,94))
        assert pair[0]!=pair[1]
        thumb=plate.resize((180,320),Image.Resampling.LANCZOS)
        data.append(dict(name=name,caption=line,thumb=encode(thumb,87),day=pair[0],night=pair[1]))
    lab.close()
    folder=MOVIES if sample is None else RUN/'NoelTheater'/'twins'
    folder.mkdir(parents=True,exist_ok=True)
    page=Path(__file__).with_name('twins.html').read_text('utf-8-sig')
    result=page.replace('%%PHOTOS%%',json.dumps(data,ensure_ascii=False,separators=(',',':')))
    dest=folder/'一键入冬.html'
    dest.write_text(result.rstrip()+'\n','utf-8',newline='\n')
    print(dest,len(data),'pairs',dest.stat().st_size,hashlib.sha256(dest.read_bytes()).hexdigest())
if __name__=='__main__':
    opts=argparse.ArgumentParser()
    opts.add_argument('take')
    opts.add_argument('--sample',type=int)
    args=opts.parse_args()
    if not args.take.replace('_','').isalnum():raise ValueError('Take id')
    make(args.take,args.sample)
