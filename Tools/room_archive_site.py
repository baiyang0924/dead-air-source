"""Generate a single offline model card from the validated glTF and UE captures."""
import base64,html,sys,subprocess,os,io
from pathlib import Path
from PIL import Image
from home_archive import ARCHIVE,GLB
BUILD=Path('.work/arch')
MOD=BUILD/'node_modules'
def build(proof,details=None):
    target=ARCHIVE/'智慧宿舍建模档案.html'
    env=os.environ.copy()
    env['NODE_PATH']=str(MOD.resolve())
    code=BUILD/'viewer.js'
    subprocess.run([str(MOD/'@esbuild/win32-x64/esbuild.exe'),'Tools/room_viewer.mjs','--bundle','--minify','--format=iife','--target=es2021',
                    '--legal-comments=inline','--outfile='+str(code)],check=True,env=env)
    raw=Path('Tools/room_archive.html').read_text('utf-8')
    raw=raw.replace('<!-- THREE -->',(MOD/'three/LICENSE').read_text('utf8'))
    raw=raw.replace('<!-- VIEWER -->',code.read_text('utf-8').replace('</script','<\\/script'))
    raw=raw.replace('<!-- MODEL -->',base64.b64encode(GLB.read_bytes()).decode('ascii'))
    clips=['连廊与格栅灯','电子门锁','柜边通道','独立卫浴','淋浴隔断','四人间','背向阳台','书桌与置物架','洗烘与冷藏','阳台洗手池','推拉门','窗外','门厅','楼梯','镜柜与洗手台']
    screens=[next(proof.glob(f'{j:02}_*.png')) for j in range(2,17)]
    if details is not None:
        clips+=['键帽与桌垫','书架与书脊','电脑与插座','洗衣机面板','门锁键盘']
        for i,n in enumerate([181,361,541,721,901]):
            frame=details/f'cut{i:02}_{n:04}.png'
            if not frame.is_file():raise FileNotFoundError(frame)
            screens.append(frame)
    sizes=set()
    for j,(caption,screen) in enumerate(zip(clips,screens,strict=True),1):
        # Retain the native frame dimensions for the full-size viewer.
        with Image.open(screen) as frame:
            sizes.add(frame.size)
            jpeg=io.BytesIO()
            frame.convert('RGB').save(jpeg,'JPEG',quality=92 if j>15 else 88,subsampling=0,optimize=True)
        link='data:image/jpeg;base64,'+base64.b64encode(jpeg.getvalue()).decode('ascii')
        raw=raw.replace('<!-- GALLERY -->',f'<button><img loading="lazy" width="1600" height="900" alt="" src="{link}"><span>{j:02}　{caption}</span></button><!-- GALLERY -->')
    resolution='4K　 /　 ' if sizes=={(3840,2160)} else ''
    raw=raw.replace('01　 /　 GAME CAPTURE',f'01　 /　 {resolution}{len(screens)} 张实机画面')
    assert raw.count('data:image/jpeg;')==len(clips) and 'wxid_' not in raw and 'xwechat' not in raw
    target.write_text(raw,'utf-8')
    print(target,target.stat().st_size)
if __name__=='__main__':build(Path(sys.argv[1]),Path(sys.argv[2]) if len(sys.argv)>2 else None)
