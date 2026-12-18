"""Composite real UE frames, titles and subtitles. Invoke from the project root."""
from timing import *
from functools import lru_cache
from math import sin,cos,exp,pi
from PIL import Image, ImageDraw, ImageFont
import moderngl as gl
import cv2, numpy as np, subprocess as sp, argparse, time
p=argparse.ArgumentParser()
p.add_argument('--sheet',type=Path)
p.add_argument('--master',type=Path,default=MASTER)
p.add_argument('--frames',type=str)
p.add_argument('--coverframes',type=str)
p.add_argument('--cover',action='store_true')
p.add_argument('--size',type=int,default=960)
p.add_argument('--render',action='store_true')
p.add_argument('--signed-tail',action='store_true',help='Render only the last GOP for a stream-copy release')
p.add_argument('--check',type=int,default=0)
p.add_argument('--out',type=Path,default=RUSH/'picture.mp4')
a=p.parse_args()
if a.signed_tail:
    a.render=True
    if a.out==RUSH/'picture.mp4':a.out=RUSH/'signed-tail.mp4'
width=W if a.render or a.cover or a.check else a.size
height=width*9//16
ctx=gl.create_standalone_context(require=430)
vert='''#version 430
out vec2 uv;
uniform vec4 rect;
void main(){
    uv=vec2((gl_VertexID==1||gl_VertexID==3)?1.:0.,gl_VertexID>=2?1.:0.);
    gl_Position=vec4((rect.xy+uv*rect.zw)*2.-1.,0,1);
}'''
def program(name):
    sh=ctx.program(vertex_shader=vert,fragment_shader=(HERE/name).read_text(encoding='utf8'))
    return sh,ctx.vertex_array(sh,[])
base,v=program('grade.glsl')
layer,quad=program('super.glsl')
base['rect'].value=0,0,1,1
fb=ctx.simple_framebuffer((width,height),components=4)
fb.use()
ctx.blend_func=gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA
cream=(1,.98,.93)
ice=(.67,.9,1)
orange=(1,.368,.126)
white=(1,1,1)
def smooth(a,b,t):
    u=min(1,max(0,(t-a)/(b-a)))
    return u*u*(3-2*u)
def win(t,b,e,q=.12):return smooth(b,b+q,t)*(1-smooth(e-q,e,t))
def tex(img):
    tt=ctx.texture(img.size,4,img.tobytes())
    tt.repeat_x=tt.repeat_y=False
    if img.width>=32:
        tt.build_mipmaps()
        tt.filter=gl.LINEAR_MIPMAP_LINEAR,gl.LINEAR
    return tt
solid=tex(Image.new('RGBA',(1,1),'white'))
sig,cn,en=[tex(Image.open(HERE/(k+'.png')).convert('RGBA')) for k in ['signal','title-cn','title-en']]
@lru_cache(maxsize=120)
def string(s,sz=82,style=0,edge=1,tracking=0):
    path=[ROOT/'Game/Content/Type/Heading.ttf',ROOT/'Game/Content/Type/Interface.ttf','C:/Windows/Fonts/consolab.ttf'][style]
    font=ImageFont.truetype(str(path),size=sz)
    pad=round(sz*.18)
    b=font.getbbox(s)
    w,h=round(font.getlength(s)+tracking*(len(s)-1)+2*pad),b[3]-b[1]+2*pad
    im=Image.new('RGBA',(w,h))
    pen=ImageDraw.Draw(im)
    x=pad
    for c in (s if tracking else [s]):
        if edge:
            pen.text((x,pad-b[1]+sz*.038),c,font=font,fill=(0,0,0,156),stroke_width=round(.052*sz),stroke_fill=(2,8,14,150))
        pen.text((x,pad-b[1]),c,font=font,fill='white')
        x+=font.getlength(c)+tracking
    return tex(im)
