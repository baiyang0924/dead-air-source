# 失频地带  DEAD AIR　/　中侨校区 · 2.6.1 源码

作者 [baiyang0924](https://github.com/baiyang0924)　·　[公开下载页](https://github.com/baiyang0924/dead-air)　·　[免费声明](Docs/免费声明.txt)

本工程仅供私有开发使用。游戏免费体验，请勿购买或转售。公开发行内容限经检查的 Windows 客户端、宣传视频和相关说明。

**圣诞中侨**　[首页与场景切换](Docs/圣诞中侨.md)　·　[节日模型](Tools/Noel/)　·　[短片制作](Promo/Noel/README.md)

**构建入口**　[构建与复测](Docs/构建与复测.md)　·　[快速开始](Docs/快速开始.txt)　·　[测试报告](Docs/测试报告.md)　·　[素材署名](CREDITS.txt)

这是独立的 Windows x64 项目。UE 5.9 工程、对局和局域网代码、原校园资源、游戏资源、模型制作和测试工具都已包含。[圣诞中侨](宣传片/圣诞中侨/)保留前四条短片。[圣诞夜游](宣传片/圣诞夜游/)包含第五条短片、封面和 24 组同机位对比。预编译客户端、剪辑母版和声音分轨另行打包。

在本地浏览器打开 [智慧宿舍建模档案](Docs/智慧宿舍/智慧宿舍建模档案.html) 可查看交互模型与实机图。在建模软件里用[分组 GLB](Docs/智慧宿舍/智慧宿舍.glb)。两份资料仅随私有工程保存。

## 第一次构建

使用 PowerShell 7，在含有 `CMakeLists.txt` 的源码根目录运行。请预先安装 Visual Studio 2022 C++ 开发工具、Windows SDK、.NET Framework SDK、CMake 及 UE 5.9。按本机位置设置引擎路径。

```powershell
$env:TF_ENGINE = 'F:\UE5\UE_5.9\Engine'
pwsh -NoProfile -File .\Tools\publish.ps1 Build -Rebuild
```

成功后双击 `Release\Build\Windows\启动游戏.cmd`。要把相同入口放到工程根目录，可运行 `pwsh -File .\Tools\bundle.ps1 Build -Promote`。播放现成模型无需重新生成贴图、骨骼或声音。

## 找到代码

| 工作 | 入口 |
| --- | --- |
| 白昼、钟楼与演示 | `Runtime/core/curtain.cpp`　·　`Game/Source/ZQView/FieldFinale.cpp`　·　`Game/Source/ZQView/FieldTheatre.cpp` |
| 人物、装备与室内细节 | `Tools/hero.py`　·　`Tools/room_print.py`　·　`Tools/residence.py` |
| 烟火、建筑碎片与音效 | `Tools/curtain.py`　·　`Tools/breakaway.py`　·　`Tools/white_sound.py` |
| 选择或修改随机天气 | `Runtime/core/climate.hpp`　·　`Runtime/core/sim.hpp` |
| 智慧宿舍、楼梯和房间 | `Tools/residence.py`　·　`Tools/suite.py`　·　`Runtime/core/residence.hpp`　·　`Game/Source/ZQView/ResidenceScene.cpp` |
| 漫游入口与门状态验证 | `Tools/walk_suite.ps1`　·　`Tests/residence.cpp`　·　`Tests/airlink.cpp` |
| 对局、AI、载具和建筑受损 | `Runtime/core` |
| 本机和局域网协议 | `Runtime/net` |
| UE 界面、镜头、材质、动作与声音 | `Game/Source/ZQView` 中的 `Field*.cpp` |
| 装备生成与导入 | `Tools/equipment.py`　·　`Game/Source/PromenadeTools/ActorImport.cpp` |
| 飞行、支援与驾驶 | `Runtime/core/wing.cpp`　·　`flight.cpp`　·　`support.cpp`　·　`driving.cpp` |
| 新增机型、手持物与特效 | `Tools/hangar.py`　·　`Game/Source/ZQView/FieldAir.cpp`　·　`FieldTrajectories.cpp` |
| 校园文件自查 | `python Tools/verify_campus.py` |
| 功能与联机复测 | `Tools/test.ps1`　·　`Tools/accept.ps1`　·　`Tools/shortcuts.ps1` |

校园文件保持原样，校验基线见 [campus.sha256](Docs/campus.sha256)。原始建模的范围与推定内容见 [Weather13 说明](Art/origin/Weather13.txt)。素材来源分别列在 `CREDITS.txt`、`Art/origin`、`Art/LICENSE.txt` 和字体许可文件内。打包时脚本会将适用的许可和使用说明放到客户端旁。
