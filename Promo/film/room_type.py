"""Time-coded type and vector titles for the landscape masters."""
from room_edit import *
import re,math,random
from xml.etree import ElementTree
from pathlib import Path
from fontTools.ttLib import TTFont
INK='0A1016'
MILK='FFFBF2'
CLOUD='CFD6DA'
ORANGE='FF6A32'
GOLD='FFC881'
COOL='BCEEF3'

def clock(x,srt=False):
    rate=1000 if srt else 100
    total=round(x*rate)
    n,d=divmod(total,rate);h,n=divmod(n,3600);m,s=divmod(n,60)
    return f'{h:02}:{m:02}:{s:02},{d:03}' if srt else f'{h}:{m:02}:{s:02}.{d:02}'
def bgr(c):return c[4:]+c[2:4]+c[:2]
def paint(c):return r'\1c&H'+bgr(c)+'&'
def opacity(a):return r'\1a&H'+f'{round((1-a)*255):02X}&'
def tag(x):return '{'+x+'}'
def logo_path(name,w):
    doc=ElementTree.parse(ROOT/'Promo/film'/(name+'.svg')).getroot()
    scale=w*8./float(doc.get('width'))
    for p in doc:
        path=p.get('d','')
        data=[]
        for k,x,y in re.findall(r'([ML])\s*([-+0-9.]+)[, ]+([-+0-9.]+)',path):
            data.append(f'{k.lower()} {round(float(x)*scale)} {round(float(y)*scale)}')
        assert len(data)>2
        yield p.get('fill')[1:], ' '.join(data)