@lru_cache(maxsize=16)
def ring(ticks):
    img=Image.new('RGBA',(1280,1280))
    d=ImageDraw.Draw(img)
    d.ellipse((24,24,1256,1256),outline=(255,255,255,176),width=4)
    if ticks:
        for i in range(120):
            phi=pi*i/60
            def pt(r):return (640+cos(phi)*r,640+sin(phi)*r)
            d.line([pt(616),pt(572 if i%10==0 else 594)],fill='white',width=6 if i%10==0 else 3)
    return tex(img)
def draw(img,x,y,w=None,h=None,tint=white,opacity=1,pivot=.5,glitch=0,metal=0,shine=-1):
    if opacity<=0:return
    if w is None:w=img.width
    if h is None:h=w*img.height/img.width
    x-=w*pivot
    y-=h*.5
    layer['rect'].value=x/W,y/H,w/W,h/H
    layer['color'].value=*tint,opacity
    layer['opt'].value=shine,glitch,t,metal
    img.use(0)
    quad.render(gl.TRIANGLE_STRIP,vertices=4)
def line(x,y,w,h,col,op):
    draw(solid,x,y,w,h,col,op)
def label(s,x,y,sz=82,col=cream,op=1,tracking=2,style=0,left=False,edge=1):
    draw(string(s,sz,style,edge,tracking),x,y,tint=col,opacity=op,pivot=0 if left else .5)
def pulse(at,rate=10):
    return exp(-(t-at)*rate) if t>=at else 0.
def spectrum(x,y,span,n,col,op,amp=1):
    for j in range(n):
        f=j/n
        h=5+amp*(abs(sin(f*35+16*t)+.45*sin(f*23-t*31)+.45*cos(33*t-f*132))**1.15)*(.32+.68*sin(pi*f)**2)
        line(x+span*(f-.5),y,.52*span/n,h,col,op)
def channel(m,op,xx=306,yy=497):
    label('小队信号',xx,yy-133,61,cream,op,9,left=True)
    for j in range(4):
        hot=j<m
        line(xx+52+95*j,yy+28,80,16,ice if hot else cream,op if hot else .28*op)
    label(f'0{m} / 04',xx,yy-40,73,orange if m<4 else ice,op,6,2,True)
sub=list(lines())
def subtitles():
    for n,b,e,r,s in sub:
        if b<=t<e:
            x=1920
            op=win(t,b,e,.094)
            y=1775+14*(1-smooth(b,b+.19,t))
            tint=orange if n in female else ice
            spectrum(x-41-len(r)*24,y-102,96,9,tint,op,26)
            label(r,x+51,y-102,54,tint,op,9)
            label(s,x,y,99,white,op,3)
def story():
    if 3.07<=t<5.78:
        o=win(t,3.07,5.78,.23)
        x=340-55*exp(-(t-3.07)*4.)
        line(x-33,1350,13,192*o,orange,o)
        label('中侨校区',x,1300,93,cream,o,17,0,True)
        label('05:17   /   ZHONGQIAO',x,1418,46,ice,o,5,2,True)
    if 9<=t<13:
        op=win(t,9,13,.18)
        m=4-sum(t>=u for u in (9.47,9.96,10.43))
        channel(m,op)
        x=1932+78*(1-smooth(9,13,t))
        y=1197-75*smooth(9,13,t)
        u=(t-9)%1.16/1.16
        draw(ring(True),x,y,927-180*smooth(9,13,t),tint=ice,opacity=op*.44)
        draw(ring(False),x,y,840+u*1140,tint=ice,opacity=op*.48*(1-u))
        for j in range(4):
            xx,yy=[(x,y),(x-862,y-236),(x+706,y-466),(x+1055,y+178)][j]
            if m>j and j:
                draw(ring(False),xx,yy,86,tint=ice,opacity=op)
                line(xx,yy,20,20,ice,op)
            elif m<=j:
                er=[0,10.43,9.96,9.47][j]
                q=op*(1-smooth(er+.04,er+.55,t))
                draw(ring(False),xx,yy,110+255*(1-pulse(er,4)),tint=orange,opacity=q)
        line(x+375,y,80,5,orange,op)
        line(x-375,y,80,5,orange,op)
    if 18.27<=t<20.02:
        op=win(t,18.27,20.02,.18)
        spectrum(1920,1080,1140,106,orange,op,100*(pulse(18.34,3.25)+pulse(19.63,8.)+.016))
    if 27.99<=t<31.78:
        o=win(t,28,31.78,.20)
        x=310
        line(665,331,790,198,(.02,.047,.066),.72*o)
        line(x-17,289,11,60,orange,o)
        label('游戏实机',x,289,65,white,o,7,0,True)
        label('32 v 32  /  含 AI 队员',x,371,48,cream,o,2,1,True)
    if 60<=t<63.92:
        channel(4,win(t,60.08,63.84,.34))
    subtitles()
