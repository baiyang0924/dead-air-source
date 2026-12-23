"""Portrait jackets for the shorts and a wide title card for the game.
All backgrounds are in-engine frames. English and Chinese titles stay inside a
centred 3:4 crop of the 9:16 art. No title is burnt into the moving picture.
"""
from pathlib import Path
from math import sin,cos,pi,tau
from xml.etree import ElementTree
import argparse,os,re
from PIL import Image,ImageFont,ImageDraw,ImageFilter,ImageChops
import numpy as np
from finish import ROOT,MOVIES,RUN,TITLE,POSTERS,DELIVERY
TYPE=ROOT/'Game/Content/Type'
FONT=Path(os.environ.get('WINDIR','C:/Windows'))/'Fonts'
TITLE={**TITLE,'N':'05-中侨圣诞夜游'}
POSTERS={**POSTERS,'N':62}
W,H=1080,1920
SS=2
U=lambda n:int(round(n*SS))
def font(file,size,weight=None):
    path=FONT/file
    face=ImageFont.truetype(str(path if path.is_file() else TYPE/'Heading.ttf'),U(size))
    if weight and path.is_file():face.set_variation_by_axes([weight])
    return face
def ramp(a,b,x):
    u=np.clip((x-a)/(b-a),0,1)
    return u*u*(3.-2.*u)
def mask(w=W,h=H):
    canvas=Image.new('L',(U(w),U(h)))
    return canvas,ImageDraw.Draw(canvas)
def letterpress(d,origin,text,face,ink=255,spacing=0,angle=0):
    widths=[face.getlength(c) for c in text]
    x=U(origin[0])-(sum(widths)+U(spacing)*(len(text)-1))*.5
    y=U(origin[1])
    for c,w in zip(text,widths):
        offset=U(7 if c=='，' else 0)
        d.text((x,y-offset),c,font=face,fill=ink,anchor='lm')
        x+=w+U(spacing)
def compass(d,x,y,r,ink=255):
    p=[]
    for k in range(16):
        angle=k*pi/8.
        rr=r*(.166 if k%2 else .438 if k%4 else 1.)
        p.append((U(x+rr*cos(angle)*.868),U(y+rr*sin(angle))))
    d.polygon(p,fill=ink)
def decoration(d,c,y):
    compass(d,c,y,30)
    for sign in (-1,1):
        d.line((U(c+sign*30),U(y),U(c+sign*186),U(y)),fill=239,width=U(1.1))
        for i in (0,1,2):
            x=c+sign*(203+i*14)
            compass(d,x,y,6.-i*1.4)
        for j in range(9):
            x=c+sign*(35+j*14.76)
            for k in [-1,1]:
                t=np.linspace(0,1,21)
                yy=12*(1.-.063*j)*np.sin(t*pi*.48)
                d.line([(U(x+sign*u*14.),U(y+k*v)) for u,v in zip(t,yy)],fill=251,width=U(1.1))
def tinted(plate,m,tone):
    w,h=plate.size
    plate.paste(tone,(0,0,w,h),m)
