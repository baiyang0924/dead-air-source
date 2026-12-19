"""Kinetic type for 白昼 and 试音. All geometry is vector, at two screen pixels per unit."""
from room_type import Titles as Lettering,clock,INK,MILK,CLOUD,ORANGE,COOL,GOLD,tag,paint,opacity
from bell_edit import ROOT,SECONDS,CUES,REMOTE,NAMES
import random,math

class Titles(Lettering):
    def __init__(self,film):
        self.film=film
        self.c=ORANGE if film=='bell' else '84E6DA'
        self.length=SECONDS[film]
        self.s=[]
        self.check={'Body':set(),'Text':set(),'EN':set()}

    def scratches(self,a,scale=1.):
        r=random.Random(round(a*6000))
        for _ in range(27):
            t=a+r.uniform(-.082,.058)
            y=r.randint(110,1021)
            self.shape((t,t+.065),r.randrange(0,1821),y,r.randrange(41,923),r.randint(1,5),
                       r.choice([MILK,ORANGE,COOL,INK]),r.uniform(.05,.31)*scale,fade=(0,34),z=4)

    def trace(self,start,end,x,y,width,height,seed):
        # Short engraved waveform. White playhead crosses the orange trace.
        q=random.Random(seed)
        for i in range(width//6):
            u=i*6./width
            t=start+(end-start-.47)*u
            a=max(1,round((.16+q.random()**1.6)*height*(.24+math.cos(u*9.4+1.85)**4)))
            self.shape((t,end),x+i*6,y-a,3,a*2,self.c,.89,fade=(6,198),z=5)
            self.shape((t,min(t+.185,end)),x+i*6,y-a-3,3,a*2+6,MILK,.95,fade=(0,163),z=6)

    def subtitles(self,dest):
        cues=[]
        for a,i,d,line,_ in CUES[self.film]:
            t=a-.049,a+d
            self.shape(t,259,889,1402,205,'010912',.41,blur=101,fade=(94,111))
            self.text(t,961,947,53,line,'Body',5,COOL if i in REMOTE else MILK,1.15,(63,87),
                extra=r'\bord1.24\3a&H44&\3c&H090B0F&\shad2.4\4a&H4A&\blur0.64',z=10)
            cues.append((*t,line))
        if self.film=='bell':
            cues.extend([(11.99,12.65,'［钟声］'),(81.97,82.413,'［录音回放］')])
        else:cues.extend([(31.34,32.66,'［轻敲键盘］'),(38.83,39.21,'［空格键声］')])
        cues.sort()
        assert all(x[1]<=y[0] for x,y in zip(cues,cues[1:]))
        data='\n\n'.join(f'{i}\n{clock(a,True)} --> {clock(b,True)}\n{line}' for i,(a,b,line) in enumerate(cues,1))
        (dest/(self.film+'.srt')).write_text(data+'\n','utf-8-sig')

    def chapter(self,a,b,num,words,gloss):
        t=a,b
        self.shape(t,-246,547,928,704,'061015',.65,blur=188,fade=(196,265))
        self.shape(t,98,766,54,5,self.c,.98,fade=(88,249))
        self.text(t,99,710,28,num+'    /    '+gloss,'EN',4,self.c,4.2,(142,206))
        self.text((a+.078,b),92,850,109,words,align=4,tracking=12.,fade=(191,210),extra=r'\blur0.6\shad2.1\4a&H96&')
        self.trace(a+.014,b,171,767,204,13,len(num)+int(a*31))

    def endcard(self):
        s=self.length-3.5
        action=self.film=='bell'
        t=s,self.length
        self.shape(t,0,0,1920,1080,'080D14' if action else '04151B',.917,fade=(111,0),z=2)
        self.trace(s+.16,self.length-.05,817,122,291,19,21)
        self.text((s+.11,t[1]),960,208,34,'白昼    /    首页按 F7  观看破坏演示' if action else '试音    /    首页按 F6  进入智慧宿舍',
                  'Body',5,self.c,2.42,(194,204),z=6)
        for k,(x,colour) in enumerate([(483,ORANGE),(504,COOL)]):
            self.logo((s,s+.115+k*.049),'title-cn',x,290,938,colour,(9,79),z=5,extra=opacity(.6))
        self.logo((s+.046,t[1]),'title-cn',491,287,938,fade=(131,219),z=7)
        self.logo((s+.147,t[1]),'title-en',749,551,422,fade=(241,233),z=7)
        self.shape(t,904,653,112,3,self.c,.91,fade=(203,229),z=5)
        self.text((s+.15,t[1]),960,718,46,'游戏制作   baiyang0924',tracking=1.51,fade=(178,225),z=7)
        self.text((s+.21,t[1]),960,796,39,'免费游玩，请勿购买或转售','Text',tint=self.c,tracking=1.15,fade=(184,236),z=7)
        self.text((s+.26,t[1]),960,873,31,'github.com/baiyang0924/dead-air','EN',tracking=1.2,fade=(196,219),z=7)
        self.text((s+.29,t[1]),960,983,27,'个人制作的虚构游戏     /     非校方作品     /     含 AI 合成配音     /     2.5.0',
                  'Text',tint=CLOUD,tracking=.81,fade=(202,210),z=7)

    def export(self,dest):
        dest.mkdir(parents=True,exist_ok=True)
        action=self.film=='bell'
        if action:
            self.scratches(1.292,.86)
            self.scratches(40.70,.72)
            self.scratches(81.55,.46)
            self.chapter(7.47,10.39,'01','钟楼','THE BELL')
            self.chapter(39.949,42.68,'02','白昼','WHITEOUT')
            self.stamp(12.80,16.17,'实机操作   /   空中支援')
            self.stamp(42.83,46.16,'实机操作   /   白昼')
            self.trace(11.43,12.67,808,918,312,30,76)
            self.trace(81.472,82.47,808,854,312,30,76)
            # Keep the flash, silhouettes and collapsing facades free of captions.
            spans=[(.0,12.58),(16.38,42.49),(46.44,82.26)]
        else:
            self.chapter(.03,2.42,'02','试音','SOUNDCHECK')
            self.stamp(8.57,12.92,'装备近景')
            self.stamp(16.39,22.04,'实机操作   /   停步和开镜')
            self.stamp(25.53,31.34,'智慧宿舍')
            self.trace(31.29,32.81,814,903,292,17,57)
            spans=[(.03,8.34),(13.1,16.17),(22.35,25.21),(31.49,46.32)]
        for interval in spans:
            self.shape(interval,65,54,247,46,INK,.57,fade=(112,142),z=2)
            self.shape(interval,65,54,3,46,self.c,.89,fade=(99,133),z=3)
            self.text(interval,86,77,24,'失频地带   /   游戏画面','Text',4,MILK,1.,(117,132),z=6)
        self.endcard()
        self.subtitles(dest)
        self.save_ass(dest/(self.film+'.ass'))
        print(self.film,len(self.s),'events')
if __name__=='__main__':
    for k in NAMES:Titles(k).export(ROOT/'Runs/graphics250')