def brand(cover=False):
    if cover:
        x,y,sz=1062,987,1690
        op=1
        c=0
        dx=-1
    else:
        z=t-64
        op=win(t,63.975,71.68,.26)
        c=.82*pulse(64,6)+.51*pulse(64.31,18)+.36*pulse(67.93,17)
        dx=(z-.46)*.53
        x,y=1920,937-96*smooth(67.75,68.5,t)
        sz=2440+990*exp(-z*12)-205*smooth(64,71.6,t)
    draw(cn,x,y,sz,opacity=op,glitch=c,metal=1,shine=dx)
    draw(en,x,y+.183*sz,.604*sz,opacity=op,glitch=c*.72,metal=1,shine=dx+.15)
    if cover:
        draw(sig,x,y-.187*sz,161)
        label('中侨校区     /     剧情实机预告',x,y+sz*.294,64,cream,1,9,0,False,0)
        return
    draw(sig,x,y-.194*sz,200+120*pulse(64,9),opacity=op,glitch=c)
    # The last GOP begins at 2050/30 s. Keep the first 2,050 frames and the
    # complete audio track intact when mastering this byline onto the original.
    if t>=2050/FPS:
        stamp=win(t,2050/FPS,71.67,.23)
        yy=169+(1-stamp)*12
        label('制作   baiyang0924',x-421,yy,75,cream,stamp,4,0,False,0)
        line(x-12,yy,5,64*stamp,orange,stamp)
        label('免费游玩',x+224,yy,75,cream,stamp,8,0,False,0)
        label('请勿购买',x+632,yy,75,cream,stamp,8,0,False,0)
        line(x+425,yy,11,11,orange,stamp)
        for side in (-1,1):line(x+side*932,yy,134*stamp,6,orange,stamp)
    if t>=67.74:
        b=win(t,67.74,71.62,.37)
        yy=1590+(1-b)*40
        line(x,yy-146,314*b,7,orange,b)
        label('中侨校区',x-587,yy,81,white,b,13,0,False,0)
        label('单人作战',x-62,yy,81,white,b,13,0,False,0)
        label('局域网联机',x+548,yy,81,white,b,13,0,False,0)
        for xx in [x-327,x+208]:line(xx,yy,5,63,orange,b)
        label('虚构剧情演绎     /     游戏内录制     /     含 AI 合成配音',x,1777,50,ice,b*.90,4,1,False,0)
        label('CC BY 4.0  /  Adapted assets   DanlyVostok  ·  BAMEN  ·  bumstrum  ·  ccransh  ·  tris09  ·  Firewarden  ·  Hitansh_3DArtist  ·  Rotuma',x,1932,35,cream,b*.74,1,2,False,0)
        label('Naudaff3D  ·  erhanmatur  ·  Alexcanot  ·  egorbelous  ·  valterjherson1  ·  Argentavisss  ·  ense7en  ·  helijah  ·  vinish.dev  ·  dannzjs',x,1986,35,cream,b*.74,1,2,False,0)
        label('creativecommons.org/licenses/by/4.0/     /     Full credits in CREDITS.txt',x,2042,33,ice,b*.7,1,2,False,0)

if a.signed_tail:
    sw,sh=1,1
elif a.sheet:
    choices={int(f.stem[1:]):f for f in a.sheet.glob('f*.png')}
    assert choices
    sample=cv2.imread(str(next(iter(choices.values()))))
    sh,sw=sample.shape[:2]
