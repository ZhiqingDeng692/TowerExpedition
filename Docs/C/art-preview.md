# 春日花园美术预览

2026 年 12 月 1 日，本机已将 Sprout Lands Basic 与 Pocket Witch Slimes 搭配接入临时战斗场景。界面采用奶油白、浅绿和暖桃色，现有拖拽、目标区域、能量校验和公共接口调用保留。

## 当前画面

- 玩家使用 Sprout Lands 的基础白猫角色，四帧基础动作。
- 普通敌人使用 Pocket Witch 的粉色史莱姆和红色蘑菇，分别读取 16 帧和 11 帧循环。
- 草地区域使用 Sprout Lands 的草地九宫格，并加入树木和边缘装饰。
- 卡牌、按钮、血条和操作提示由 Cocos 绘制，配色与素材统一。
- 只更改临时内容提供器的展示名为小猫旅人和蘑菇精，沿用已有演示 ID 和数值，不改变战斗规则。

像素图使用最近邻过滤。原始图片没有重绘、改色或导出裁切版本；程序按帧区域读取，并等比放大。已击败角色停止循环并降低不透明度。新版本在刷新界面时会重新开始基础动画，尚未实现与伤害事件同步的动作。

## 本机素材与来源

| 本地路径 | 原始内容 | 作者与来源 | 许可 |
| --- | --- | --- | --- |
| Resources/LocalPreview/sprout/player.png | Basic Charakter Spritesheet.png | Cup Nooble，[Sprout Lands](https://cupnooble.itch.io/sprout-lands-asset-pack) | Basic Pack 包内许可，非商业使用，需署名 |
| Resources/LocalPreview/sprout/grass.png | Tilesets/Grass.png | 同上 | 同上 |
| Resources/LocalPreview/sprout/decorations.png | Objects/Basic_Grass_Biom_things.png | 同上 | 同上 |
| Resources/LocalPreview/pocket-witch/slime-pink.png | slime_pink_front.png | Faultbox，[Pocket Witch Slimes](https://faultbox.itch.io/slimes) | 作者页标注 CC BY 4.0 |
| Resources/LocalPreview/pocket-witch/mushroom-red.png | mushroom_red_front.png | 同上 | 同上 |

素材包的 read_me.txt、READ ME.txt 和 license.txt 随选用图片保留在本地。manifest.json 保存原始文件名、来源、作者和 SHA-256，图片只重命名。

署名：Assets from Sprout Lands by Cup Nooble；Pocket Witch Slimes by Faultbox，CC BY 4.0。场景底部保留作者署名；最终发布时还应提供可访问的完整来源与许可说明。

## Sprout Lands 许可说明

作者网页简述禁止素材再分发。实际下载的 Basic 包 read_me.txt 进一步明确：可以发布使用素材的非商业游戏，也允许开源项目，开源时应附 Cup Nooble 署名及许可条款；不允许将素材包本身重新分发或出售，不允许用于 NFT 或 AI 训练。

此前仅依据网页把开源项目的使用范围说得过窄，此处以下载包内的完整条款补充说明。本次试用仍把两套图片放在 Git 忽略的 LocalPreview 目录，没有上传原文件。课程项目正式交付前全组统一素材清单、非商业范围和署名方式。

Faultbox 网页标注 CC BY 4.0，包内 license.txt 的部分署名措辞更宽松。本次按网页 CC BY 4.0 的署名、许可链接和修改说明要求记录，不依赖更宽松的解释。

## 让其他成员复现

在仓库根目录运行 Python 3 工具，只下载作者公开提供的免费基础包：

```powershell
py -3 Tools/prepare-local-art.py
```

已在 build/asset-downloads 保存官方 sprout.zip 与 slimes.zip 时，可不联网安装：

```powershell
py -3 Tools/prepare-local-art.py --from-cache
```

随后按正常步骤编译，资源同步会把 LocalPreview 拷贝到程序旁。下载工具仅使用 Python 标准库；如果作者更新文件名或下载列表，会停止而不猜测下载项目。也可以手动下载基础包，并参照工具中的原始成员路径复制图片。

未安装素材时仍可运行：场景保留浅色布局，角色和敌人回退到几何占位，草地回退为纯色。不要把缺少素材误认为编译失败。

## 接下来可以调整

当前是一张战斗场地的搭配预览，地图背景和奖励页尚未实现。先确认小猫、怪物、像素大小和配色，再将同一套元素沿用到后续页面。A 的免费包没有提供独立少女角色；若需要少女形象，可以保留场景风格，再另选角色。
