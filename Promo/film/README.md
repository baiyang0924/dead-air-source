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

## 2.2.0 对局更新实机

单独的 33 秒短片，3840 × 2160，60 fps，BT.709。原《归队》预告仍保留。画面来自 Windows 打包版的白天及月夜对局测试，按模拟帧记录，预设操作与 AI 队员配合。短片中保留游戏原始视角和界面，在左上加入镜头说明，片尾注明作者、免费声明及演示方式。声音来自与画面同步的游戏立体声混音，剪辑点作淡入淡出，成片限制峰值。录制帧率与实际游玩性能独立。

在项目根目录执行下列命令。需要 PowerShell 7、Python 3、NumPy、带 libass 和 h264_nvenc 的 FFmpeg、ffprobe 及可用的 NVIDIA 硬件编码器。两次录制的原始文件共约 119 GiB，建议预留 135 GiB。每次新录制请使用新的 Tag。

```powershell
pwsh -File .\Promo\film\capture_update.ps1 -Build Refit -Tag take220 -Width 3840
```

- 用 `-Take Day` 或 `-Take Dark` 可以分开录制并编码。两段用同一 Tag，最后用 `-Take Finish` 合并、核对帧数并完整解码。
- 录制入口为 `FieldFeedback.cpp` 和 `FieldSpot.cpp`，分镜、片尾与导出在 `Promo/film/update.py`。原始声画保存在 `Runs/User_<Tag>Day/Saved/FieldQA/<Tag>Day` 和对应的 Dark 目录，成片在 `Runs/<Tag>/gameplay.mp4`。同目录的 `overflight.png` 是夕阳下歼击机掠过校区的原始游戏帧，可用作横屏封面。

## 2.3.0 更新短片《抬头》

这支 48 秒的横屏短片由四段游戏内录制组成。采用 3840 × 2160、60 fps、BT.709 和 48 kHz 立体声。前 8 秒的无线电对话串起 AI 车队和飞行员的跟拍镜头。随后切入驾驶、火箭筒、遥控炸药和标记器的第一人称操作，再从地面与空中分别跟拍轰炸机。结尾保留 baiyang0924 署名与免费声明。左上标明引擎镜头或实机操作。游戏以固定模拟步长出帧，录制帧率与游玩帧率独立。

先构建 Windows 版。需要 PowerShell 7、Python 3、NumPy、SciPy、SoundFile、ffprobe，以及支持 libass、h264_nvenc 的 FFmpeg 和 NVIDIA 编码器。片头和字幕需本机中文字体。将下面的 Airfield 换成实际构建名，Tag 选一个未用过的英文目录名，建议留出至少 75 GiB 空间。

```powershell
pwsh -File .\Promo\film\capture_sortie.ps1 -Build Airfield -Tag take230 -Width 3840
```

- 按 traffic、flightdeck、sortie、lookout 的顺序录制。每段使用同一套正式游戏程序和 FieldAirCheck.cpp 的预设操作。用 `-Take traffic` 等选项能单独录制。四段准备好后用同一个 Tag 和 `-Take finish` 重新混音和合并。
- 每段编码后校验帧数和音轨，再删除本次生成的原始 image.bgra。用 `-KeepRaw` 可保留它们，四段共约 181 GiB。用 `-Width 1920` 可在 1080p 下试剪。成片在 `Runs/<Tag>/gameplay.mp4`。同目录的 `overflight.png` 是夕阳下歼击机掠过校区的原始游戏帧，可用作横屏封面。
- `sortie.py` 按时间码剪辑，保留游戏原声的声像和相对距离，加入原预告配乐与两位角色的中文对白。对白使用本地 Qwen 预设合成声音。选段放在 `Promo/voice/sortie`，其中“收到”和片名复用首支预告的干声。剪辑时无需运行语音模型。
- 需要逐帧复核时执行 `python Promo/film/review_sortie.py take230`。它核对时长、显示时间戳、颜色、署名和免费声明，完整解码后报告意外黑帧、停帧、切点附近的画面变化与音频响度。若同目录有 720p 的 preview.mp4，追加 `--preview` 可一起检查。建议使用 Python 3.11 或更新版本。

## 2.4.0　《回寝》与《余响》

两支片子都从 Windows 客户端按固定时间步采集，保留 3840 × 2160 的 60 Hz 中间片及独立声轨。游戏原声和另外制作的配音、拟音、配乐分轨混合。成片使用 H.264、BT.709、48 kHz 双声道 AAC 和内嵌中文画面字幕。SRT 另放一份便于剪辑。封面使用同组实机镜头和游戏字标。