else:
    sw,sh=W,H
    raw=open(a.master/'image.bgra','rb',buffering=0)
    block=bytearray(W*H*4)
plate=ctx.texture((sw,sh),4)
plate.repeat_x=plate.repeat_y=False
def frame(i,cover=False):
    global t
    t=i/FPS
    if i<1920:
        if a.sheet:
            pic=cv2.imread(str(choices[min(choices,key=lambda k: abs(i-k))]))
            plate.write(cv2.cvtColor(pic,cv2.COLOR_BGR2BGRA))
        else:
            if raw.tell()!=len(block)*i:raw.seek(len(block)*i)
            if raw.readinto(block)!=len(block):raise RuntimeError(f'frame {i} unavailable')
            plate.write(block)
    ctx.disable(gl.BLEND)
    plate.use(0)
    b=(pulse(.04,15)*.82+pulse(.175,14)*.29+pulse(2.91,21)*.23+pulse(12.94,14)*.13+
       pulse(20,8)*.26+pulse(24.52,12)*.28+pulse(28,13)*.52+pulse(52,16)*.24+
       pulse(60,12)*.34+pulse(64,9)*1.35+pulse(68,13)*.17)
    glitch=sum(m*pulse(z,r) for z,r,m in [(0,12,.7),(3,20,.2),(8.94,12,.62),(9.46,18,.29),(9.96,18,.44),(10.43,21,.62),(12.97,13,.25),(18.24,8,1),(19.88,12,.62),(27.9,15,.9),(43.94,17,.32),(59.94,20,.46),(63.9,9,1),(67.94,18,.47)])
    drk=.36*win(t,63.63,64,.19)+smooth(71.25,71.96,t)
    for n,j in [('t',t),('pulse',0 if cover else b),('crash',0 if cover else glitch),('logo',int(i>=1920)),('still',int(cover)),('dark',drk)]:base[n].value=j
    v.render(gl.TRIANGLE_STRIP,vertices=4)
    ctx.enable(gl.BLEND)
    if i>=1920 or cover:brand(cover)
    else:story()
    return fb.read(components=4,alignment=1)
def save(dst,out):
    p=np.frombuffer(out,np.uint8).reshape((height,width,4))
    ok,mat=cv2.imencode('.png',cv2.cvtColor(p,cv2.COLOR_RGBA2BGR))
    assert ok
    dst.write_bytes(mat.tobytes())
if a.coverframes:
    for j in map(int,a.coverframes.split(',')): save(RUSH/f'art{j:03}.png',frame(j,True))
elif a.cover:
    save(DROP/'失频地带-横屏封面.png',frame(int(a.frames or '21'),True))
elif a.render or a.check:
    if not a.signed_tail:export()
    cmd=['ffmpeg','-y','-v','error','-f','rawvideo','-pix_fmt','rgba','-s',f'{width}x{height}','-framerate','30','-i','pipe:0',
        '-vf','scale=out_color_matrix=bt709:out_range=tv:flags=accurate_rnd+full_chroma_int,format=yuv420p',
        '-c:v','h264_nvenc','-preset','p6','-tune','hq','-profile:v','high','-rc','vbr','-cq','15','-b:v','63M','-maxrate','110M','-bufsize','180M','-spatial-aq','1','-temporal-aq','1','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-movflags','+faststart','-an',str(a.out)]
    proc=sp.Popen(cmd,stdin=sp.PIPE)
    begin=time.time()
    for i in range(2050 if a.signed_tail else 0,a.check or FPS*N):
        proc.stdin.write(frame(i))
        if i%60==0:print(i,round(time.time()-begin,1),'sec',flush=True)
    proc.stdin.close()
    assert proc.wait()==0
    print("PICTURE COMPLETE",flush=True)
else:
    for i in map(int,a.frames.split(',')):save(RUSH/f'f{i:05}.png',frame(i))
    save(RUSH/'art.png',frame(45,True))

