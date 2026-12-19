"""Title cards for landscape upload, based only on the game's UHD takes."""
from room_type import Titles,INK,GOLD,ORANGE,MILK,COOL
from residence_cut import ART,RELEASE,stock,cube,run,probe
from room_edit import ROOT,NAMES
from pathlib import Path
import os,sys,re

def cover(film,folder,take,frame):
    t=(0,9)
    c=Titles(film)
    home=film=='home'
    hue=GOLD if home else ORANGE
    # Feather the image under the title, preserving the centre of the frame.
    c.shape(t,-840,-600,1540,2400,'140F0B' if home else '07111B',.63,blur=237)
    c.shape(t,-1400,-720,1800,2670,'211914' if home else '041624',.75,blur=296)
    c.shape(t,-700,819,1210,790,INK,.6,blur=316)
    c.logo(t,'title-cn',120,91,376)
    c.logo(t,'title-en',129,200,216)
    c.shape(t,381,202,2,22,MILK,.51)
    c.text(t,415,213,30,'2.4.0','EN',4,tracking=2.1)
    c.grain(t,131,378,33,36,hue,.95)
    c.text(t,370,381,30,'01   /   60 s' if home else '02   /   48 s','EN',4,hue,3.)
    c.text(t,100,568,295,NAMES[film],align=4,tracking=10,
           extra=r'\shad3\4a&HA1&\4c&H010506&')
    c.text(t,130,769,62,'智慧宿舍漫游' if home else '钟楼的回音',align=4,tracking=3.8,tint=MILK)
    c.shape(t,132,870,65,6,hue)
    c.text(t,130,935,38,'游戏制作   baiyang0924',align=4,tracking=1.3)
    c.text(t,130,990,31,'免费游玩     /     非官方虚构游戏','Text',4,hue,1.2)
    out=ART/('poster_'+film+'.ass')
    c.save_ass(out)
    cube(film)
    stamp=out.as_posix()
    dest=RELEASE/f'失频地带-{NAMES[film]}-横屏封面.png'
    vf=stock(film)+f',setpts=PTS+1/TB,ass={stamp}:fontsdir=Game/Content/Type,'\
       'zscale=matrixin=709:rangein=limited:matrix=gbr:range=full,format=gbrp,format=rgb24'
    run('-ss',f'{frame/60:.6f}','-i',folder/(take+'.mp4'),'-vf',vf,
        '-an','-frames:v',1,'-update',1,dest)
    stream=probe(dest)['streams'][0]
    assert (stream['width'],stream['height'],stream['pix_fmt'])==(3840,2160,'rgb24')
    print('Cover',dest,dest.stat().st_size)

if __name__=='__main__':
    os.chdir(ROOT)
    tag=sys.argv[1]
    assert re.fullmatch('[a-zA-Z0-9_]{1,24}',tag)
    order={'home':('study',147),'echo':('peal',650)}
    for k in sys.argv[2:] or NAMES:cover(k,Path('Runs')/tag,*order[k])
