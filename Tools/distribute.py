"""Create self-contained archives from explicit inputs, verify CRC and every extracted byte."""
from pathlib import Path
import argparse, hashlib, os, re, zipfile

root = Path(__file__).resolve().parents[1]
os.chdir(root)
parser = argparse.ArgumentParser()
parser.add_argument('kind', choices=('game','source','demo'))
parser.add_argument('--build', default='Build')
parser.add_argument('--extract', help='verify a complete extraction to a new folder below Runs/')
args = parser.parse_args()
if not re.fullmatch('[A-Za-z0-9_]+',args.build): parser.error('Invalid build name')
if args.extract and not re.fullmatch(r'[\w\-\u4e00-\u9fff]+',args.extract): parser.error('Invalid test name')
version=re.search(r'^ProjectVersion=([0-9.]+)$',Path('Game/Config/DefaultGame.ini').read_text('utf8'),re.M)[1]
flavor={'game':'Windows','source':'源码','demo':'演示与复测'}[args.kind]
pack=Path('Release',f'失频地带-中侨校区-{version}-{flavor}.zip')
pack.parent.mkdir(exist_ok=True)
out=pack.with_suffix('.zip.partial')
items={}
def add(path,alias=None):
    f=Path(path)
    if not f.is_file() or not f.resolve().is_relative_to(root): raise ValueError(f'Input missing or not local: {f}')
    key=Path(alias or f)
    if key.is_absolute() or '..' in key.parts or key.as_posix() in items: raise ValueError(key)
    items[key.as_posix()]=f
def files(folder):
    base=Path(folder)
    if not base.is_dir(): raise FileNotFoundError(base)
    for here,dirs,paths in os.walk(base):
        dirs[:]=[d for d in sorted(dirs) if d not in ('__pycache__','Saved','.git','.work') and not d.startswith('.')]
        for name in sorted(paths):
            f=Path(here)/name
            if f.suffix.lower() not in ('.pdb','.ilk','.log','.pyc','.partial','.part','.tmp') and not name.startswith('.'): yield f
if args.kind=='game':
    base=Path('Release')/args.build/'Windows'
    for mandatory in ('启动游戏.cmd','智慧宿舍.cmd','TidefrontZQ.exe','CREDITS.txt','Notices/中侨校园原始建模资料.txt','请先阅读.txt','免费声明.txt','NOTICES.txt'):
        if not (base/mandatory).is_file(): raise FileNotFoundError(base/mandatory)
    if version not in (base/'请先阅读.txt').read_text('utf8'):raise ValueError('Unmatched package version')
    for f in files(base):
        if not f.name.startswith('Manifest_'):add(f,Path('Windows')/f.relative_to(base))
elif args.kind=='source':
    def source(path):add(path,Path('TidefrontZQ')/path)
    for d in ('Runtime','Tests','Tools','Game/Source','Game/Config','Game/Content/Field','Game/Content/FieldData',
              'Game/Content/Promenade','Game/Content/Type','Art/ambience','Art/models','Art/audio'):
        for f in files(d):source(f)
    add('SOURCE.md' if Path('SOURCE.md').is_file() else 'README.md','TidefrontZQ/README.md')
    for f in ('.gitignore','CMakeLists.txt','CREDITS.txt','Game/TidefrontZQ.uproject','Game/Build/Windows/Application.ico','Game/Content/Zhongqiao.umap',
              'Docs/智慧宿舍/智慧宿舍建模档案.html','Docs/智慧宿舍/智慧宿舍.glb',
              'Docs/campus.sha256','Docs/免费声明.txt','Docs/快速开始.txt','Docs/构建与复测.md','Docs/测试报告.md','Art/origin/LICENSE',
              'Art/origin/operation-LICENSE','Art/origin/README.md','Art/origin/Weather13.txt','Art/origin/dannzjs/license.txt',
              'Art/LICENSE.txt','Art/CREDITS.txt','Art/README.txt','Art/tree.json','Art/plan.png','Art/intact.png'):
        source(f)
    for x in ('abrams','apc-8x8','hand-grenade','mrap-4x4','rocket-launcher'):source('Art/'+x+'.glb')
else:
    for d in ('Docs/实机演示','Docs/实机图片','Docs/复测记录'):
        for f in files(d):add(f,f.relative_to('Docs'))
    for f in ('实机画廊.html','测试报告.md','快速开始.txt','构建与复测.md','campus.sha256'):add('Docs/'+f,f)
    add('CREDITS.txt')
    for f in files(Path('Release')/args.build/'Windows/Notices'):add(f,Path('Notices')/f.name)
    add(Path('Release')/args.build/'Windows/NOTICES.txt','NOTICES.txt')
if len(items)!=len(set(x.casefold() for x in items)):raise RuntimeError('Filename case conflict')
print('Writing',pack,len(items),'files',flush=True)
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,allowZip64=True,compresslevel=3) as z:
    for k,v in sorted(items.items()):z.write(v,k)
def digest(path):
    with Path(path).open('rb') as stream:return hashlib.file_digest(stream,'sha256').hexdigest()
with zipfile.ZipFile(out,'r') as z:
    bad=z.testzip()
    if bad:raise RuntimeError(f'CRC failed on {bad}')
    if args.extract:
        test=Path('Runs')/args.extract
        test.mkdir(parents=True,exist_ok=False)
        z.extractall(test)
        for k,v in items.items():
            if digest(test/k)!=digest(v): raise RuntimeError('Extracted bytes differ '+k)
        print('Verified every extracted file under',test,flush=True)
out.replace(pack)
sig=digest(pack)
pack.with_suffix('.zip.sha256').write_text(f'{sig}  {pack.name}\n',encoding='utf-8')
print('CRC PASS',len(items),'files',pack.stat().st_size,'bytes',sig)
