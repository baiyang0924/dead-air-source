"""4K covers, composited from individual frames of the Windows game."""
import os,sys,re
from pathlib import Path
from bell_edit import ROOT,NAMES
from bell_type import Titles,INK,MILK,ORANGE
import residence_cut as cut

def poster(film,folder,take,frame):
    cut.select_profile(film)
    cut.ART.mkdir(parents=True,exist_ok=True)
    cut.RELEASE.mkdir(exist_ok=True)
    t=(0,9)
    c=Titles(film)
    act=film=='bell'
    # Overlapping soft mattes protect type while leaving the shot centre clear.
    c.shape(t,-820,-500,1390,2140,'1B1210' if act else '05222A',.70,blur=215)
    c.shape(t,-1040,-690,1422,2500,'150D0C' if act else '02131F',.95,blur=168)
    c.shape(t,-80,399,695,395,INK,.47,blur=138)
    c.shape(t,-440,934,2349,352,INK,.36,blur=132)
    c.logo(t,'title-cn',107,83,352)
    c.logo(t,'title-en',112,184,200)
    c.shape(t,348,186,2,22,MILK,.46)
    c.text(t,379,197,29,'2.5.0','EN',4,tracking=2.5)
    c.shape(t,113,348,52,5,c.c)
    c.text(t,111,401,33,'01     /     WHITEOUT' if act else '02     /     SOUNDCHECK','EN',4,c.c,4.6)
    c.text(t,84,567,282,NAMES[film],align=4,tracking=15,
           extra=r'\shad3\4a&HA1&\4c&H010506&')
    c.grain(t,112,741,43,11,c.c,.82)
    c.text(t,445,742,32,'4K    /    86 s' if act else '4K    /    50 s','EN',4,MILK,2.)
    c.text(t,112,930,38,'游戏制作    baiyang0924',align=4,tracking=.97)
    c.text(t,112,987,31,'免费游玩     /     非官方虚构游戏','Text',4,c.c,1.2)
    out=cut.ART/('cover_'+film+'.ass')
    c.save_ass(out)
    cut.cube(film)
    dest=cut.RELEASE/f'失频地带-{NAMES[film]}-横屏封面.png'
    vf=cut.stock(film)+f',setpts=PTS+1/TB,ass={out.as_posix()}:fontsdir=Game/Content/Type,'\
        'zscale=matrixin=709:rangein=limited:matrix=gbr:range=full,format=gbrp,format=rgb24'
    cut.run('-ss',f'{(frame-1)/60:.6f}','-i',folder/(take+'.mp4'),'-vf',vf,
            '-an','-frames:v',1,'-update',1,dest)
    stream=cut.probe(dest)['streams'][0]
    assert (stream['width'],stream['height'],stream['pix_fmt'])==(3840,2160,'rgb24')
    print(dest,dest.stat().st_size)

if __name__=='__main__':
    os.chdir(ROOT)
    tag=sys.argv[1]
    assert re.fullmatch('[a-zA-Z0-9_]{1,24}',tag)
    takes={'bell':('peal',742),'monitor':('dispatch',297)}
    for film in sys.argv[2:] or NAMES:poster(film,Path('Runs')/tag,*takes[film])
