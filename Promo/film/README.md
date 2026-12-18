# 《失频地带 DEAD AIR》第一支预告《归队》

72 秒，3840 × 2160，30 fps，BT.709，AAC 立体声，48 kHz。

## 镜头和音乐

| 时间 | 画面 | 声音 |
| --- | --- | --- |
| 00:00–00:09 | 雨里的面罩、迎新大道、鞋底与倒影 | 指挥台呼叫北辰，近处一双脚步 |
| 00:09–00:18 | 俯视的四个信号逐次熄灭至一个，北辰按住耳机 | “关掉定位。听。” |
| 00:18–00:22 | 信号中断、波形、更多脚步入画 | 拉低雨声，四组脚步从不同方位接上 |
| 00:22–00:28 | 低机位拉开至四人全景，直升机掠过 | “他们都在。” |
| 00:28–00:36 | 真实对局界面，64 席开局和瞄准镜交火 | 节拍切换至 120 BPM 主段 |
| 00:36–00:44 | 晴天下的破坏与雨中同一处缺口的穿越和转身 | 爆响、碎片和游戏内空间声 |
| 00:44–00:52 | 载具切换视角、命中反馈、雪景换弹 | 履带、主炮、装填器 |
| 00:52–01:00 | 晚霞中的直升机追拍与驾驶舱 | 旋翼声与弦乐，以断奏结束 |
| 01:00–01:04 | 雨后归队，四人在线 | “信号恢复。”“一个都没少。” |
| 01:04–01:12 | 片名字标、玩法、演绎说明、素材署名 | 片名旁白、配乐尾声 |

剧情段是为影片单独编排的 UE 过场，未加入可玩剧情模式。中段由游戏实机运行，使用固定时间步、预设输入、演员和载具初始位置，实际画面包含游戏 HUD。拍摄分多局完成，包括不同天气的连续性剪辑。“32 v 32”是开局总席位，角色含 AI。主菜单有单人、创建和加入局域网三项。

## 重制

从游戏工程根目录运行。需 Windows x64、PowerShell 7、Python 3.12、FFmpeg 和 FFprobe。图形后期使用 OpenGL 4.3、NVIDIA H.264 NVENC 以及本机 Consolas Bold。合成前安装本目录 requirements.txt。源工程需保留已烹饪的客户端或先构建一份，拍摄时在 F 盘预留至少 70 GB。示例按新工程编写。已有 Runs/User_master 记录时，请使用新的拍摄编号，同时为 compose.py 和 mix.py 加上 --master Runs/User_新编号/Saved/FieldQA/新编号 参数。

```powershell
pwsh -NoProfile -File Tools/publish.ps1 Air -Rebuild
pwsh -NoProfile -File Promo/film/capture.ps1 Air master
python Promo/film/compose.py --frames 45,345,525,690,870,1140,1485,1650,1860,1980,2090
python Promo/film/compose.py --render
python Promo/film/mix.py
python Promo/film/finish.py
python Promo/film/compose.py --cover
```

- 游戏源代码中 FieldSpot.cpp 维护演出、镜头、灯光、预热和录制流程。游戏工程根目录的 Game/Source/ZQView 下可以找到它。启动普通对局不会执行这段代码。
- 中间素材为 1,920 帧 8 位 BGRA 和 64 秒 32 kHz 双声道 PCM，位于 Runs/User_master/Saved/FieldQA/master。后八秒由着色器和动效图形生成。验证成片后可以清掉约 59.3 GiB 的原始画面缓存。
- timing.py 维护对白与字幕切点。01 到 11 句保留原录音，第 03 句读取 voice/tight 的精剪文件，片名采用 voice/title 的 A 组录音。语音源和模型说明在 Promo/voice，配音仅使用预设音色。配乐由 Promo/music 的原创工程生成。二者各有独立归档。
- mix.py 将四轨混为 24 位 PCM。Runs/finishing 下的 Voices、Design、Engine、Score 为时间对齐的浮点 WAV，便于后续重新剪辑。成片前的总线限幅和母带增益不包含在单轨内。
- grade.glsl、super.glsl 和 compose.py 负责调色、信号干扰、文字与片尾粒子。PNG 和 SVG 为本作片名字标。渲染后的无音轨视频和校验记录在 Runs/finishing。finish.py 检查音画时长、编码、响度、峰值以及整段解码。
- 发布目录中的 MP4 已包含中文字幕和音频。SRT 是可编辑副本，直接上传 MP4 时不用再叠一次。成片片尾和 MP4 注释含贡献说明，完整游戏素材记录见 CREDITS.txt。发布文案可按个人口吻编辑，保留虚构游戏与 AI 配音说明。


## GitHub 署名版

公开发布时使用“失频地带-剧情实机预告-4K-署名版.mp4”。在原 2.1.0 成片、字标、游戏字体、CREDITS.txt 与本目录的后期环境齐全时，运行下列命令可重新制作。此步骤不需要原始 BGRA 录制文件。

```powershell
python Promo/film/byline.py
```

程序会重绘最后 110 帧，加上 baiyang0924 署名和免费声明。前 2,050 帧和原 AAC 音轨采用直接复制，封装后逐包比对时间及 SHA-256，再完整解码。复核截图与成片校验值存放在 Runs/trailer-byline。
