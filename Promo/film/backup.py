"""Preserve the clean UE take and sample-accurate audio in a compact edit source."""
from timing import *
import subprocess as sp,json,hashlib,shutil
dst=HERE.parent/'剪辑素材'
dst.mkdir(exist_ok=True)
d=dst/'失频地带-引擎直出-4K.mkv'
tmp=d.with_suffix('.partial.mkv')
assert (MASTER/'image.bgra').stat().st_size==W*H*4*1920
sp.run(['ffmpeg','-y','-v','error','-nostdin','-threads','4','-f','rawvideo','-s','3840x2160','-pix_fmt','bgra','-framerate','30','-i',str(MASTER/'image.bgra'),
    '-f','s16le','-ar','32000','-ac','2','-i',str(MASTER/'sound.s16'),'-filter_threads','5','-vf','scale=out_color_matrix=bt709:out_range=tv:flags=accurate_rnd+full_chroma_int,format=p010le',
    '-c:v','hevc_nvenc','-profile:v','main10','-rc','vbr','-b:v','115M','-maxrate','210M','-bufsize','320M','-preset','p5','-tune','hq','-cq','14',
    '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-c:a','pcm_s16le','-metadata','title=失频地带 · 64 秒 UE 录制素材',str(tmp)],check=True)
data=json.loads(sp.check_output(['ffprobe','-v','error','-show_format','-show_streams','-of','json',str(tmp)]))
assert abs(float(data['format']['duration'])-64)<.01
assert (data['streams'][0]['width'],data['streams'][0]['height'])==(W,H)
r=sp.check_output(['ffmpeg','-hide_banner','-nostdin','-v','error','-xerror','-progress','pipe:1','-i',str(tmp),'-f','null','-'])
assert b'frame=1920' in r
tmp.replace(d)
for prefix in ('Design','Engine','Voices','Score','sound'):
    shutil.copyfile(RUSH/(prefix+'.wav'),dst/(prefix+'.wav'))
shutil.copyfile(MASTER/'sound.s16',dst/'sound.s16')
shutil.copyfile(MASTER/'test.txt',dst/'record.txt')
shutil.copyfile(DROP/'失频地带-对白.srt',dst/'失频地带-对白.srt')
(dst/'说明.txt').write_text('''失频地带 DEAD AIR · 预告片剪辑素材

MKV 是前 64 秒的 4K 引擎录制素材，用 HEVC Main 10 高码率转存，保留原始游戏界面和 PCM 现场声。它不含后期调色、电影黑边、电台图形、字幕和片尾动效。可直接用支持 HEVC 的剪辑软件打开。最后 8 秒由 Promo/film 代码和透明字标生成。完整预告片在项目根目录的“宣传片”文件夹。

以下 WAV 已按 72 秒完整时间轴对齐，48 kHz、双声道。重新混音时把四条英文分轨左端对齐到项目起点，关闭视频自带的游戏声，避免重复。
Voices.wav       指挥台、北辰、片名
Score.wav        原创配乐《归队》与转场，含对白避让
Design.wav       雨滴、脚步、无线电与增补音效
Engine.wav       游戏实时音效
sound.wav        上述四轨的预混成品，已做峰值控制，最终 MP4 另做响度调整

sound.s16 为游戏录制的原始 32 kHz 双声道声音，可供混音程序读取。
record.txt 为录制日志。素材来源、改编和署名见 CREDITS.txt。
''',encoding='utf-8-sig')
shutil.copyfile(ROOT/'CREDITS.txt',dst/'CREDITS.txt')
print('EDIT MASTER VERIFIED',d.stat().st_size,flush=True)

