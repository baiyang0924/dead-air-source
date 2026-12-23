# 圣诞中侨 · 从地图到竖屏短片

[成片与封面](../../宣传片/圣诞中侨/)　·　[圣诞场景和按键](../../Docs/圣诞中侨.md)　·　[游戏工程](../../README.md)

下载完整工程后双击 `宣传片/圣诞中侨/看短片.html`。页面直接播放同目录的 MP4，可以切换片子、保存封面和复制发布文案。点击第一张封面可顺序连播四条。想查看第四条的首尾衔接，可将播放方式改为「单条循环」。双击同目录的[一键入冬.html](../../宣传片/圣诞中侨/一键入冬.html)，拖动滑杆可对比南门、钟楼、44 号楼、示范房和大草坪。页面内含十张 1080 × 1920 的 JPEG，可以逐张保存。全程本地运行。GitHub 网页里也能从下表点进单个文件下载。

| 片名 | 时长 | 取景与声音 |
| --- | --- | --- |
| [01　今夜中侨亮灯](../../宣传片/圣诞中侨/01-今夜中侨亮灯.mp4) | 20 秒 | 从南门沿主路到草坪，钟声过后，大树从下向上点亮。 |
| [02　平安夜航班](../../宣传片/圣诞中侨/02-平安夜航班.mp4) | 18 秒 | 跟着驯鹿掠过钟楼，铃铛和礼物落地的声音把镜头带到 44 号楼。 |
| [03　把中侨装进雪景球](../../宣传片/圣诞中侨/03-把中侨装进雪景球.mp4) | 24 秒 | 从楼前的礼盒走进寝室，镜头从校园退到桌上，八音盒响起。 |
| [04　中侨一键入冬](../../宣传片/圣诞中侨/04-中侨一键入冬.mp4) | 14 秒 | 同一台相机两次取景，普通版和圣诞版沿霜花交替出现，雪橇把镜头送回片头的南门。 |

四条都是 9∶16 竖屏，60 帧每秒，H.264 / BT.709，48 kHz 立体声 AAC。片内没有硬字幕。同名 JPG 上的片名也适合居中裁成 3∶4。画面为游戏内虚构的圣诞场景。拍摄时 44 号楼使用制作机的十二层布局，仓库中的十三层布局可直接重拍，入口和楼内高度按楼型调整，画面会有差异。

## 2.6.1　中侨圣诞夜游

[第五条短片](../../宣传片/圣诞夜游/05-中侨圣诞夜游.mp4)与[同机位图册](../../宣传片/圣诞夜游/)单独存放。下载整个目录后可双击 `看夜游.html`，在任一站查看 2.6.0 与 2.6.1 的区别。两次拍摄都使用圣诞月夜和相同的相机参数。关闭界面后才能纯净取景，拍摄脚本会自动处理。

[九组镜头](nightwalk.py)按每秒 60 帧、每两秒一组剪辑。配乐[《湖上月》](nocturne.py)每分钟 90 拍，一小节对应一个镜头。图书馆吊灯落在第六小节，尾声的雪橇划过湖面。新片沿用下方的 Python、OpenGL、FFmpeg 和 UE 拍摄环境。每次重拍请换一个未使用的编号。给 `shoot.ps1` 追加 `-Game` 和打包程序的绝对路径可使用指定版本。

```powershell
python Promo/Noel/nightwalk.py Night05 film
pwsh -NoProfile -File Promo/Noel/shoot.ps1 Night05 1440 2560 -High
python Promo/Noel/nocturne.py
python Promo/Noel/develop_walk.py film Night05
python Promo/Noel/nightwalk.py Album05 album
pwsh -NoProfile -File Promo/Noel/shoot.ps1 Album05 1920 1080 -High
python Promo/Noel/develop_walk.py album Album05
```

最后一条命令会保留初版机位图。若有初版打包程序，可把图册拍摄的两条命令改用另一个编号并指定初版程序，再把该编号作为最后一条命令的第三个参数。图册的相机位置来自 [trail.json](../../Tools/Noel/trail.json)，与游戏中的停靠点共用。

