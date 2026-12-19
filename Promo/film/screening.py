"""Local screening page and a verified, film-only offline handoff."""
from room_edit import ROOT,NAMES
import json,re,os,hashlib,zipfile
from argparse import ArgumentParser

OUT=ROOT/'宣传片'
THEATRE='2.4.0-放映厅.html'
COPY='2.4.0-发布文案.txt'
PACK=ROOT/'Release/失频地带-中侨校区-2.4.0-宣传片.zip'
SPECS=[
    dict(title='回寝',episode='01',fps=60,duration=60,sub='智慧宿舍漫游',quote='妈，我到啦。',
         desc='从电子门锁到靠窗的书桌，跟着一条给妈妈的语音，让她也看看新宿舍。',
         marks=[[0,'到楼下了'],[11,'开门'],[20,'独立卫浴'],[26,'四人间'],[34,'靠窗书桌'],[40,'阳台'],[52.5,'傍晚']]),
    dict(title='余响',episode='02',fps=30,duration=48,sub='引擎剧情与实机',quote='要是又断了呢？',
         desc='话音被干扰声盖过，北辰想起通话前的约定。戴上耳机，听听房间里传来的声音。',
         marks=[[0,'通话'],[8,'钟面'],[10.5,'对局'],[15,'实机操作'],[21.5,'弹舱'],[24.5,'屋顶'],[30,'钟楼'],[36,'回音']])]
