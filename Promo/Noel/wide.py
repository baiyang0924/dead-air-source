"""Landscape key art from the same winter set and the existing game wordmark."""
from finish import ROOT,RUN,MOVIES,Lab
from jacket import font
from xml.etree import ElementTree
from PIL import Image,ImageDraw,ImageFont
import re,cv2,numpy as np
from math import pi,sin,cos
from argparse import ArgumentParser

CREAM=(255,249,232)
GOLD=(255,204,113)

def identity(canvas,name,x,y,w):
    root=ElementTree.parse(ROOT/'Promo/film'/(name+'.svg')).getroot()
    scale=w/int(root.get('width'))
    h=int(int(root.get('height'))*scale+.99)
    k=4
    for item in root:
        tone=GOLD if item.get('fill').lower()=='#ff6329' else CREAM
        mask=np.zeros((h*k,w*k),np.uint8)
        groups=item.get('d','').strip().split('Z')
        shapes=[]
        for group in groups:
            floats=np.array([float(f) for f in re.findall(r'[-+]?[0-9]+(?:\.[0-9]+)?',group)])
            if len(floats)<6:continue
            shapes.append(np.int32(floats.reshape((-1,1,2))*k*scale+.5))
        cv2.fillPoly(mask,shapes,255)
        source=Image.fromarray(cv2.resize(mask,(w,h),interpolation=cv2.INTER_AREA))
        canvas.paste(tone,(x,y,x+w,y+h),source)

def print_plate(path):
    pixels=cv2.imdecode(np.fromfile(path,dtype='u1'),cv2.IMREAD_COLOR)
    h,w=pixels.shape[:2]
    assert w*9==h*16
    lab=Lab((w,h),(w,h))
    developed=lab.run(pixels,'A',1078)
    photo=Image.frombytes('RGB',(w,h),developed)
    lab.close()
    return photo
def grad(canvas):
    x=np.linspace(0.,1.,canvas.width,dtype='f4')[None,:]
    y=np.linspace(0.,1.,canvas.height,dtype='f4')[:,None]
    def ramp(a,b,z):
        u=np.clip((z-a)/(b-a),0.,1.)
        return u*u*(3.-2.*u)
    f=1.-ramp(.21,.594,x)
    g=.782*f*(.52+.48*ramp(.618,.223,np.abs(y-.494)))+.159*(1-ramp(.042,.431,x))
    vignette=.118*ramp(.37,.548,np.abs(y-.456))+.071*ramp(.292,.52,np.abs(x-.49))
    a=Image.fromarray(np.uint8(np.minimum(.938,g+vignette)*255))
    canvas.paste((2,17,39),(0,0,canvas.width,canvas.height),a)

def glimmer(d,x,y,r):
    path=[]
    for n in range(16):
        a=n*pi/8
        s=r*(.13 if n%2 else .315 if n%4 else 1.)
        path.append((x+cos(a)*s*.81,y+sin(a)*s))
    d.polygon(path,fill=GOLD)
def cover(photo):
    pic=photo.resize((3840,2160),Image.Resampling.LANCZOS)
    grad(pic)
    d=ImageDraw.Draw(pic)
    x=244
    identity(pic,'signal',x+15,650,100)
    d.text((x+148,684),'中 侨 校 区',font=ImageFont.truetype(str(ROOT/'Game/Content/Type/Heading.ttf'),55),fill=CREAM,anchor='lm')
    d.line([(x+489,685),(x+647,685)],fill='#d59b45',width=3)
    glimmer(d,x+685,684,26)
    d.text((x+730,685),'1 2   /   2 5',font=font('BASKVILL.TTF',29),fill=GOLD,anchor='lm')
    identity(pic,'title-cn',x-17,823,1540)
    identity(pic,'title-en',x+18,1276,648)
    d.line([(x+727,1315),(x+843,1315)],fill=GOLD,width=4)
    f=font('NotoSerifSC-VF.ttf',41,714)
    for i,c in enumerate('圣诞特别版'):
        d.text((x+923+i*120,1315),c,font=f,anchor='mm',fill=GOLD)
    return pic

def solve(folder,pick=None):
    album=ROOT/'Release'/'圣诞中侨剪辑素材'/'4K 横屏剧照'
    album.mkdir(exist_ok=True,parents=True)
    preview=RUN/'NoelWide'
    preview.mkdir(exist_ok=True)
    src=RUN/('User_'+folder)/'Saved'/'Noel'
    names={'Keyart':'银铃','Snowlight':'星愿','Fir':'草坪之夜','Moon':'飞越钟楼','Gift':'寝室里的雪','Window':'窗边','Gate':'南门','Above':'城市里的雪','Reins':'平安夜航班'}
    for k,n in names.items():
        if pick and k!=pick:continue
        im=print_plate(src/(k+'.png'))
        im.save(album/(n+'.jpg'),quality=97,subsampling=0)
        if k in ['Keyart','Snowlight','Fir','Gate','Moon'] or pick:
            card=cover(im)
            card.resize((1152,648),Image.Resampling.LANCZOS).save(preview/(k+'.jpg'),quality=96,subsampling=0)
            if pick:
                MOVIES.mkdir(exist_ok=True,parents=True)
                card.save(MOVIES/'失频地带-圣诞版.jpg',quality=97,subsampling=0)
def menus(folder,still):
    """Encode the actual interactive covers recorded by the menu test."""
    base=RUN/('User_'+folder)/'Saved'/'FieldQA'/folder
    if not base.is_dir():base=ROOT/'Game/Saved/FieldQA'/folder
    if not (base/'finished.txt').is_file():raise ValueError('Run the christmas menu check first')
    MOVIES.mkdir(exist_ok=True,parents=True)
    for source,version in [('ordinary','普通版'),(still,'圣诞版')]:
        with Image.open(base/(source+'.png')) as original:
            original.convert('RGB').save(MOVIES/('游戏首页-'+version+'.jpg'),quality=97,subsampling=0)
            print(version,original.size)

if __name__=='__main__':
    parser=ArgumentParser()
    parser.add_argument('folder')
    parser.add_argument('--pick',choices=['Keyart','Snowlight','Fir','Gate','Moon','Above','Reins','Gift','Window'])
    parser.add_argument('--menus',choices=['christmas','flypast','afterplay'])
    args=parser.parse_args()
    if not args.folder.replace('_','').isalnum():raise ValueError('Take id')
    if args.menus:menus(args.folder,args.menus)
    else:solve(args.folder,args.pick)