| 片名 | 画面 | 声音与时长 |
| --- | --- | --- |
| 《回寝》 | 从楼外进大堂、走廊和房间，经书桌到阳台，最后看傍晚的楼面 | 一条给妈妈的报平安语音。60 秒，60 帧 |
| 《余响》 | 空走廊和队员接听，钟面转入带界面的操作实录，低楼和钟楼的不同局次半速回放，画面回到房间 | 无线电断开后用两次轻敲回应。48 秒，30 帧 |

片中走廊、家具、人物、飞行器、尾迹和命中均由游戏绘制。摄影机和剧情动作见 `FieldResidenceFilm.inl`。第 15 秒起的界面操作用 `FieldClockCheck.cpp` 的预设输入。屋顶与钟楼段是不同条件下的实机跟拍，含剪辑和调色。两段慢放均以 60 帧原始素材逐帧转 30 帧。过场仅供影片使用。

### 复制作业

使用完整私有仓库，在根目录运行。依赖 PowerShell 7、Python 3.12、`Promo/film/requirements.txt`、FFprobe 及带 zscale、libass、lut3d、libx264、h264_nvenc 的 FFmpeg。先准备可运行的 Shipping 客户端，并将示例中的 Residence 换成构建名。Tag 选未使用的英文名，预留约 85 GiB 临时空间。旧工程中的 .work 只用于本地工具，干净环境可把 python 改成安装了依赖的解释器路径。

```powershell
pwsh -NoProfile -File Promo/film/capture_rooms.ps1 -Build Residence -Tag rooms240 -Width 3840 -Python python
python Promo/film/chamber.py
python Promo/film/room_mix.py rooms240
python Promo/film/residence_cut.py home rooms240
python Promo/film/residence_cut.py echo rooms240
python Promo/film/room_cover.py rooms240
```

- 采集分八次启动。每段先检查客户端的输出字节、帧数与声道，再作 4:4:4 中间片，完整解码成功后清理该次未压缩画面。需要保留时可用 `-KeepRaw`。可用 `-Takes entry+study+evening` 单拍《回寝》。临时文件在 `Runs/标签`。
- `chamber.py` 核验原有 89 条 VSCO CE 采样清单，在本机编配两个主题和钟声。`room_mix.py` 增加声音细节，协调无线电通话、脚步、门锁与两次敲击，按两轮响度测量导出母带。分轨在 `Runs/sound240`。配音使用已选好的 `Promo/voice/room` 文件，不需要运行语音模型。
- `room_edit.py` 统一帧号、对白和片长，`room_type.py` 用游戏字体和 SVG 生成 ASS 与 SRT。剪辑命令可附加 `cut`、`join`、`web`、`review`，或用 `cut=0,1` 重做指定段。review 对母版和预览均检查每帧时标、空白、停顿、声画长度、峰值、声道、署名和免费声明。原始记录存放在 `Runs/edit240`。
- 成片、字幕和封面在 `宣传片` 文件夹。不要把私人参考影片、未发布材料或生成模型混入公开发行包。

用 `python Promo/film/screening.py --pack` 在本地生成放映页和影片专用压缩包。发布前请先执行两个 `review`。压缩包包含 4K 版、预览、封面、对白、文案和署名，打开“2.4.0-放映厅.html”即可放映。复制文案仅写入本机剪贴板，未授权或不受支持时会选中文案。

## 2.5.0　《白昼》《试音》和三机位回放

| 片名 | 内容 | 成片 |
| --- | --- | --- |
| 《白昼》 | 一段录钟声的请求，把钟楼与白昼两场独立演示连起来。包含预设操作、游戏引擎剧情、跟拍、半速回放和片尾的录音 | 86 秒，3840 × 2160，30 fps |
| 《试音》 | 护目镜、面罩、手套、步枪与瞄具的近景，松开移动键及瞄准的操作对比，再回到智慧宿舍试话筒 | 50 秒，3840 × 2160，60 fps |
| 《三机位回放》 | 两段三机位实机，按模拟帧同步。原速、主画面游戏原声，另附声响字幕 | 36 秒，3840 × 2160，60 fps |

