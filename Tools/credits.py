from pathlib import Path
import re,json
repo=Path(__file__).resolve().parents[1]
art=repo/'Art'
origin=art/'origin'
source=(origin/'README.md').read_text('utf8')
commit=json.loads((art/'tree.json').read_bytes())['sha']
urls=list(dict.fromkeys(re.findall(r'https://sketchfab.com/3d-models/[a-zA-Z0-9-]+',source)))
lines=[]
def add(text=''):
    lines.append(text)
def credit(author,work,key,license='CC BY 4.0'):
    url,=[url for url in urls if url.endswith(key)]
    add(f'    {author}  ·  {work}  ·  {license}\n    {url}\n')
add(f"""失频地带  /  DEAD AIR  /  中侨校区
游戏制作    baiyang0924    /    https://github.com/baiyang0924/dead-air
免费游玩，请勿购买或转售。如已付费，请联系卖家或交易平台退款。

素材来源、授权与修改记录  ·  Art credits & notices

独立制作的虚构游戏，供个人本机和同网联机体验。校名和场景用来说明既有地图的来源。学校、模型作者及素材提供方未参与本游戏的对战设定，列明来源不代表认可或背书。

01   工程和场景

游戏系统基于本地 Tidefront，使用 Unreal Engine，另行开发画面、输入、联机和结构破坏的适配代码。
校园采用用户现有的中侨漫游 Weather13。保留原迎新旗帜、彩带、建筑位置及周边布置。智慧宿舍在运行时接入同型楼，局内损伤在新对局开始时重置。具体重建依据和估算范围见 Notices 文件夹内的原地图资料。
智慧宿舍的房间、走廊与家具依照作者提供的室内参考视频重新建模。未摄入的区域与尺度为游戏设计推定。未在游戏中使用实拍视频、录音、真实房号或私人屏幕内容。
Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.
Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.
Noto Sans SC 与 Noto Serif SC 采用 SIL Open Font License 1.1。字体许可、FreeType 声明见 Notices 和 NOTICES.txt。

02   适用许可

CC BY 4.0   https://creativecommons.org/licenses/by/4.0/
CC BY 3.0   https://creativecommons.org/licenses/by/3.0/
CC0 1.0     https://creativecommons.org/publicdomain/zero/1.0/
MIT         相关项目许可全文见 Notices
本清单中的分项许可仅覆盖对应素材。既有地图、软件和第三方商标不因此获得其他许可。

03   人物、动作与第一人称装备

来自 Kwuang Tang 的 3d-fps 模型汇编，版本 {commit}
https://github.com/cktang88/3d-fps/tree/{commit}
https://github.com/cktang88/3d-fps#credits--licences

上游曾进行网格合并、重新摆姿与绑定、简化、调整比例、移去部分标识、烘焙环境遮蔽和 WebP 转码。本作进一步调整坐标、蒙皮、握持、瞄具和材质，制作头盔、护目镜、携行包、不同涂装的武器衍生外形、配件及配套手部姿势，将动作重定向到角色骨架并用于游戏。起爆器操作用的左手沿用已署名的 FPS 手臂和手枪握持资源，镜像后重新摆指并调整蒙皮。第一人称动画由本作程序驱动。仅使用列出的素材，没有导入上游游戏玩法代码或地图。
""")
credit('DanlyVostok (1799danly)','Military tactical suit (LowPolyGameReady)','ef698ce36b1545a78ce592dd3db4c7ed')
credit('BAMEN','FREE [Military Soldier] RIGGED','e9c56308a67d4a3db62e914fafa4d198')
add('    Quaternius  ·  Universal Animation Library 1 & 2 (Standard)  ·  CC0\n    https://quaternius.com/packs/universalanimationlibrary.html\n    https://quaternius.com/\n')
credit('bumstrum (DJMaesen)','Fps arms','9452ce4cddde4110a4fd73e555a8e412')
credit('ccransh','FPS AK-74m animations, grip template','94be8385c402474cacd39bc096c6ca14')
credit('ccransh','FPS pistol animations, grip template','0d7a343dcb6f401197a73c91aee93f6d')
credit('ccransh','FPS animations sniper rifle, grip template','c15ae8393d824f5b929e3f69691cdd31')
credit('ccransh / tris09','FPS Arms remington (shotgun) / Remington 870','e68ef617fe8a48cca8610d016ffd5881')
credit('Firewarden','M4A1','40d8ef818c7549a896371cbb1f64fec6')
credit('Hitansh_3DArtist','FN Scar-L Assault Rifle','ea1823de59684fd596d9f6726382f948')
credit('Rotuma','MP5 Submachine Gun','a73b61932a0e4eecb5db5c63c158aa24')
credit('ArmsMuseum','Special Sniper Rifle VSS Vintorez','4d5d8c1b7b79429abfa4816f18330089','CC0')
credit('Naudaff3D','M24 Bounty Hunter Sniper Rifle','d40e74e2259549f5b025807163f1028c')
credit('erhanmatur','AWM','bacc05ad5c074c9daa3aa7ca02766a6c')
credit('Alexcanot','Sig Sauer P226','e3d4f1ab22f342f4a0891743353c114c')
credit('egorbelous','M1911 pistol','80a0b8a6c4314da4a7b3a7cfe6cec1d4')
add('    AK  ·  AetherRadar / Operation Steel Tide  ·  MIT\\n    原模型来源汇编包含 nisu、taradavies、Quaternius 的 CC0 素材\\n    https://github.com/AetherRadar/operation-steel-tide\\n'.replace('\\n','\n'))
credit('valterjherson1','Generic Red Dot Scope / Rifle Attachment Lowpoly','8bf2794c30d04fa0aed1e3df92cd8a9e')
credit('valterjherson1','EoTech EXPS3-0 Holographic Weapon Sight Lowpoly','45e4fcdfb1b34756ab9e866564a12f66')
credit('Argentavisss','Advanced Combat Optical Gunsight | Game Ready','4675fc83ccc54c018d4d03ee1709e8f5')
credit('ense7en','Nightforce ATACR 4-20x50 F1 Riflescope','2ae2ddbc7ee049e3afcc3117f4ce6aa5')
add('04   载具与投掷物\n')
add('    本作制作了飞翼轰炸机、可开合弹舱、投放物、短距起降歼击机、武装及侦察直升机的外形、活动部件和涂装，也制作了空中支援标记器、遥控炸药、起爆器、火箭筒瞄环与备用弹。部分细节沿用已有装备的材质与贴图。\n')
credit('helijah','Sikorsky UH-60 Black Hawk','ee81eb66006b4d8980d0cf9ff6304b69')
add('    经上述 3d-fps 汇编简化和转码，本作调整材质、旋翼、尾桨和比例，增加舷窗封边、舱门滑轨、驾驶舱内饰与机身附件。\n')
add('    '+(origin/'dannzjs/license.txt').read_text('utf8').strip().splitlines()[-1])
add("""    使用上游处理过的 GLB 文件，另行适配车体、炮塔和俯仰轴，缩放和转换材质。
    https://github.com/Kevin-Liu-01/Claude-of-Tanks/blob/9ea759609aefc262dd753464b4fabac8dcfec0b4/public/models/tanks/m1a2_sepv3_dannzjs.glb

    vinish.dev  ·  Military Vehicles (8x8 Armoured Carrier / 4x4 Patrol Vehicle)  ·  CC BY 4.0
    https://vinish.dev/free-3d-models/military-vehicles/
    vinish.dev  ·  Weapons (Rocket Launcher / Hand Grenade)  ·  CC BY 4.0
    https://vinish.dev/free-3d-models/weapons/
    本作重新划分可动组件、调整材质和比例，增加轮组、装甲、灯组及其他附件。

05   声音和视觉效果

    “白昼”的体积云柱、火焰、裂解材质、低频冲击与楼体断裂音轨为本作生成。局内移动的外墙、钟面与屋顶取自上述校区模型，并沿用原表面材质。
    近景人物沿用所列角色的骨架与贴图，重新处理衣料、护目镜、头盔、面罩、装备和表面细节。书名、面板、终端和铭牌均为游戏内虚构设计。
    Unity Labs  ·  Explosion01, WispySmoke02, Flame03  ·  CC0
    https://unity.com/blog/engine-platform/free-vfx-image-sequences-flipbooks
    经上述 3d-fps 汇编转码，游戏使用序列图制作粒子效果。
    The Free Firearm Sound Library  ·  CC0
    https://github.com/buddingmonkey/FreeFirearmsSFXLibrary
    Kenney  ·  Impact Sounds / Sci-Fi Sounds  ·  CC0
    https://kenney.nl/assets/impact-sounds
    https://kenney.nl/assets/sci-fi-sounds
    枪声、操作声和撞击声取自 3d-fps 汇编，包含 Operation Steel Tide 的声音编辑。本作重采样、裁切、调节音量并实时进行距离、方向和混音处理。""")
(repo/'CREDITS.txt').write_text('\n'.join(lines)+'\n','utf-8-sig')
# Original notices are distributed byte for byte.
for filename,holder in [('LICENSE','Kwuang Tang'),('operation-LICENSE','AetherRadar')]:
    notice=(origin/filename).read_text('utf8')
    if 'Copyright (c) 2026 '+holder not in notice or 'THE SOFTWARE IS PROVIDED' not in notice:
        raise ValueError('Missing upstream notice for '+holder)
print('Source credits',len(lines))