class Titles:
    def __init__(self,film):
        self.film=film
        self.c=GOLD if self.film=='home' else ORANGE
        self.length=SECONDS[film]
        self.s=[]
        self.check={'Body':set(),'Text':set(),'EN':set()}
    def line(self,a,b,s,style='Body',z=4):
        if b<=a:return
        self.s.append(f'Dialogue: {z},{clock(a)},{clock(b)},{style},,0,0,0,,{s}')
    def text(self,t,x,y,size,word,style='Body',align=5,tint=MILK,tracking=.4,fade=(160,140),extra='',z=5):
        self.check[style].update(word)
        code=fr'\an{align}\pos({x},{y})\fs{size}\fsp{tracking}\fad({fade[0]},{fade[1]})'+paint(tint)+extra
        self.line(*t,tag(code)+word,style,z)
    def shape(self,t,x,y,w,h,c,alpha=1.,blur=0.,fade=(160,150),z=1,extra=''):
        q=fr'\an7\pos({x},{y})\p1\bord0\shad0\blur{blur}\fad({fade[0]},{fade[1]})'
        self.line(*t,tag(q+paint(c)+opacity(alpha)+extra)+f'm 0 0 l {w} 0 {w} {h} 0 {h}',z=z)
    def logo(self,t,name,x,y,w,shade=None,fade=(280,300),z=6,extra=''):
        for tone,sign in logo_path(name,w):
            q=fr'\pos({x},{y})\an7\p4\bord0\shad0\fad({fade[0]},{fade[1]})'
            self.line(*t,tag(q+paint(shade or tone)+extra)+sign,z=z)
    def grain(self,t,x,y,count,seed,c,scale=1.):
        r=random.Random(seed)
        path=[]
        for i in range(count):
            u=(i/count-.5)*2
            h=round(2+r.uniform(2,32)*math.exp(-u*u*5.)*scale)
            x0=i*7
            path.append(f'm {x0} {34-h} l {x0+3} {34-h} {x0+3} {34+h} {x0} {34+h}')
        self.line(*t,tag(fr'\pos({x},{y-34})\an7\p1\bord0\shad0\fad(216,176)'+paint(c))+' '.join(path),z=4)
    def dialogue(self):
        words=WORDS[self.film]
        for a,i,start,end,d,line,g in words:
            t=a-.047,a+d
            if self.film=='echo' and i in (12,14,17,18,19,20):
                tint=COOL
            else:tint=MILK
            self.text(t,960,947,52,line,align=5,tint=tint,tracking=1.2,fade=(65,98),z=9,
                      extra=r'\bord1.35\3a&H67&\3c&H080A0B&\shad2.8\4a&H56&\blur0.65')
        if self.film=='echo':
            self.text((TAPS[0]-.01,TAPS[1]+.87),960,945,43,'［两声轻敲］','Text',
                tint=COOL,tracking=2.3,fade=(65,142),z=9,extra=r'\bord1.1\shad2.7\blur0.55')
            for j,t in enumerate(TAPS):
                self.shape((t,t+.26),940+j*23,895,14,3,COOL,fade=(19,165),z=8)
    def stamp(self,a,b,words,flip=False):
        t=a,b
        # A narrow identifying mark leaves the centre and game HUD clear.
        w=216+len(words)*26
        x=1825-w if flip else 91
        self.shape(t,x,66,w,51,INK,.67,fade=(110,125),z=2)
        self.shape(t,x,66,4,51,self.c,1,fade=(110,135),z=3)
        self.logo(t,'title-en',x+24,83,132,fade=(130,150))
        self.shape(t,x+175,82,1,20,CLOUD,.58,z=3)
        self.text(t,x+194,91,27,words,'Text',4,tracking=.3,fade=(150,160))
    def endcard(self):
        home=self.film=='home';s=self.length-3.5;end=self.length
        t=s,end
        self.shape(t,0,0,1920,1080,'0B121B' if home else '05090D',.857 if home else .915,fade=(215,0),z=4)
        for i,h in enumerate([3,7,14,8,4]):
            self.shape(t,948+i*6,157-h,3,h*2,self.c,.91,fade=(340,280),z=5)
        tag1='校园漫游     /     F6   智慧宿舍' if home else '游戏剧情短片      /      余  响'
        self.text((s+.09,end),960,215,33,tag1,'Body',5,self.c,2.6,(217,270),z=6)
        self.logo((s+.065,end),'title-cn',500,297,920,fade=(240,270))
        self.logo((s+.14,end),'title-en',739,556,442,fade=(280,260))
        self.shape(t,919,666,82,4,self.c,.95,fade=(248,343),z=5)
        self.text((s+.21,end),960,739,44,'游戏制作   baiyang0924',tracking=1.25,fade=(175,282),z=7)
        self.text((s+.22,end),960,806,39,'免费游玩，请勿购买或转售','Text',tint=self.c,tracking=1.6,fade=(179,245),z=7)
        self.text((s+.28,end),960,873,31,'github.com/baiyang0924/dead-air','EN',tracking=1.1,fade=(208,226),z=7)
        self.text((s+.23,end),960,986,26,'个人制作的虚构游戏    /    非校方作品    /    含 AI 合成配音    /    2.4.0',
                  'Text',tint=CLOUD,tracking=.8,fade=(225,220),z=7)
    def letter(self):
        t=.05,3.90
        self.shape(t,0,0,1920,1080,'18130F',.32,fade=(340,460))
        self.grain((.14,3.8),841,351,35,251,GOLD,.82)
        self.text((.24,3.80),967,487,151,'回寝',tracking=19.4,fade=(362,409),
            extra=r'\bord0\shad3.5\blur0.6\4a&H8A&\fscx98\fscy98\t(0,3660,\fscx104\fscy104)')
        self.text((.43,3.78),960,633,35,'中侨校区   /   智慧宿舍','Text',tint=MILK,tracking=4.15,fade=(360,424))
        self.stamp(4.30,11.13,'实机漫游')
        self.stamp(25.91,30.30,'四人间')
        self.stamp(40.06,43.28,'阳台')
        self.text((.25,3.6),960,756,27,'一条发给妈妈的语音','Text',tint=GOLD,tracking=1.7,fade=(370,364))
    def radio(self):
        self.stamp(.13,7.85,'引擎剧情')
        self.stamp(10.64,14.89,'对局实机')
        self.stamp(15.28,18.36,'实机预设操作',True)
        self.stamp(18.65,24.37,'实机跟拍')
        self.stamp(24.60,28.43,'实机慢放')
        self.stamp(30.09,33.95,'实机慢放')
        self.stamp(36.30,41.33,'引擎剧情')
        # The last clean image before the receiver loses lock.
        self.shape((8.,10.5),0,0,1920,1080,'070D15',.43,fade=(160,154))
        self.text((8.04,10.47),968,491,161,'余响',tracking=23.0,fade=(148,184),
                  extra=r'\bord0\shad4\4a&H81&\fscx105\fscy105\t(0,2260,\fscx99\fscy99)')
        self.shape((8.18,10.45),921,623,78,5,ORANGE,fade=(200,162),z=6)
        self.text((8.14,10.47),961,698,29,'D E A D   A I R     /     2.4.0','EN',tracking=3.1,fade=(179,167))
        # A brief receiver trace collapses into silence.
        r=random.Random(43)
        for i in range(14):
            t=(35.43+i/30,35.43+(i+1)/30)
            cmds=[]
            for j in range(116):
                h=max(1,round((16-i)**1.5*r.uniform(.03,1.1)*math.exp(-((j-58)/29)**2)))
                x=j*6
                cmds.append(f'm {x} {92-h} l {x+3} {92-h} {x+3} {92+h} {x} {92+h}')
            self.line(*t,tag(r'\pos(612,448)\an7\p1\bord0\shad0'+paint(COOL)+opacity((15-i)/17))+' '.join(cmds),z=8)
        for j in range(9):
            pos=r.randrange(70,1010)
            self.shape((35.44+j*.008,35.53+j*.018),r.randrange(0,1200),pos,r.randrange(76,970),r.randint(1,5),COOL,
                       r.uniform(.054,.26),fade=(0,25),z=7)
    def export(self,dest):
        # Soft falloff behind subtitles for sunlit ground.
        self.shape((0,self.length-3.5),-180,919,2280,355,INK,.27,blur=134,fade=(298,150),z=0)
        if self.film=='home':self.letter()
        else:self.radio()
        self.dialogue()
        self.endcard()
        self.save_ass(dest/(self.film+'.ass'))
        self.save_srt(dest)
    def save_ass(self,path):
        names={'Body':'Heading','Text':'Interface','EN':'Medium'}
        for key,chars in self.check.items():
            font=TTFont(str(ROOT/'Game/Content/Type'/(names[key]+'.ttf')))
            assert not [c for c in chars if ord(c) not in font.getBestCmap()],(key,chars)
        header="""[Script Info]
ScriptType: v4.00+
WrapStyle: 2
PlayResX: 1920
PlayResY: 1080
ScaledBorderAndShadow: yes
YCbCr Matrix: TV.709
[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Body,Shore Heading,52,&H00F8F9FC,&H00FFFFFF,&H67070A0B,&H74060709,0,0,0,0,100,100,0,0,1,0,0,5,0,0,0,1
Style: Text,Shore Interface,31,&H00F6F9FA,&H00FFFFFF,&H450B0C0D,&H8908090C,0,0,0,0,100,100,0,0,1,0,0,5,0,0,0,1
Style: EN,Campus Medium,27,&H00F9F4EE,&H00FFFFFF,&H690C100F,&H8B050607,0,0,0,0,100,100,1.6,0,1,0,0,5,0,0,0,1
[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""
        path.parent.mkdir(exist_ok=True,parents=True)
        path.write_text(header+'\n'.join(self.s)+'\n','utf-8')
    def save_srt(self,dest):
        srt=[]
        for a,i,lo,hi,d,words,g in WORDS[self.film]:
            srt.append((a-.047,a+d,words))
        if self.film=='echo':srt.append((TAPS[0]-.01,TAPS[1]+.87,'［两声轻敲］'))
        srt.sort()
        assert all(x[1]<=y[0] for x,y in zip(srt,srt[1:]))
        data='\n\n'.join(f'{i}\n{clock(a,True)} --> {clock(b,True)}\n{line}' for i,(a,b,line) in enumerate(srt,1))
        (dest/(self.film+'.srt')).write_text(data+'\n','utf-8-sig')
        print(self.film,len(self.s),'events',len(srt),'subtitles')
if __name__=='__main__':
    for f in NAMES:Titles(f).export(ROOT/'Runs/graphics240')
