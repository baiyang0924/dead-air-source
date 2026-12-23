"""Build a completely local screening room and assemble files for sending to a phone."""
from finish import TITLE,COUNT,FPS,ROOT,RUN,DELIVERY,MOVIES
from pathlib import Path
import argparse,json,shutil,zipfile,hashlib,subprocess,csv
from PIL import Image

LINES={
 'A':'给中侨下了一场雪。等钟楼走到十二点，记得抬头看。🎄',
 'B':'44 号楼的同学，你的快递骑手刚刚飞过钟楼。🦌',
 'C':'在寝室书桌上留了一场不会化的雪。仔细看，里面还有中侨的校门。🔮',
 'D':'按了一下 F5，中侨从白天跳到了圣诞夜。最后一秒，雪橇又把我送回了校门口。❄️'
}
TAGS={
 'A':'#上海中侨职业技术大学 #校园建模 #圣诞节 #UE5',
 'B':'#上海中侨职业技术大学 #圣诞老人 #校园建模 #游戏实机',
 'C':'#上海中侨职业技术大学 #宿舍日常 #雪景球 #校园建模',
 'D':'#上海中侨职业技术大学 #一键入冬 #校园建模 #圣诞变装'
}
def entries():
    return [{'name':name[3:],'file':name,'seconds':COUNT[k]//FPS,'line':LINES[k],
             'tags':TAGS[k],'credit':'《失频地带》圣诞版 · 游戏内取景'} for k,name in TITLE.items()]
def make(base,alternate):
    f=Path(__file__).with_name('reels.html').read_text('utf-8-sig')
    f=f.replace('%%DATA%%',json.dumps(entries(),ensure_ascii=False,indent=1)).replace('%%ALTERNATE%%','true' if alternate else 'false')
    if not (MOVIES/'一键入冬.html').is_file():f='\n'.join(line for line in f.splitlines() if '<a class="compare"' not in line)
    base.mkdir(parents=True,exist_ok=True)
    (base/'看短片.html').write_text(f.strip()+'\n','utf8')
    text=['圣诞中侨　｜　竖屏短片文案\n']
    for row in entries():
        text.append(f"{row['file'][:2]}　{row['name']}　·　{row['seconds']} 秒\n\n{row['line']}\n{row['credit']}\n{row['tags']}\n")
    text.append('画面为游戏中的虚拟校园。四部短片均为 1080 × 1920，60 帧，片内有原创音乐和独立拟音。同名 JPG 是封面。')
    if (MOVIES/'一键入冬.html').is_file():text.append('双击“一键入冬.html”可用滑杆对比五个地点的普通版和圣诞版，也能分别保存十张竖图。')
    if alternate:text.append('想在抖音自己选音乐，可用“仅环境音”里的同名 MP4。完整解压后，打开“看短片.html”可切换声音版本。默认顺序连播，也可以选“单条循环”看第四条的首尾衔接。')
    (base/'发布文案.txt').write_text(('\n'.join(text)+'\n').replace('\n','\r\n'),'utf-8-sig',newline='')
def edit_notes(base):
    from winter import A,B,C
    from frost import D
    shots={
        'A':'南门初雪 穿过校门 校训石 灯下的路 钟楼报时 树下的雪人 圣诞树亮灯 飞过树梢 雪橇掠过月亮',
        'B':'领头的驯鹿 掠过南门 并肩飞行 圣诞老人挥手 越过草坪 飞向钟楼 月亮剪影 抛下礼物 落向亮灯的阳台 送达44号楼',
        'C':'楼前的红礼盒 灯火通明的阳台 走廊星灯 推门进屋 四人间 窗边的小雪人 寝室树顶星 草坪树顶星 雪夜全景 校门 微缩校园与雪景球',
        'D':'南门初雪 钟楼结霜 44号楼亮灯 寝室换装 草坪圣诞树 雪橇送回白天'
    }
    # Integer frame boundaries let the editor recreate every cut at 60 fps.
    with (base/'镜头时间表.csv').open('w',encoding='utf-8-sig',newline='') as f:
        writer=csv.writer(f)
        writer.writerow(['文件','镜头序号','画面','入点（秒）','出点（秒）','时长（秒）','入点帧','出点帧（不含）','镜头函数'])
        for key,film in zip('ABCD',[A,B,C,D]):
            cursor=0
            for j,((fn,span),label) in enumerate(zip(film,shots[key].split(),strict=True),1):
                end=cursor+round(span*FPS)
                writer.writerow([TITLE[key]+'.mp4',j,label,cursor/FPS,end/FPS,span,cursor,end,fn.__name__])
                cursor=end
            assert cursor==COUNT[key]
    if all((base/'高码率母版'/(name+'.mp4')).is_file() for name in TITLE.values()):
        text="""圣诞中侨　｜　剪辑素材

直接发布请用上一层“圣诞中侨短片”里的 MP4。自己选歌可用其中“仅环境音”文件夹里的版本。画面为《失频地带》游戏内取景。

重新剪辑时，在剪辑软件里新建 9∶16、60 帧每秒的 SDR 时间线，导入“高码率母版”里对应的 HEVC 视频。设备不支持 10 位 HEVC 时，可以改用发布包里的 H.264 视频。

四条母版已经有声音。“混音”与画面内的音轨对应，只保留一条即可。如果想分别调音乐和拟音，请静音视频，把“原创配乐”和“环境音效”里的同名 WAV 对齐到这条视频开头。分轨各自调整过音量，直接相加会和最终混音有差异。

“镜头时间表.csv”里每条片从第 0 帧开始，出点是下一段的第一帧。按帧切分可还原原有的 36 个镜头。竖屏剧照没有压字，可以自行选作封面。"""
        (base/'剪辑说明.txt').write_text(text+'\n',encoding='utf-8-sig',newline='\r\n')

