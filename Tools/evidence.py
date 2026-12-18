"""Collect original in-game PNGs and plain-text acceptance records. No external requests."""
from pathlib import Path
import json, os, hashlib, re, argparse, shutil, struct
root=Path(__file__).resolve().parents[1]
os.chdir(root)
p=argparse.ArgumentParser()
p.add_argument('prefix')
p.add_argument('--clips')
p.add_argument('--tour')
p.add_argument('--build',default='Build')
p.add_argument('--core',nargs=3,metavar=('CHECK','ROUNDS','LINKLOSS'))
args=p.parse_args()
for v in (args.prefix,args.clips,args.tour,args.build,*(args.core or [])):
    if v and not re.fullmatch('[a-zA-Z0-9_]+',v):p.error('Use log names only, without extension')
docs=Path('Docs')
media=docs/'实机图片'
evidence=docs/'复测记录'
media.mkdir(exist_ok=True)
evidence.mkdir(exist_ok=True)
shutil.copyfile(root/'CREDITS.txt',docs/'CREDITS.txt')
html=(root/'Tools/gallery.html').read_text('utf8')
if not args.tour:
    html=html.replace('data-tour="enabled"','data-tour="absent"')
    html=html.replace('在无界面和对局视角之间切换，看看同一组旗帜下的雨后积水与夜色。选择“校园取景”还可查看另外六处。','在同一机位切换天气，看迎新旗帜下的雨后积水、入夜亮起的路灯和覆雪的树冠。')
(docs/'实机画廊.html').write_text(html,encoding='utf8')
def room(tag):
    return Path('Runs','User_'+tag,'Saved','FieldQA',tag)
def hashfile(f):
    with f.open('rb') as stream:return hashlib.file_digest(stream,'sha256').hexdigest()
def record(tag,name):
    here=room(tag)
    text=(here/'test.txt').read_text('utf8')
    if not (here/'finished.txt').is_file() or 'finished ' not in text:raise RuntimeError('No completion '+tag)
    if re.search(r'failed=[1-9]|\bFAIL |missing=[1-9]|errors=[1-9]|flags=(?!22/22)|timed-out',text):raise RuntimeError('Rejected '+tag)
    (evidence/(name+'.txt')).write_text(text,encoding='utf8')
    print(tag,len(text.splitlines()),'records',text.count('flags=22/22'),'welcome checks')
for kind in ('scene','skylab','weather','loadouts','menus','rides','patrol','structures','roof','inspect','skyhost','link_host','link_peer','match'):
    record(args.prefix+kind,kind)
if args.core:
    for n,file in zip(('core','rounds','network'),args.core):
        r=Path('Runs',file+'.txt').read_text('utf-8-sig')
        if (n!='rounds' and 'PASS' not in r) or ('FAIL' in r) or (n=='rounds' and r.count('invalid=0')!=9):raise RuntimeError('Rejected core log '+file)
        (evidence/(n+'.txt')).write_text(r,encoding='utf8')
def copy_png(path,alias):
    with path.open('rb') as src:
        if src.read(8)!=b'\x89PNG\r\n\x1a\n':raise RuntimeError('Invalid capture '+str(path))
        src.seek(16)
        width,height=struct.unpack('>II',src.read(8))
        if width<1280 or width*9!=height*16:raise RuntimeError('Unexpected size '+str(path))
    dest=media/(alias+'.png')
    shutil.copyfile(path,dest)
    if hashfile(path)!=hashfile(dest):raise IOError('Copy mismatch '+alias)
def still(alias,kind,name):
    copy_png(room(args.prefix+kind)/(name+'.png'),alias)
for i,num in enumerate((0,8,9,4,6,1,7,5,3,2),1):
    still(f'sky{num}', 'weather', f'{i:02d}-sky{num:02d}')
for alias,kind,name in (
    ('title','scene','01-title'),('options','scene','02-options'),('deploy','scene','03-outfit'),
    ('aim','scene','05-ads'),('before','scene','07-facade'),('after','scene','09-opening'),
    ('under','roof','01-sheltered'),('exposed','roof','02-open'),('restored','roof','04-restored'),
    ('collapse','structures','04-release'),('restored-wall','structures','06-pristine'),
    ('roof-snow','roof','03-flakes'),('roles','patrol','02-faces'),('backs','patrol','01-kit'),
    ('shoulder','patrol','03-aim'),('crouch','patrol','04-crouch'),('prone','patrol','05-prone'),
    ('move','patrol','06-sprint'),('settings','menus','01-settings'),('keys','menus','02-controls'),
    ('preview','skylab','01-avenue'),('forecast','skyhost','04-resume'),
    ('round','match','02-round'),('fight','match','13-round'),('damp','match','18-round'),
    ('soldiers','scene','06-actors'),('large-map','menus','07-map'),('scores','menus','08-score'),
    ('dark','skyhost','06-lights')):
    still(alias,kind,name)
for n in range(18):
    still('gun'+str(n),'inspect',f'{n:02d}-inspect')
for n in range(4):
    for suffix,state in (('out','01-exterior'),('in','03-cabin'),('aim','04-optics'),('chase','02-drive')):
        still(f'ride{n}-{suffix}','rides',f'{n}-{state}')
if args.tour:
    walk=Path('Runs','User_'+args.tour,'Saved','Survey',args.tour)
    if not (walk/'finished.txt').is_file():raise RuntimeError('Missing tour completion')
    for name in [f'walk{i}' for i in range(10)]+['entry','square','bank','court','plaza','aerial']:
        f=walk/(name+'.png')
        with f.open('rb') as stream:
            stream.seek(16)
            if struct.unpack('>II',stream.read(8))!=(3840,2160):raise RuntimeError('Tour images must be 4K')
        copy_png(f,name)
    shutil.copyfile(walk/'timing.txt',evidence/'walk.txt')
if args.clips:
    for clip in ('weather','games'):
        tag=args.clips+clip
        record(tag,'film_'+clip)
        folder=room(tag)
        if (folder/'luma.txt').is_file():shutil.copyfile(folder/'luma.txt',evidence/('luma_'+clip+'.txt'))
    for name,clip,frame in (('season','weather',419),('flight','games',2130),('view','games',2000),('armor','games',1306),('in-game','games',442)):
        copy_png(room(args.clips+clip)/f'f{frame:05d}.png',name)
for suffix,folder in (('pictures',media),('movies',docs/'实机演示')):
    if not folder.is_dir():continue
    rows=[f'{hashfile(f)}  {f.name}\n' for f in sorted(folder.iterdir()) if f.suffix.lower() in ('.png','.mp4')]
    (evidence/(suffix+'.sha256')).write_text(''.join(rows),encoding='utf8')
    print(suffix,len(rows))
game=Path('Release',args.build,'Windows','TidefrontZQ','Binaries','Win64','TidefrontZQ-Win64-Shipping.exe')
(evidence/'game.sha256').write_text(hashfile(game)+'  '+game.name+'\n',encoding='utf8')

