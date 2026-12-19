"""Render the alternate sunset title frame from the game's fallout pass."""
from pathlib import Path
import argparse,os
from bell_type import Titles, MILK, INK, ORANGE, GOLD
from bell_edit import ROOT
import residence_cut as cut

def design(style):
    t=(0,8)
    c=Titles('bell')
    # All title cues share the same 1920 x 1080 design grid as the film.
    # Leave the fire, horizon and rolling centre column uncovered.
    c.shape(t,-550,911,3140,585,'0C1016',.92,blur=131)
    c.shape(t,-550,595,1094,982,'111219',.85,blur=187)
    c.shape(t,-250,-205,905,371,'131315',.74,blur=138)
    c.shape(t,1250,-228,996,373,'0A1019',.63,blur=149)
    c.shape(t,-92,986,2160,160,'0E1015',.36,blur=65)
    c.logo(t,'title-cn',84,66,317)
    c.logo(t,'title-en',89,157,182)
    c.text(t,1834,98,30,'2.5.0    /    4K','EN',6,MILK,2.3)
    c.shape(t,1811,135,24,4,ORANGE)
    c.text(t,1834,946,35,'游戏制作   baiyang0924','Body',6,MILK,.87)
    c.text(t,1831,999,28,'免费游玩   /   非官方虚构游戏','Text',6,GOLD,1.14)
    if style=='horizon':
        c.text(t,59,775,236,'白昼',align=4,tracking=9,
               extra=r'\shad3\4a&HB0&\4c&H040709&')
        c.grain(t,92,951,27,7,ORANGE,.95)
        c.text(t,316,951,29,'WHITEOUT','EN',4,MILK,7.1)
    elif style=='call':
        c.shape(t,61,681,619,263,INK,.58,blur=79)
        c.shape(t,89,640,66,5,ORANGE)
        c.text(t,91,706,35,'白昼    /    WHITEOUT','Body',4,GOLD,3.5)
        c.text(t,84,824,95,'天怎么又亮了？','Body',4,MILK,2.,
               extra=r'\shad3\4a&H99&\4c&H040709&')
        c.grain(t,91,953,54,1,ORANGE,1.01)
        c.shape(t,495,953,91,2,MILK,.64)
    else:
        c.shape(t,91,597,50,4,ORANGE)
        c.text(t,91,658,39,'天怎么又亮了？','Body',4,GOLD,4.7)
        c.text(t,62,814,232,'白昼',align=4,tracking=14,
               extra=r'\shad3\4a&HB0&\4c&H040709&')
        c.text(t,91,989,30,'WHITEOUT','EN',4,MILK,9.2)
        c.grain(t,363,989,26,9,ORANGE,.72)
    return c

def render(folder, n, style, proof=False):
    cut.select_profile('bell')
    cut.ART.mkdir(parents=True,exist_ok=True)
    src=folder/f'f{n:04}.png'
    ass=cut.ART/f'dusk_{style}.ass'
    design(style).save_ass(ass)
    source=cut.probe(src)['streams'][0]
    w,h=source['width'],source['height']
    if not proof:assert (w,h)==(3840,2160)
    assert w*9==16*h
    vf='setpts=PTS+1/TB,scale=in_range=full:out_range=limited:out_color_matrix=bt709,format=yuv444p,'\
        f'ass={ass.as_posix()}:fontsdir=Game/Content/Type,'\
        'zscale=matrixin=709:rangein=limited:matrix=gbr:range=full,format=gbrp,format=rgb24'
    out=(cut.ART/f'dusk_{style}_{n}.png' if proof else cut.RELEASE/'失频地带-白昼-暮色备选封面.png')
    cut.run('-i',src,'-vf',vf,'-frames:v',1,'-update',1,out)
    stream=cut.probe(out)['streams'][0]
    assert (stream['width'],stream['height'],stream['pix_fmt'])==(w,h,'rgb24')
    print(n,style,out,out.stat().st_size,flush=True)

if __name__=='__main__':
    os.chdir(ROOT)
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    parser.add_argument('--proof',action='store_true')
    args=parser.parse_args()
    if args.proof:
        for style in ['horizon','call','echo']:
            for n in [990,1060,1151]:
                render(args.folder,n,style,True)
    else:
        render(args.folder,990,'echo')