def jacket(img,letter,theme=0):
    u=np.linspace(0.,1.,H,dtype='f4')[:,None,None]
    x=np.linspace(-1.,1.,W,dtype='f4')[None,:,None]
    frame=np.asarray(img.convert('RGB').resize((W,H),Image.Resampling.LANCZOS),dtype='f4')
    high=letter=='C'
    # Lift the clock above the title baseline. Leave a small headroom on the desk.
    offset={'A':88,'B':48,'C':-107,'D':21,'N':42}[letter]
    line=np.arange(H)+offset
    mapped=np.where(line<0,-line,np.where(line<H,line,2*H-1-line))
    frame=frame[mapped]
    weight=.712*ramp(.587,.817,u)+.232*ramp(.663,.787,u)
    if high:weight=.618*ramp(.413,.154,u)+.23*ramp(.294,.195,u)
    colour={'A':(2,19,49),'B':(4,23,51),'C':(34,10,14),'D':(3,18,38),'N':(5,17,39)}[letter]
    shade=np.clip(weight+.106*x*x,0.,.93)
    frame=(1.-shade)*frame+shade*np.asarray(colour,dtype='f4')
    dest=Image.fromarray(np.uint8(np.clip(frame,0,255)))
    y=1466 if not high else 379
    engraved,d=mask()
    ornament,orn=mask()
    other,english=mask()
    main=TITLE[letter][3:]
    size=dict(A=136,B=149,C=101,D=135,N=132)[letter]
    track=dict(A=5,B=7,C=4,D=3,N=5)[letter]
    caption=dict(A='Lights of Zhongqiao',B='A Christmas Eve Flight',C='A Campus in Glass',D='Winter in a Heartbeat',N='Moonlight at Zhongqiao')[letter]
    if theme==0:
        face=font('NotoSerifSC-VF.ttf',size,772)
        letterpress(d,(540,y-7),main,face,255,track)
    elif theme==1:
        face=font('STXINGKA.TTF',size*1.15)
        letterpress(d,(540,y+1),main,face,255,track-4)
    else:
        face=font('NotoSerifSC-VF.ttf',size,650)
        letterpress(d,(540,y-7),main,face,255,track)
    if high:decoration(orn,540,y-91)
    lower=y+(94 if high else 122)
    if letter in ('A','N'):
        compass(orn,540,1324,24)
        for s in [-1,1]:
            orn.line((U(540+s*27),U(1324),U(540+s*137),U(1324)),fill=216,width=U(1.3))
            compass(orn,540+s*153,1324,6)
    if theme!=2:
        letterpress(english,(540,lower),caption,font('GARAIT.TTF',51),255,2.33)
        for s in (-1,1):
            xx=540+s*({'A':254,'B':289,'C':237,'D':287,'N':309}[letter])
            compass(orn,xx,lower+2,10)
    else:
        letterpress(english,(540,lower),caption.upper(),font('BASKVILL.TTF',31),255,5.)
    small=ImageChops.lighter(ornament,other).resize((W,H),Image.Resampling.LANCZOS)
    matte=engraved.resize((W,H),Image.Resampling.LANCZOS)
    relief=ImageChops.lighter(small,matte)
    tinted(dest,ImageChops.offset(relief,1,6).filter(ImageFilter.GaussianBlur(8)).point(lambda a:a*.743), (9,7,8))
    tinted(dest,ImageChops.offset(relief,0,2).filter(ImageFilter.GaussianBlur(1.5)).point(lambda a:a*.624),(19,8,4))
    tinted(dest,ornament.resize((W,H),Image.Resampling.LANCZOS),(255,211,133))
    tinted(dest,other.resize((W,H),Image.Resampling.LANCZOS),(255,226,172))
    foil=np.linspace(0,1,H,dtype='f4')[:,None]
    v=ramp(y-16,y+99,foil*H)
    titres=np.array([255,250,228])*(1.-v)+np.array([254,212,144])*v
    dest.paste(Image.fromarray(np.uint8(titres)[:,None,:]).resize((W,H)),(0,0),matte)
    return dest

def emit(im,path):
    path.parent.mkdir(parents=True,exist_ok=True)
    im.save(path,quality=97,subsampling=0,optimize=True)
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('letter')
    parser.add_argument('take')
    parser.add_argument('--index',type=int)
    parser.add_argument('--style',type=int,default=0)
    parser.add_argument('--tryout',action='store_true')
    args=parser.parse_args()
    tag=args.letter
    ix=POSTERS[tag] if args.index is None else args.index
    path=RUN/'NoelCut'/args.take/('%s%05d.png'%(tag,ix))
    if tag=='D' and args.index is None:path=path.with_name('Dsplit.png')
    if args.tryout:
        for j in range(3):
            img=jacket(Image.open(path),tag,j)
            emit(img,RUN/'NoelJackets'/f'{j}_{tag}{ix:05d}.jpg')
    else:
        img=jacket(Image.open(path),tag,args.style)
        emit(img,MOVIES/(TITLE[tag]+'.jpg'))
        emit(img.crop((0,240,W,1680)),DELIVERY/'封面'/'三比四'/(TITLE[tag]+'.jpg'))
