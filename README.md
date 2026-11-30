# TowerExpedition（尖塔远征）

## 一、项目简介

TowerExpedition（尖塔远征）是一款基于 Cocos2d-x 4.0 引擎，使用 C++ 开发的游戏项目。

项目采用模块化设计，将游戏功能划分为战斗规则、战斗内容、冒险系统和联机系统等模块，由团队成员分工开发，通过统一的公共接口实现模块之间的协作与整合。

## 二、开发环境

| 工具 | 版本或说明 |
|---|---|
| 编程语言 | C++ |
| 游戏引擎 | Cocos2d-x 4.0 |
| IDE | Visual Studio 2026 |
| 构建工具 | CMake |
| 版本控制 | Git |
| 代码托管 | GitHub |

## 三、项目目录结构

```text
TowerExpedition/
│
├── Classes/
│   ├── Common/              # 公共接口与数据类型
│   │
│   ├── Core/                # 战斗规则模块
│   │
│   ├── Content/             # 游戏内容模块
│   │   ├── Player/          # 角色
│   │   ├── Card/            # 卡牌
│   │   ├── Effect/          # 效果
│   │   ├── Relic/           # 遗物
│   │   └── Enemy/           # 敌人
│   │
│   ├── Adventure/           # 冒险系统
│   │
│   ├── Network/             # 联机系统
│   │
│   ├── Scenes/              # 游戏场景
│   │
│   ├── UI/                  # 用户界面
│   │   ├── CardView/
│   │   ├── BattleUI/
│   │   └── CommonUI/
│   │
│   ├── AppDelegate.cpp
│   ├── AppDelegate.h
│   ├── HelloWorldScene.cpp
│   └── HelloWorldScene.h
│
├── Resources/               # 游戏资源
│
├── Tests/                   # 模块测试
│   ├── Core/
│   ├── Content/
│   ├── Adventure/
│   └── Network/
│
├── Docs/                    # 项目文档
│
├── ThirdParty/              # 第三方依赖
│
├── cocos2d/                 # Cocos2d-x 引擎
│
├── CMakeLists.txt           # CMake 项目配置
└── README.md                # 项目说明
```

## 四、团队分工

项目采用模块化开发方式，四名成员分别负责不同的功能模块。

| 成员 | 负责模块 | 主要工作 |
|---|---|---|
| A | 战斗规则（Core） | 战斗流程、回合管理、能量管理、伤害计算及效果结算 |
| B | 战斗内容（Content） | 角色、卡牌、遗物、敌人及相关游戏内容 |
| C | 冒险与战斗界面（Adventure、Scenes、UI） | 地图系统、冒险流程、战斗场景及界面交互 |
| D | 联机与入口界面（Network、Scenes、UI） | TCP 通信、房间管理、消息协议、主菜单及结算界面 |

## 五、开发规范

1. 各功能模块按照既定分工进行开发，尽量避免多人同时修改同一文件。
2. 公共接口及共享数据类型统一放在 `Classes/Common` 目录下。
3. 模块之间通过头文件声明的接口进行交互，具体功能由对应模块实现。
4. 修改公共接口前，需要与相关成员协商，避免影响其他模块。
5. 新增的 `.cpp` 和 `.h` 文件按照所属模块放入对应目录。
6. 项目使用 CMake 管理源文件，通过统一的构建配置完成编译。

## 六、Git 分支管理

项目采用 Git 分支协作模式。

- `main`：稳定版本分支。
- `develop`：团队集成开发分支。
- `feature/battle`：战斗规则开发分支。
- `feature/content`：战斗内容开发分支。
- `feature/adventure`：冒险系统开发分支。
- `feature/network`：联机系统开发分支。

各成员在自己的功能分支上进行开发，完成阶段性任务并测试后，通过 Pull Request 将代码合并到 `develop`。经过整体测试的稳定版本再合并到 `main`。

## 七、项目构建

项目使用 CMake 生成 Visual Studio 工程。

在项目根目录执行：

```powershell
cmake -S . -B build
```

编译 Debug 版本：

```powershell
cmake --build build --config Debug --parallel 4
```

运行生成的游戏程序，即可启动 TowerExpedition。

---

**TowerExpedition Team**

基于 Cocos2d-x 4.0 的 C++ 游戏开发项目。