PAGE="""<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="dark">
<title>失频地带 2.4.0 · 放映厅</title>
<style>
*{box-sizing:border-box}body{margin:0;color:#f6f5ef;background:#0c1014;font-family:"Segoe UI","Microsoft YaHei UI",sans-serif;--color:#f9c378;--ink:#211a11}
body.echo{--color:#ff8555;--ink:#230f09}
button,a{font:inherit;cursor:pointer;color:inherit;text-decoration:none;transition:background .18s,color .18s}
button{border:0;background:none;padding:0;text-align:left}
button:focus-visible,a:focus-visible,video:focus-visible{outline:2px solid var(--color);outline-offset:3px}
a:hover,button:hover{color:var(--color)}
header,aside,section{min-width:0}main{width:min(94%,1600px);margin:auto;padding:0 1rem 28px}
header{display:flex;align-items:center;gap:20px;padding:clamp(22px,4vh,42px) 0}
header svg{display:block;width:142px;height:auto}header b{font-size:13px;letter-spacing:.18em;border-left:1px solid #414548;padding:3px 0 3px 20px}
small,.small{font-size:12px;letter-spacing:.09em;color:#a6b2bc}
header span{margin-left:auto;display:flex;align-items:center;gap:13px;font-family:Consolas,monospace}
.signal{display:flex;gap:4px;align-items:center;height:20px}.signal i{display:block;width:3px;height:5px;background:var(--color)}
.signal i:nth-child(2n){height:13px}.signal i:nth-child(3){height:19px}
.layout{display:grid;grid-template-columns:minmax(0,1fr) clamp(278px,24vw,358px);gap:clamp(24px,2.7vw,52px)}
.stage{position:relative;background:#020406}
#watch{position:absolute;inset:0;display:grid;place-items:center}
#watch[hidden]{display:none}
#watch:before{content:"";display:block;width:clamp(51px,6vw,80px);aspect-ratio:1;background:#0c131b99;border:1px solid #fff9;border-radius:50%;backdrop-filter:blur(7px);transition:transform .18s}
#watch:after{content:"";position:absolute;width:clamp(15px,1.55vw,22px);aspect-ratio: .85;background:#fff9ec;clip-path:polygon(4% 0,100% 50%,4% 100%);transform:translateX(10%)}
#watch:hover:before{transform:scale(1.06);border-color:var(--color)}
#watch:hover:after{background:var(--color)}
video{width:100%;aspect-ratio:16/9;display:block;background:#020406;object-fit:contain}
.controls{display:flex;align-items:center;gap:16px;padding:12px 0;border-bottom:1px solid #2a323a}
#clock{font:14px Consolas,monospace;font-variant-numeric:tabular-nums;color:var(--color);white-space:nowrap}
.controls div{display:flex;margin-left:auto}
.controls button{font-size:13px;padding:7px 12px;color:#c8ced1;background:#141d23}
.controls button[aria-pressed=true]{color:var(--ink);background:var(--color)}
.chapters{display:flex;flex-wrap:wrap;gap:10px 20px;margin:18px 0 0}
.chapters button{display:flex;flex-direction:column;gap:5px;font-size:14px;color:#c0c5c7;position:relative}
.chapters button span{font:12px Consolas,monospace;color:#81909d}
.chapters button[aria-current=true],.chapters button:hover,.chapters button[aria-current=true] span{color:var(--color)}
.playlist{display:grid;gap:7px}aside h2,aside p{margin:0}
.playlist button{display:grid;grid-template-columns:72px 1fr auto;gap:13px;align-items:center;padding:12px 14px;border-left:3px solid transparent;background:#161d22}
.playlist button[aria-current=true]{border-color:var(--color);background:#243039}
.playlist button[aria-current=true] strong{color:var(--color)}
.playlist img{width:72px;height:52px;object-fit:cover;object-position:right}
.playlist strong,.playlist small{display:block;white-space:nowrap}.playlist small{margin-top:5px;font-size:11px;letter-spacing:.01em}
.playlist em{font:13px Consolas,monospace;color:#a5b3be}
.lead{margin:29px 0 12px;font-size:12px;color:var(--color);letter-spacing:.14em;font-weight:600}
#quote{font-size:clamp(24px,2.14vw,36px);letter-spacing:.01em;line-height:1.32}
#desc{margin:12px 0 20px;line-height:1.78;font-size:14px;color:#bdc8ce}
.assets{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
.assets a{padding:10px 12px;background:#1c262e;font-size:13px;text-align:center}
.assets a:first-child{color:var(--ink);background:var(--color);font-weight:700}
.assets a:hover{filter:brightness(1.12)}
#copy{margin:16px 0 0;border-bottom:1px solid #687984;font-size:14px;padding-bottom:4px}
#note{display:block;font-size:12px;color:var(--color);margin-top:8px}
details{font-size:13px;color:#bcc7cf;margin-top:14px}summary{cursor:pointer}
#caption{white-space:pre-wrap;word-break:break-word;line-height:1.75;margin:12px 0}
footer{border-top:1px solid #2c3339;padding:20px 0 0;margin-top:32px;display:flex;gap:10px 18px;align-items:center;flex-wrap:wrap;color:#95a1ac;font-size:12px;line-height:1.65}
footer b{color:#dee3e6}footer a{margin-left:auto}
#error{background:#2c1c12;color:#ffc198;padding:14px;font-size:14px;line-height:1.6;margin:0}
@media(max-width:1040px){.layout{grid-template-columns:1fr}.playlist{grid-template-columns:1fr 1fr}.chapters{gap:9px 16px}main{max-width:910px}}
@media(max-width:580px){main{width:100%;padding:0 15px 25px}header{gap:12px}header svg{width:105px}
header b{font-size:12px;padding-left:14px}header small{display:none}.controls{gap:10px}
.controls button{font-size:12px;padding:6px 9px}.controls .small{display:none}.playlist img{display:none}
.playlist button{grid-template-columns:minmax(0,1fr) auto;gap:4px;padding:11px 9px}
.playlist em{font-size:11px}.chapters{display:grid;grid-template-columns:repeat(4,1fr);gap:12px}
.chapters button{font-size:13px}.lead{margin-top:21px}footer{display:block}footer>*{display:block;margin:5px 0}footer a{margin-top:14px}}
</style></head>
<body><main>
<header><div aria-label="失频地带" role="img">$WORDMARK</div><b>放映厅</b><span><small>DEAD AIR　/　2.4.0</small><span class="signal"><i></i><i></i><i></i><i></i><i></i></span></span></header>
<div class="layout"><section aria-label="播放区">
<div class="stage"><video id="v" playsinline preload="metadata" aria-label="短片播放"></video><button id="watch" aria-label="播放"></button></div>
<p hidden id="error">无法播放。请先将整个宣传片包解压到同一个文件夹，或切到 720p 预览。也可以用本地播放器打开右侧的 4K 原片。</p>
<div class="controls"><span id="clock"></span><span class="small" id="scene"></span><div><button data-size="720p预览">720p 预览</button><button data-size="4K">4K 原片</button></div></div>
<nav class="chapters" id="chapters" aria-label="跳到片段"></nav></section>
<aside><nav class="playlist" aria-label="影片列表" id="list"></nav>
<div class="lead" id="lead"></div>
<h2 id="quote"></h2><p id="desc"></p>
<div class="assets"><a download id="master">保存 4K 原片</a><a download id="poster">横屏封面</a><a download id="srt">字幕</a></div>
<button id="copy">复制抖音文案</button><span id="note" role="status"></span>
<details id="detail"><summary>阅读文案</summary><div id="caption"></div></details>
</aside></div>
<footer><b>游戏制作　baiyang0924</b><span>免费游玩，请勿购买或转售。</span><span>个人制作的虚构游戏，非校方作品。含 AI 合成配音。</span><a href="CREDITS.txt" target="_blank" rel="noopener">完整制作名单 ↗</a></footer></main>
<script>
const films=$FILMS;
const $=id=>document.getElementById(id),v=$('v'),options=[...document.querySelectorAll('[data-size]')];
let current=-1,quality='720p预览',stamp=-1,pending=0,playNext=false;
const filename=(film,suffix)=>'失频地带-'+film.title+'-'+suffix;
const clock=s=>String(Math.floor(s/60)).padStart(2,'0')+':'+String(Math.floor(s%60)).padStart(2,'0');
function refresh(){
    const film=films[current],t=v.currentTime||0;
    $('clock').textContent=clock(t)+' / '+clock(film.duration);
    const i=film.marks.reduce((a,[sec],j)=>sec<=t+.001?j:a,0);
    if(stamp!==i){
        stamp=i;
        $('scene').textContent=film.marks[i][1];
        [...$('chapters').children].forEach((b,n)=>b.setAttribute('aria-current',String(n===i)));
    }
}
function load(at,resume){
    $('error').hidden=true;
    const film=films[current];pending=at;playNext=resume;
    options.forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.size===quality)));
    v.pause();v.controls=$('watch').hidden=resume||at>0;
    v.poster=filename(film,'横屏封面.png');v.src=filename(film,quality+'.mp4');v.load();
}
v.onloadedmetadata=()=>{if(pending>0)v.currentTime=pending;pending=0;if(playNext)v.play().catch(()=>{});playNext=false;refresh()};
$('watch').onclick=()=>v.play().catch(()=>{});
v.onplay=()=>{v.controls=$('watch').hidden=true};
v.onloadeddata=refresh;v.ontimeupdate=refresh;v.onseeked=refresh;
v.onerror=()=>{$('error').hidden=false;$('watch').hidden=true};
options.forEach(b=>b.onclick=()=>{if(quality===b.dataset.size)return;quality=b.dataset.size;load(v.currentTime,!v.paused)});
function choose(i){
    if(current===i)return;
    current=i;stamp=-1;
    document.body.classList.toggle('echo',i===1);
    const film=films[i];
    [...$('list').children].forEach((b,n)=>b.setAttribute('aria-current',String(n===i)));
    $('lead').textContent='《'+film.title+'》  /  4K  '+film.fps+' 帧';
    $('quote').textContent=film.quote;
    $('desc').textContent=film.desc;
    $('master').href=filename(film,'4K.mp4');
    $('poster').href=filename(film,'横屏封面.png');
    $('srt').href=filename(film,'对白.srt');
    $('note').textContent='';$('caption').textContent=film.post;
    $('detail').open=false;
    $('chapters').replaceChildren(...film.marks.map(([s,word])=>{
        const b=document.createElement('button'),m=document.createElement('span');
        m.textContent=clock(s);b.append(m,word);
        b.onclick=()=>{v.currentTime=s;v.play().catch(()=>{})};return b;
    }));
    load(0,false);refresh();
}
films.forEach((film,i)=>{
    const b=document.createElement('button');
    b.innerHTML='<img alt="" src="'+filename(film,'横屏封面.png')+'"><div><strong>'+film.title+'</strong><small>'+film.sub+'</small></div><em>'+clock(film.duration)+'</em>';
    b.onclick=()=>choose(i);$('list').append(b);
});
$('copy').onclick=async()=>{
    try{await navigator.clipboard.writeText(films[current].post);$('note').textContent='文案已复制'}
    catch{ $('detail').open=true;const r=document.createRange();r.selectNodeContents($('caption'));const sel=window.getSelection();sel.removeAllRanges();sel.addRange(r);$('note').textContent='文案已选中，请手动复制' }
};
choose(location.hash==='#echo'?1:0);
</script></body></html>"""

