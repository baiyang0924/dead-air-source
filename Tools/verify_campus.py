"""Compare the UE campus with the local Weather13 project or signed-off hashes."""
from pathlib import Path
import os,sys,hashlib
from concurrent.futures import ThreadPoolExecutor
root=Path(__file__).resolve().parents[1]
default=Path(os.environ.get("TF_WEATHER","F:/ZQStudio/Weather13"))/"ZQView/Content"
original=Path(sys.argv[1] if len(sys.argv)>1 else os.environ.get('CAMPUS_ORIGINAL',default))
copy=root/'Game/Content'
reference=root/'Docs/campus.sha256'
def paths(p):
    return {'Zhongqiao.umap'}|{q.relative_to(p).as_posix() for q in (p/'Promenade').rglob('*') if q.is_file()}
if not reference.is_file():raise SystemExit('Missing reference hashes')
expected={k:v for v,k in (line.split('  ',1) for line in reference.read_text('utf8').splitlines())}
def compare(p):
    active=paths(p)
    if set(expected)!=active:raise RuntimeError(f'Missing {expected.keys()-active}, additional {active-expected.keys()} in {p}')
    def digest(k):
        with (p/k).open('rb') as stream:
            if hashlib.file_digest(stream,'sha256').hexdigest()!=expected[k]:raise RuntimeError('Changed campus asset '+str(p/k))
    with ThreadPoolExecutor(4) as pool:list(pool.map(digest,expected))
    print(len(expected),'identical files in',p)
compare(copy)
if len(sys.argv)>1 or 'CAMPUS_ORIGINAL' in os.environ or original.is_dir():compare(original)
else:print('External project not found, verified the included reference hashes only.')
print('Zhongqiao.umap SHA256',expected['Zhongqiao.umap'])