在完整私有仓库按前节准备依赖。使用 2.5.0 的 Windows 客户端，构建目录名称可替换。每次录制使用新的 Tag。单个最长镜头暂存约 56.5 GiB 原始帧，建议给原始帧、中间片和交付件合计预留 90 GiB。客户端按固定 60 Hz 步长运行，耗时取决于机器，成片帧率不代表游戏实时帧率。

~~~powershell
$takes = 'peal+chime+eave+daybreak+ash+fallout+dispatch+portrait+stilllife+study+steady+evening'
pwsh -NoProfile -File Promo/film/capture_rooms.ps1 -Build Dawn -Tag rush25 -Takes $takes -Width 3840 -Python python -Continuity
python Promo/film/bell_score.py
python Promo/film/bell_mix.py rush25
python Promo/film/residence_cut.py bell rush25
python Promo/film/residence_cut.py monitor rush25
python Promo/film/bell_cover.py rush25
python Promo/film/replay.py rush25
python Promo/film/screening.py --edition 250 --pack
~~~

- 三个钟楼机位共用同一套黄昏光照，白昼三个机位都在雨后。对白、剪辑点和每段原始帧号见 bell_edit.py。EDL 使用从 1 开始的原始帧号。半速镜头用 60 Hz 原帧在 30 fps 上播放。每个切点的游戏声按相同边界切分和重采样。
- bell_score.py 使用本地 VSCO CE 清单内的采样与程序音色。bell_mix.py 把对白、钟声、键盘、低频冲击、碎块和录制到的客户端原声按轨混合，按两次响度测量生成 48 kHz 立体声母带。在不具备录制素材时可用 dry 参数试听其余声部。声轨位于 Runs/sound250。
- bell_type.py 生成画面字幕、章名、波形和片尾署名，另导出 SRT。residence_cut.py 按片名选择版本。可以用 cut=7,8 重做两段，随后执行 join web review 重新合并、转码并完整解码校验。交付版为 BT.709、H.264 4:2:0 与双声道 AAC，三段预览均为 720p 30 帧。
- replay.py 按相同预设操作分别录制的模拟帧号合成三路画面。钟楼取第 452 至 1,291 帧，白昼取第 331 至 1,650 帧。画面中的计时与波形从各章起点重新计算。游戏声来自左侧主机位，只做开头与结尾的淡入淡出和响度处理。
- dispatch 在 `-Continuity` 下使用 `-FieldProfile` 反打机位，能看清手掌与耳机的接触。常规验收从正面拍同一段动作。两种拍法都检查实际落地、手部动作和复位，portrait 还会在五个机位核对脚踝与握姿。
- 私有建模档案的五个实机近景使用 stilllife 的第 181、361、541、721、901 帧。以原尺寸分别输出为 cut00_0181.png、cut01_0361.png、cut02_0541.png、cut03_0721.png、cut04_0901.png。向 Tools/room_archive_site.py 依次传入 residence 截图目录与这五张图的目录。第二个目录也能直接用 stilllife 自动测试所得的截图目录。
- 放映厅支持本地播放、分章跳转、原片与预览切换、复制发布文案及手动选择。影片包只放原片、预览、字幕、封面、文案、制作名单、放映页和校验清单。对外发行只取经检查的成片和面向玩家的资料。室内近景完全来自游戏模型。

暮色备选封面采用游戏内黄昏光照。用发行版运行 `Tools/proof.ps1 amber25 fallout 3840 2160 -Game <客户端路径>`，不传 `-FieldContinuity`。执行 `python Promo/film/dusk.py Runs/User_amber25/Saved/FieldQA/amber25`，使用第 990 帧渲染备选标题。最后再打包放映厅，检测到备选图时会在《白昼》右侧增加“暮色封面”下载。

### 两版实机对比

私有工程另附[离线实机对比](../../宣传片/2.5.0-实机对比.html)。十一组截图都来自已安装的 Windows 客户端录像，含旧版 2.4.0 和新版 2.5.0。前两组沿用各版钟楼原有的机位，并排查看。其余九组使用相同的镜头路径和原始帧号，可以拖动分界线。人物的动作和补光随版本变化。放大按钮会同时放大两张图。

两版的 4K 60 帧素材都准备好后，在工程根目录运行 `python Promo/film/compare.py rooms240 rush25`。两个参数依次表示 Runs 下的旧版和新版目录。脚本读取 peal、dispatch 和 study，检查分辨率与帧率，再提取 WebP 原尺寸帧。缓存按素材目录名区分。对比页可单独离线打开，不纳入游戏和放映包。