def page():
    mark=(ROOT/'Promo/film/title-cn.svg').read_text('utf-8')
    cards=(OUT/COPY).read_text('utf-8-sig').strip()
    text=re.split(r'^0[12] 《[^\n]*\n',cards,flags=re.M)
    assert len(text)==3
    for data,segment in zip(SPECS,text[1:]):
        data['post']=segment.strip()
        assert data['title'] in segment and 'baiyang0924' in segment and '免费' in segment
    (OUT/THEATRE).write_text(PAGE.replace('$WORDMARK',mark).replace('$FILMS',
        json.dumps(SPECS,ensure_ascii=False).replace('<',r'\u003c'))+'\n',encoding='utf8',newline='\n')
    print(OUT/THEATRE,flush=True)

def pack():
    files=[THEATRE,COPY,'CREDITS.txt']+['失频地带-'+n+'-'+s for n in NAMES.values()
        for s in ('4K.mp4','720p预览.mp4','对白.srt','横屏封面.png')]
    entries={}
    def digest(f):return hashlib.file_digest(f,'sha256').hexdigest()
    for name in files:
        p=OUT/name
        assert p.is_file() and not p.is_symlink()
        with p.open('rb') as f:entries[name]=digest(f)
    temp=PACK.with_suffix('.zip.partial')
    with zipfile.ZipFile(temp,'w',allowZip64=True) as z:
        for name in files:z.write(OUT/name,'宣传片/'+name)
        z.writestr('宣传片/SHA256SUMS.txt',''.join(f'{h}  {p}\n' for p,h in entries.items()))
    with zipfile.ZipFile(temp,'r') as z:
        assert len(z.namelist())==len(entries)+1
        for name,expected in entries.items():
            with z.open('宣传片/'+name) as f:assert expected==digest(f)
        assert len(z.read('宣传片/SHA256SUMS.txt').decode('utf8').splitlines())==len(entries)
    os.replace(temp,PACK)
    with PACK.open('rb') as f:print('PASS',PACK,PACK.stat().st_size,digest(f))

if __name__=='__main__':
    parser=ArgumentParser()
    parser.add_argument('--pack',action='store_true')
    args=parser.parse_args()
    page()
    if args.pack:pack()
