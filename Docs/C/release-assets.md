# 尖塔远征 · 美术来源与发行清单

## 四个角色与七件遗物

团队 C 使用 Python 和 Pillow 从透明画布开始，以手写坐标、色值和几何图形绘制四位角色，绘制代码由 Codex 辅助完成。没有从下面的第三方图集中提取正式职业。程序读取 Resources/Characters 下的 PNG，并通过上下位移动作表现待机。

| 文件 | 角色及视觉设计 | 像素尺寸 | 首次提交 |
| --- | --- | --- | --- |
| warrior.png | 战士，熊耳、头盔、盾与剑 | 56 × 58 | [7d207fe](https://github.com/ZhiqingDeng692/TowerExpedition/commit/7d207fe) |
| ranger.png | 游侠，兔耳、绿兜帽、弓与箭袋 | 56 × 58 | [7d207fe](https://github.com/ZhiqingDeng692/TowerExpedition/commit/7d207fe) |
| mage.png | 法师，紫色尖帽与火球杖 | 50 × 54 | [9d5e9a3](https://github.com/ZhiqingDeng692/TowerExpedition/commit/9d5e9a3) |
| priest.png | 牧师，白色兜帽与治疗杖 | 50 × 54 | [9d5e9a3](https://github.com/ZhiqingDeng692/TowerExpedition/commit/9d5e9a3) |

[绘制与核验脚本](../../Tools/verify-character-art.py) 根据原绘制步骤在内存中重建四张图，用仓库 PNG 校验像素及文件哈希。Python 3.13、Pillow 11.0.0 下四张文件均逐字节相同。脚本不改写图片。Python 和 Pillow 仅用于开发核验。

[RelicMenu.h](../../Classes/UI/BattleUI/RelicMenu.h) 用像素矩阵、调色板与 DrawNode 绘制背包、铁盔、守护徽章、飞刀、药箱、毒针机关、小圆盾。菜单远景、地图路线、节点标识、卡框与血条由游戏界面代码绘制。

## 第三方图集与署名

以下素材用于非商业课程游戏。作者提供的像素内容未改绘，仅重命名，程序运行时取帧、缩放。游戏内职业、敌人名称和意图以文字为准。

| 原作者与来源 | Resources/LocalPreview 下的文件及用途 | 使用条款 |
| --- | --- | --- |
| Cup Nooble · [Sprout Lands Basic](https://cupnooble.itch.io/sprout-lands-asset-pack) | sprout/grass.png、decorations.png 用于场地和装饰，player.png 用于练习角色 | 按下载包 sprout/read_me.txt，限非商业项目、须署名，禁止单独分发或转售素材包、用于 NFT 或 AI 训练。保留许可原文 |
| Faultbox · [Pocket Witch Slimes](https://faultbox.itch.io/slimes) | pocket-witch/slime-pink.png、mushroom-red.png 用于正式和练习战斗的敌人动画 | 按作者页 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 署名并注明改动，保留 license.txt 与 READ ME.txt |

图集来源、原文件名及 SHA-256 见发行包 Resources/LocalPreview/manifest.json。原始素材压缩包不随游戏交付。Git 忽略 LocalPreview，源码直接编译时缺少图集会显示简化场地和占位图。完整画面以发行包为准。

## 字体及运行库

正式中文标签及联机输入框请求 Windows 系统字体 Microsoft YaHei。游戏包不带字体文件。初始工程中的 Arial、Marker Felt 和 HelloWorld 示例图不在游戏发行清单内。引擎与其组件的随附许可见发行包 licenses 目录。Windows x86 的 MSVC 运行库取自 Visual Studio Redist 目录，适用 [Microsoft Visual Studio 2022 分发条款](https://learn.microsoft.com/en-us/visualstudio/releases/2022/redistribution)。

## 复核与构建

在项目根目录执行，需 Windows、VS 2022 桌面 C++、CMake 及 Python 3。使用项目中本地安装的 Pillow 核验角色。已准备图集且清单完整时可以跳过第二条命令。若作者下载入口变动，可把合法取得的两个原包分别放入 build/asset-downloads/sprout.zip 和 slimes.zip，改用 python Tools/prepare-local-art.py --from-cache。

```powershell
python Tools/verify-character-art.py
python Tools/prepare-local-art.py
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32
cmake --build build --config Release --target TowerExpedition --parallel 4
python Tools/package-win32.py
```

脚本只打包清单中的文件。图集缺失或校验失败时会停止。默认输出 build/TowerExpedition-Win32.zip。对外分享前请核对所用版本的许可范围。本说明对应 Windows 课程发行包，源码需要另行提交。