## 直接从仓库制作前四条短片的抖音发布包

工程内已有四条成片。只想重新生成手机用的 ZIP 时，安装 Python 3.11 以上、NumPy、SciPy、Pillow 和含 AAC 及 loudnorm 的 FFmpeg。保证 `ffmpeg` 和 `ffprobe` 在 PATH 中，再从工程根目录执行下面一条命令。这一步只用 CPU，可以跳过 UE 和显卡环境配置。

```powershell
python Promo/Noel/gallery.py --restore
```

程序保留成片的视频流，合成各自的音乐、环境声和拟音，用原竖屏封面居中裁出 3∶4 封面。四条视频逐帧校验后，在 `Release` 目录生成 `圣诞中侨-抖音发布包.zip` 和 SHA-256 校验文件。解压到同一文件夹后再打开 `看短片.html`。想在抖音自己选歌时可以切到「仅环境音」。

重复运行会更新 `Release/圣诞中侨短片`、对应的 ZIP 和 `Runs/NoelAudio` 下的同名合成音轨。源 MP4 和 JPG 保持原样。在音轨目录中，A 到 D 对应四条短片，文件名中的 `_music` 表示配乐，`_fx` 表示环境音和拟音，无后缀的是总混音。

## 重拍一个镜头

在 Windows 的 PowerShell 中从项目根目录运行。先按[工程说明](../../Docs/构建与复测.md)准备游戏，构建 Editor。拍摄也可给脚本加 `-Game`，后面跟打包好的 `TidefrontZQ-Win64-Shipping.exe` 绝对路径。

- Python 需要 NumPy、SciPy、Pillow、OpenCV 和 ModernGL。调色使用 OpenGL 4.3。把包含 libx264、AAC 和 loudnorm 的 FFmpeg 和 ffprobe 放到 PATH 中。
- 竖版封面首选 Windows 字体目录中的 Noto Serif SC 可变字体和 Garamond Italic，横版日期使用 Baskerville。缺少字体时会用工程内的 Heading，字形和字宽会变化。
- 每次拍摄使用新编号。下面只取第三条片子的最后一个镜头，每隔一段取一帧，共五张。打开 `Runs/User_Glass01/Saved/Noel` 查看。

```powershell
python Promo/Noel/winter.py C Glass01 --samples 5 --only souvenir
pwsh -NoProfile -File Promo/Noel/shoot.ps1 Glass01 648 1152 -High
```

[镜头表](winter.py)按顺序定义每个镜头的时长、相机、景深、调度和动作。坐标以米计，向东为 X 正方向，向北为 Y 正方向。[游戏内拍摄器](../../Game/Source/ZQView/NoelTake.cpp)逐帧读取表，切镜时留出时间让曝光、景深和时域采样稳定。采样分镜只用于构图，完整输出时要省略 `--samples` 和 `--only`。

第四条的[机位表](frost.py)在每次转场时分别录下两版校园。用 `python Promo/Noel/frost.py Look01 --samples 3` 生成对照表，再用上面的拍摄脚本拍摄。普通版机位在 `camera.txt` 行末标有 `Ordinary`。实拍用 D 记录每帧主画面，E 记录转场所需的白天画面。合成时[霜花材质](rime.frag)随音乐节拍展开，这是剪辑效果。片尾和片头共用连续的相机轨迹。白天校门的 101 帧连在一起拍摄，避免循环时天上的云跳位。第四条的完整机位表含 840 帧主画面、264 帧转场素材和 2 张独立静帧。最后两张用于草坪对照图和封面，单独重拍时用 `python Promo/Noel/frost.py Lawn01 --stills`。

使用打包程序或省略 `-High` 时，[拍摄脚本](shoot.ps1)会在换季第一帧多等一段时间，让天空反射和间接光更新。它在同一目录保留 `camera.initial.txt`。输出帧数和音乐时间线保持一致。

## 制作四条成片

