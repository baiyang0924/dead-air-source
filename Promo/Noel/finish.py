"""Develop and cut the Unreal takes, preserving one exposure per output frame.
python Promo/Noel/finish.py A GoldA1
For a quick test use --proxy or --proof 0,60,177,945,1093.
"""
from pathlib import Path
from collections import deque
from concurrent.futures import ThreadPoolExecutor
import subprocess as sp
import math,sys,time,argparse
import numpy as np

ROOT=Path(__file__).resolve().parents[2]
RUN=ROOT/'Runs'
MOVIES=ROOT/'宣传片'/'圣诞中侨'
DELIVERY=ROOT/'Release'/'圣诞中侨短片'
TITLE={'A':'01-今夜中侨亮灯','B':'02-平安夜航班','C':'03-把中侨装进雪景球','D':'04-中侨一键入冬'}
FPS=60
COUNT={'A':1200,'B':1080,'C':1440,'D':840}
POSTERS={'A':97,'B':695,'C':1337,'D':564}
def bell(value,centre,width):return math.exp(-((value-centre)/width)**2)

def finish(letter,i):
    # Night: retain cool blue detail. Daylight-coloured desks: warm highlights.
    t=i/FPS
    settings=(.083,.382,.024)
    star=(0.,0.,0.)
    light=0.
    if letter=='N':
        settings=[
            (.103,.433,.008),(.121,.448,.013),(.116,.39,.022),
            (.082,.34,.018),(.178,.516,.018),(.102,.434,.01),
            (.108,.399,.014),(.107,.466,.018),(.118,.47,.017)
        ][min(i//120,8)]
        light=.193*bell(t,10.002,.14)+.129*bell(t,16.003,.105)
    elif letter=='A':
        if 4.<=t<6.:settings=(.144,.191,.021)
        if 8.<=t<9.5:settings=(.022,.227,0.)
        if 9.5<=t<11:settings=(.193,.462,0.)
        if 12.85<=t<14:
            star=(.528+.012*(t-13.),.307+.0773*(t-13.),.894*bell(t,13.052,.149))
            light=.4*bell(t,13.059,.268)
        if 14<=t<16:settings=(.138,.451,.017)
        if t>=16:settings=(.089,.411,.036)
    elif letter=='B':
        if t<1.5:settings=(.111,.581,.036)
        if 5.25<=t<6.75:settings=(.124,.523,.028)
        if 6.75<=t<10.5:settings=(.158,.444,.018)
        if 10.5<=t<12.75:settings=(.026,.296,.037)
        if 12.75<=t<16.5:settings=(.282,.627,.021)
        if t>=16.5:settings=(.253,.445,.026)
        light=.454*bell(t,10.497,.132)+.173*bell(t,13.551,.218)
    elif letter=='D':
        settings=(.083,.432,.032)
        if 6.5<=t<8.5:settings=(.152,.618,.011)
        light=.272*bell(t,9.546,.163)+.168*bell(t,12.419,.231)
    else:
        if t<4:settings=(.203,.482,.017)
        if 4<=t<9.5:settings=(.22,.648,-.013)
        if 9.5<=t<12.5:settings=(.192,.821,.016)
        if 12.5<=t<14.5:settings=(.048,.523,.044)
        if 14.5<=t<16:settings=(.176,.394,.026)
        if t>=17.5:settings=(.079,.55,0.)
        if 12.16<t<12.5:
            star=(.471-.096*(t-12.5),.288+.302*(t-12.5),.763*bell(t,12.509,.135))
        if 12.5<=t<12.85:
            star=(.516-.039*(t-12.5),.306-.031*(t-12.5),.763*bell(t,12.509,.167))
        light=.864*bell(t,12.49,.161)+1.42*bell(t,17.493,.151)
    return settings,star,light

VS="""#version 430
out vec2 uv;
void main(){
    uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(2.*uv-1.,0.,1.);
}"""
class Lab:
    def __init__(self,dims,out,seasonal=False):
        import moderngl as gl
        self.out=w,h=out
        c=self.ctx=gl.create_standalone_context(require=430)
        def tex(dims,channels=4,dtype='f2'):
            a=c.texture(dims,channels,dtype=dtype)
            a.repeat_x=a.repeat_y=False
            a.filter=(gl.LINEAR,gl.LINEAR)
            return a
        self.camera=tex(dims,3,'f1')
        if seasonal:
            self.day=tex(dims,3,'f1')
            self.blend=tex(dims)
            self.rime=c.program(vertex_shader=VS,fragment_shader=Path(__file__).with_name('rime.frag').read_text('utf-8-sig'))
            self.rime['night'].value=0
            self.rime['noon'].value=1
            self.mixvao=c.vertex_array(self.rime,[])
            self.mixfb=c.framebuffer([self.blend])
        source=Path(__file__).with_name('develop.frag').read_text('utf-8-sig')
        self.steps=[]
        for mode,size in [('HORIZONTAL',(w,dims[1])),('VERTICAL',out),('LIGHTS',(w//2,h//2)),('GRADE',out)]:
            p=c.program(vertex_shader=VS,fragment_shader=source.replace('#version 430','#version 430\n#define '+mode))
            p['src'].value=0
            if 'targetSize' in p:p['targetSize'].value=size
            if 'lamps' in p:p['lamps'].value=1
            result=tex(size,4,'f1' if mode=='GRADE' else 'f2')
            self.steps.append((p,c.vertex_array(p,[]),c.framebuffer([result]),result))
    def run(self,bgr,letter,i,day=None,split=None):
        import cv2
        import moderngl as gl
        self.camera.write(cv2.cvtColor(bgr,cv2.COLOR_BGR2RGB).tobytes(),alignment=1)
        self.camera.use(0)
        if day is not None:
            from frost import change
            index,u=change(i)
            assert index>=0 and day.shape==bgr.shape
            self.day.write(cv2.cvtColor(day,cv2.COLOR_BGR2RGB).tobytes(),alignment=1)
            self.day.use(1)
            self.mixfb.use()
            self.rime['wave'].value=(u,float(index))
            self.rime['origin'].value=[(.5,.492),(.498,.464),(.426,.611),(.491,.413),(.67,.704),(.497,.51)][index]
            if split is not None:
                self.rime['wave'].value=(.5,-1.)
                self.rime['origin'].value=(split,.5)
            self.mixvao.render(mode=gl.TRIANGLES,vertices=3)
            self.blend.use(0)
        for j,(p,va,fb,result) in enumerate(self.steps):
            fb.use()
            if j==3:
                p['settings'].value,p['flare'].value,p['dissolve'].value=finish(letter,i)
                p['seed'].value=float((i*23)%131)
            va.render(mode=gl.TRIANGLES,vertices=3)
            if j==2:
                result.build_mipmaps()
                result.use(1)
            elif j!=3:result.use(0)
        return fb.read(components=3,alignment=1)
    def close(self):
        self.ctx.release()

def lookahead(seq,load,capacity=7):
    it=iter(seq)
    queue=deque()
    with ThreadPoolExecutor(max_workers=min(5,capacity)) as pool:
        for i in it:
            queue.append((i,pool.submit(load,i)))
            if len(queue)>=capacity:
                index,job=queue.popleft()
                yield index,job.result()
        while queue:
            index,job=queue.popleft()
            yield index,job.result()

def video_pipe(dest,size,proxy,original=False):
    w,h=size
    common=['ffmpeg','-v','error','-y','-f','rawvideo','-s',f'{w}x{h}','-pix_fmt','rgb24','-r','60','-i','pipe:0','-an',
            '-vf','scale=iw:ih:out_color_matrix=bt709:out_range=tv:flags=lanczos+accurate_rnd+full_chroma_inp,setsar=1,format=yuv420p',
            '-color_primaries','bt709','-colorspace','bt709','-color_trc','bt709','-color_range','tv','-c:v','libx264',
            '-threads','12','-preset',('fast' if proxy else 'slow'),'-crf',('17.5' if proxy else '15'),'-profile:v','high',
            '-level:v','4.2','-g','120','-keyint_min','12','-maxrate','26M','-bufsize','37M','-x264-params','aq-mode=3:aq-strength=0.82:deblock=-1,-1:rc-lookahead=56',
            '-movflags','+faststart',str(dest)]
    if original:
        common=common[:common.index('-c:v')]+['-c:v','hevc_nvenc','-preset','p6','-tune','hq','-rc','vbr','-cq','12',
                '-b:v','0','-g','90','-rc-lookahead','14','-spatial-aq','1','-aq-strength','6','-tag:v','hvc1','-movflags','+faststart',str(dest)]
        common=[s.replace('format=yuv420p','format=p010le') for s in common]
    return sp.Popen(common,stdin=sp.PIPE,bufsize=4*1024*1024)

def mux(track,letter,proxy=False,*,fx_only=False):
    for name,folder in [('',MOVIES),('_fx',DELIVERY/'仅环境音')]:
        if fx_only and not name:continue
        folder=(track.parent/'预览') if proxy else folder
        folder.mkdir(exist_ok=True,parents=True)
        dest=folder/(TITLE[letter]+(name if proxy else '')+'.mp4')
        wav=RUN/'NoelAudio'/(letter+name+'.wav')
        sp.run(['ffmpeg','-v','error','-y','-i',str(track),'-i',str(wav),'-map','0:v:0','-map','1:a:0','-c:v','copy',
                '-c:a','aac','-b:a','256k','-ar','48000','-ac','2','-movflags','+faststart','-metadata','title='+TITLE[letter][3:],
                '-metadata','artist=baiyang0924','-metadata','comment=失频地带  2.6.0  |  圣诞中侨',str(dest)],check=True)
        print(dest,round(dest.stat().st_size/1.e6,2),'MB')
        if dest.stat().st_size>99*1024**2:raise ValueError('Stream too large for the project')

def high(track,letter):
    base=ROOT/'Release'/'圣诞中侨剪辑素材'
    dest=base/'高码率母版'/(TITLE[letter]+'.mp4')
    dest.parent.mkdir(parents=True,exist_ok=True)
    wav=RUN/'NoelAudio'/(letter+'.wav')
    sp.run(['ffmpeg','-v','error','-y','-i',str(track),'-i',str(wav),'-map','0:v:0','-map','1:a:0','-c:v','copy','-tag:v','hvc1',
            '-c:a','aac','-b:a','320k','-ar','48000','-movflags','+faststart','-metadata','title='+TITLE[letter][3:],
            '-metadata','artist=baiyang0924',str(dest)],check=True)
    print('High resolution',dest,dest.stat().st_size)
    for tail,folder in [('_music','原创配乐'),('_fx','环境音效'),('','混音')]:
        path=base/folder/(TITLE[letter]+'.wav')
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_bytes((RUN/'NoelAudio'/(letter+tail+'.wav')).read_bytes())

def run(letter,folder,proxy=False,proof=None,remix=False,original=False):
    dest=RUN/'NoelCut'/folder
    dest.mkdir(exist_ok=True,parents=True)
    source=RUN/('User_'+folder)/'Saved'/'Noel'
    track=dest/(letter+('_proxy' if proxy else '_native' if original else '_master')+'.mp4')
    frames=COUNT[letter]
    if remix:
        if original:high(track,letter)
        else:mux(track,letter,proxy)
        return
    if proof:seq=[int(f) for f in proof.split(',')]
    else:
        done=(source/'done.txt').read_text('utf-8-sig')
        assert 'missing=0' in done and len(list(source.glob(letter+'?????.png')))==frames
        seq=range(frames)
    import cv2
    cv2.setNumThreads(1)
    def read(path):
        a=cv2.imdecode(np.fromfile(path,np.uint8),cv2.IMREAD_COLOR)
        if a is None:raise FileNotFoundError(path)
        return a
    def load(i,prefix=letter):
        return read(source/('%s%05d.png'%(prefix,i)))
    dimensions=load(seq[0]).shape[1::-1]
    assert dimensions[0]*16==dimensions[1]*9
    size=(540,960) if proxy else dimensions if original else (1080,1920)
    print('Developing',letter,dimensions,'to',size,flush=True)
    seasonal=letter=='D'
    if seasonal:
        from frost import change,matched
        if not proof:print(matched(source),'paired exposures verified')
    def exposure(i):
        alternate=load(i,'E') if seasonal and change(i)[0]>=0 else None
        return load(i),alternate
    lab=Lab(dimensions,size,seasonal)
    start=time.perf_counter()
    enc=None if proof else video_pipe(track,size,proxy,original)
    try:
        for i,(a,day) in lookahead(seq,exposure):
            if a.shape[1::-1]!=dimensions:raise RuntimeError(f'Changed size on frame {i}')
            developed=lab.run(a,letter,i,day)
            if enc:enc.stdin.write(developed)
            if proof or (not original and i==POSTERS[letter]):
                frame=np.frombuffer(developed,np.uint8).reshape(size[1],size[0],3)
                ok,b=cv2.imencode('.png',cv2.cvtColor(frame,cv2.COLOR_RGB2BGR))
                if not ok:raise IOError('Encoding proof')
                b.tofile(dest/('%s%05d.png'%(letter,i)))
                if seasonal and i==POSTERS[letter] and day is not None:
                    if (source/'LawnNight.png').is_file():
                        day=read(source/'LawnDay.png')
                        a=read(source/'LawnNight.png')
                    dual=lab.run(a,letter,i,day,split=.356)
                    frame=np.frombuffer(dual,np.uint8).reshape(size[1],size[0],3)
                    ok,b=cv2.imencode('.png',cv2.cvtColor(frame,cv2.COLOR_RGB2BGR))
                    if not ok:raise IOError('Encoding matched portrait')
                    b.tofile(dest/'Dsplit.png')
            if (i+1)%120==0:print('Developed',i+1,round(time.perf_counter()-start,1),'s',flush=True)
    finally:
        lab.close()
        if enc:
            enc.stdin.close()
            if enc.wait():raise RuntimeError('Unable to finish video')
    if enc:
        if original:high(track,letter)
        else:mux(track,letter,proxy)

if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('films')
    cli.add_argument('id')
    cli.add_argument('--proxy',action='store_true')
    cli.add_argument('--proof')
    cli.add_argument('--remix',action='store_true')
    cli.add_argument('--original',action='store_true',help='native HEVC master using NVENC')
    flags=cli.parse_args()
    if not flags.id.replace('_','').isalnum():raise ValueError('Take id')
    for letter in flags.films:run(letter,flags.id,flags.proxy,flags.proof,flags.remix,flags.original)
