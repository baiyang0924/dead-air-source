from pathlib import Path
import sys
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0,str(HERE/'site'))
DROP = ROOT/'宣传片'
DROP.mkdir(exist_ok=True)
MASTER = ROOT/'Runs/User_master/Saved/FieldQA/master'
RUSH = ROOT/'Runs'/'finishing'
RUSH.mkdir(exist_ok=True)
VOICE = HERE.parent/'voice'
SCORE = HERE.parent/'music'/'masters'
W,H=3840,2160
S=48000
N=72
FPS=30
# Track names are the numeric IDs in the recording session.
text = ['北辰，这里是指挥台。能听见吗？','收到。我们已经到了。','等等……我这边，只剩你一个信号了。','关掉定位。','听。','他们都在。','北辰，全员上线。','行动。','信号恢复。','一个都没少。','失频地带']
starts = [.56,5.07,9.12,14.14,17.30,22.30,24.16,27.05,60.14,62.07,65.63]
female = (1,3,7,9)
def take(n,group='dry'):
    return (VOICE/'tight' if n==3 else VOICE/'title' if n==11 else VOICE)/group/f'{n:02d}.wav'
def length(n):
    path=take(n)
    if path.exists():
        import soundfile
        return soundfile.info(str(path)).duration
    return [3.5,2.55,3.89,1.17,.56,1.12,2.05,.72,1.43,1.47,1.65][n-1]
def lines():
    for i,b in enumerate(starts[:-1]):
        n=i+1
        e=min(b+max(length(n)+.16,.87),starts[i+1]-.17)
        who='指挥台' if n in female else '北辰'
        if n in (1,2,3):
            hold,pre,post={1:(2.48,'北辰，这里是指挥台。','能听见吗？'),
                           2:(1.22,'收到。','我们已经到了。'),
                           3:(1.81,'等等……我这边，','只剩你一个信号了。')}[n]
            yield n,b-.045,b+hold-.015,who,pre
            yield n,b+hold,e,who,post
        else:
            yield n,b-.045,e,who,text[i]
def tosrt(t):
    m=round(t*1000)
    return '%02d:%02d:%02d,%03d'%(m//3600000,m//60000%60,m//1000%60,m%1000)
def export():
    with (DROP/'失频地带-对白.srt').open('w',encoding='utf-8-sig') as f:
        for n,(_,b,e,r,msg) in enumerate(list(lines())+[(11,starts[-1],starts[-1]+length(11),'旁白',text[-1])],1):
            f.write(f'{n}\n{tosrt(b)} --> {tosrt(e)}\n{msg}\n\n')
if __name__=='__main__':
    export()
    for n,b in enumerate(starts,1):print(n,b,round(length(n),2),round(b+length(n),2))