先运行 [score.py](score.py)。弦乐、钢琴、铃铛、环境声和动作拟音用 [orchestra.py](orchestra.py) 和 [foley.py](foley.py) 合成。独立的配乐、拟音和最终混音保存在 `Runs/NoelAudio`。游戏内的循环音乐由 [musicbox.py](musicbox.py) 单独生成。

下列命令会更新同名成片和封面。为完整帧序列预留约 35 GB 临时空间。可把 A、B、C、D 拆开，分别渲染和校验。

```powershell
python Promo/Noel/score.py ABCD
foreach ($k in 'A','B','C','D') {
    $take = "Campus01$k"
    if ($k -eq 'D') {
        python Promo/Noel/frost.py $take
    } else {
        python Promo/Noel/winter.py $k $take
    }
    if ($LASTEXITCODE) { throw $take }
    pwsh -NoProfile -File Promo/Noel/shoot.ps1 $take 1620 2880 -High
    if ($LASTEXITCODE) { throw $take }
    python Promo/Noel/finish.py $k $take
    if ($LASTEXITCODE) { throw $take }
    python Promo/Noel/jacket.py $k $take
    if ($LASTEXITCODE) { throw $take }
    python Promo/Noel/verify.py $k
    if ($LASTEXITCODE) { throw $take }
}
python Promo/Noel/twins.py Campus01D
if ($LASTEXITCODE) { throw "生成对照图失败" }
python Promo/Noel/gallery.py --pack
```

[调色脚本](finish.py)对每帧进行高光、光晕、冷暖色和镜头过渡处理，超采样后输出 1080 × 1920。配乐版和仅环境音版共用相同的视频流。重做音乐后可用 `python Promo/Noel/finish.py A Campus01A --remix` 直接重封装。用 `--proxy` 则在 `Runs/NoelCut` 中生成 540 × 960 预览。

[校验程序](verify.py)解码整片，检测时长、帧率、重复画面、黑帧、切点、音量、峰值、音画起点和两张封面的尺寸，输出 `Runs/NoelCut/A.json` 等记录。发布包生成在 `Release/圣诞中侨-抖音发布包.zip`，内有四条成片、四条仅保留环境音的版本、两套封面、发布文案、同机位对照图和本地放映页。完整解压后再打开网页。装有 Node、playwright-core 和 Chrome 时，可执行 `node Promo/Noel/check_reels.cjs` 和 `node Promo/Noel/check_twins.cjs` 复测电脑和手机宽度下的播放、选片与图片对比。

## 剪辑母版和横屏剧照

有支持 10 位 HEVC 的 NVIDIA 显卡及带 hevc_nvenc 的 FFmpeg 时，在清理原始帧之前可运行以下命令，得到 1620 × 2880 母版和独立的 48 kHz WAV。把 A 和编号换为另外三条片子即可分别生成。

```powershell
python Promo/Noel/finish.py A Campus01A --original
python Promo/Noel/verify.py A
```

执行 `python Promo/Noel/gallery.py --album` 可以从四条片子各选出三张无字竖图，放进 `竖屏剧照`。脚本优先使用高码率母版，找不到母版时可直接读取仓库里的 MP4。还会生成 `镜头时间表.csv`，按帧和秒标注全部 36 个镜头的起止位置。

横屏使用独立的 16∶9 机位。下面重拍九张 4K 剧照，再给选中的机位加上游戏原有的标志和片名。母版、分轨和无字横图放在 `Release/圣诞中侨剪辑素材`。带字封面在成片目录。

```powershell
python Promo/Noel/cover_take.py Album01
pwsh -NoProfile -File Promo/Noel/shoot.ps1 Album01 3840 2160 -High
python Promo/Noel/wide.py Album01
python Promo/Noel/wide.py Album01 --pick Keyart
```

游戏首页两张图片取自[切换测试](../../Docs/圣诞中侨.md)的实际窗口。用 `python Promo/Noel/wide.py SnowMenu --menus christmas` 导出两版。把最后一个参数改为 `flypast` 或 `afterplay` 可以选择雪橇飞过或对局结束后回到首页的时刻。