def album():
    """Export three unlettered frames per film. Prefer the larger HEVC source."""
    edits={
        'A':[(91,'南门初雪'),(308,'校训石'),(1051,'草坪亮灯')],
        'B':[(246,'平安夜航班'),(353,'圣诞来信'),(695,'飞过钟楼')],
        'C':[(81,'44号楼的礼物'),(516,'四人间'),(1337,'桌上的中侨')],
        'D':[(39,'校门换装'),(239,'雪夜钟楼'),(610,'草坪星光')]
    }
    base=DELIVERY.parent/'圣诞中侨剪辑素材'
    target=base/'竖屏剧照'
    target.mkdir(exist_ok=True,parents=True)
    edit_notes(base)
    count=0
    for k,stills in edits.items():
        name=TITLE[k]+'.mp4'
        path=base/'高码率母版'/name
        if not path.is_file():path=MOVIES/name
        for frame,title in stills:
            count+=1
            dest=target/f'{count:02d}-{title}.jpg'
            # Seek just before the exact presentation timestamp. Convert the
            # TV-range Rec.709 source into a full-range JPEG for phone galleries.
            subprocess.run(['ffmpeg','-v','error','-xerror','-y','-threads','5',
                '-ss',f'{(frame-.08)/FPS:.7f}','-i',str(path),'-an','-frames:v','1',
                '-vf','scale=iw:ih:in_range=tv:out_range=full:in_color_matrix=bt709:out_color_matrix=bt601,format=yuvj444p',
                '-q:v','1','-update','1',str(dest)],check=True)
            with Image.open(dest) as picture:
                assert picture.width*16==picture.height*9 and picture.width>=1080
                picture.verify()
            print(dest.name,frame,flush=True)

def restore():
    """Make the portable bundle from the repository alone. Leave the checked-in files alone."""
    from score import record
    from finish import mux
    from jacket import emit
    for exe in ('ffmpeg','ffprobe'):
        if not shutil.which(exe):raise FileNotFoundError(exe)
    for name in TITLE.values():
        for suffix in ('.mp4','.jpg'):
            path=MOVIES/(name+suffix)
            if not path.is_file():raise FileNotFoundError(path)
    # Rebuild all three WAVs so a new checkout also has the editable music and effects.
    # Only replace the audio on the FX copy. Keep the original H.264 packets intact.
    for key,name in TITLE.items():
        record(key)
        mux(MOVIES/(name+'.mp4'),key,fx_only=True)
        with Image.open(MOVIES/(name+'.jpg')) as cover:
            if cover.size!=(1080,1920):raise ValueError(name)
            emit(cover.crop((0,240,1080,1680)),DELIVERY/'封面'/'三比四'/(name+'.jpg'))
    from verify import validate
    for key in TITLE:validate(key)
    pack()

def pack():
    files=['看短片.html','发布文案.txt']
    if (MOVIES/'一键入冬.html').is_file():
        shutil.copyfile(MOVIES/'一键入冬.html',DELIVERY/'一键入冬.html')
        files.append('一键入冬.html')
    for name in TITLE.values():
        for ext in ('.mp4','.jpg'):
            leaf=name+ext
            shutil.copyfile(MOVIES/leaf,DELIVERY/leaf)
            files.append(leaf)
        files+=['仅环境音/'+name+'.mp4','封面/三比四/'+name+'.jpg']
    make(DELIVERY,True)
    archive=DELIVERY.parent/'圣诞中侨-抖音发布包.zip'
    for path in files:
        if not (DELIVERY/path).is_file():raise FileNotFoundError(f'{path} is missing. Run gallery.py --restore from a fresh checkout.')
    tmp=archive.with_suffix('.zip.part')
    with zipfile.ZipFile(tmp,'w',compression=zipfile.ZIP_STORED) as z:
        for path in files:
            z.write(DELIVERY/path,DELIVERY.name+'/'+path)
    with zipfile.ZipFile(tmp) as z:
        if len(z.infolist())!=len(files) or z.testzip() is not None:raise IOError(tmp)
    tmp.replace(archive)
    with archive.open('rb') as f:digest=hashlib.file_digest(f,'sha256').hexdigest()
    print(archive,archive.stat().st_size,digest)
    archive.with_suffix('.zip.sha256').write_text(digest+'  '+archive.name+'\n','utf8')
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    mode=ap.add_mutually_exclusive_group()
    mode.add_argument('--pack',action='store_true')
    mode.add_argument('--restore',action='store_true',help='prepare the complete phone bundle from the four existing cuts, without Unreal')
    mode.add_argument('--test',action='store_true')
    mode.add_argument('--album',action='store_true')
    args=ap.parse_args()
    if args.restore:restore()
    elif args.album:album()
    elif args.test:
        for alt in [False,True]:
            d=RUN/'NoelTheater'/('portable' if alt else 'project')
            make(d,alt)
            if alt:(d/'仅环境音').mkdir(exist_ok=True)
            for k,s in TITLE.items():
                for ext in ('.mp4','.jpg'):
                    src=MOVIES/(s+ext)
                    if not src.exists():src=(RUN/'NoelCrops'/(k+'.jpg')) if ext=='.jpg' else RUN/'NoelCut/Rough1/预览'/(s+'.mp4')
                    shutil.copyfile(src,d/(s+ext))
                if alt:
                    src=DELIVERY/'仅环境音'/(s+'.mp4')
                    if not src.exists():src=RUN/'NoelCut/Rough1/预览'/(s+'_fx.mp4')
                    shutil.copyfile(src,d/'仅环境音'/(s+'.mp4'))
    else:
        make(MOVIES,False)
        if args.pack:pack()
