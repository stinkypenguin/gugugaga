# Brick Breaker - Boss Edition

> 经典打砖块游戏的全新演绎 —— 瞄准射击、道具连击、Boss 挑战！

## 🎮 游戏简介

Brick Breaker - Boss Edition 是一款基于 **C++ & SFML** 开发的打砖块街机游戏。除了经典的弹球消除砖块玩法外，本作加入了：

- **拖拽瞄准系统**：像弹弓一样拖拽小球，自由选择发射方向和力度
- **6 种砖块类型**：普通砖（1 HP）+ 红/蓝/紫/绿/黑砖（2 HP），击碎后掉落道具
- **5 种道具系统**：穿透、分裂、护盾、治疗、伤害
- **Boss 战**：清除全部砖块后，Boss 登场，带有旋转护盾，血量随难度变化
- **连击系统**：连续击中会改变背景颜色和特效强度
- **三种难度**：普通 / 困难 / 疯狂

## 🎯 游戏截图

> 运行 `brick-v1.exe` 即可体验！

## ✨ 核心特性

### 🧱 砖块系统
| 砖块类型 | 生命值 | 击碎后掉落 |
|---------|--------|-----------|
| Normal  | 1 HP   | 概率掉落道具 |
| Red     | 2 HP   | 掉落道具 |
| Blue    | 2 HP   | 掉落道具 |
| Purple  | 2 HP   | 掉落道具 |
| Green   | 2 HP   | 掉落道具 |
| Black   | 2 HP   | 掉落道具 |

### 🎒 道具系统
| 道具 | 效果 |
|------|------|
| 🟡 **穿透 (Penetrate)** | 球体穿透砖块，持续一段时间 |
| 🔵 **分裂 (Split)** | 球体一分为三，火力全开 |
| 🟢 **护盾 (ShieldBar)** | 在底部生成保护条，防止球掉落 |
| ❤️ **治疗 (Heal)** | 增加一条生命 |
| 💀 **伤害 (Damage)** | 减少一条生命（负面道具） |

### 👾 Boss 战
- 清除所有砖块后自动触发
- Boss 带有 **4 个旋转护盾** 保护
- Boss 血量随难度递增（20 / 30 / 40 HP）
- 每降低 20% HP，Boss 移动速度提升
- 击中 Boss 会掉落道具

### 🔥 连击系统
- 连续击中砖块/Boss 积累连击数
- 连击越高，背景颜色变化越强烈
- 失误一次连击归零

## 🛠 技术栈

| 组件 | 技术 |
|------|------|
| 语言 | C++17 |
| 图形/音频/输入 | SFML 2.6.2 |
| 构建系统 | Visual Studio 2022 (MSBuild) |
| 平台 | Windows (x64 / x86) |
| 音频 | OpenAL (via SFML-Audio) |

## 📦 项目结构

```
brick-v1/
├── brick-v1.cpp              # 🎮 游戏主代码（单文件 ~1200 行）
├── brick-v1.sln              # VS 解决方案文件
├── brick-v1.vcxproj          # VS 项目文件
├── assets/                   # 🖼 游戏资源
│   ├── background.png        #   主菜单背景
│   ├── background2.png       #   Boss 战背景
│   ├── ball.png              #   球体纹理
│   ├── paddle.png            #   挡板纹理
│   ├── boss.png              #   Boss 精灵
│   ├── Purple_Eye.png        #   Boss 护盾
│   ├── brick_*.png           #   6 种砖块纹理
│   ├── penetrate.png         #   穿透道具图标
│   ├── split.png             #   分裂道具图标
│   ├── shield.png            #   护盾道具图标
│   ├── heal.png              #   治疗道具图标
│   ├── damage.png            #   伤害道具图标
│   ├── particle.png          #   粒子纹理
│   ├── arial.ttf             #   字体
│   └── sounds/               # 🔊 音效 & 音乐
│       ├── bgm.ogg           #   背景音乐
│       ├── hit_paddle.wav    #   击中挡板
│       ├── hit_brick.wav     #   击中砖块
│       ├── hit_shield.wav    #   击中护盾
│       ├── hit_boss.wav      #   击中 Boss
│       ├── pickup_buff.wav   #   拾取增益
│       ├── pickup_damage.wav #   拾取负面
│       └── menu_click.wav    #   菜单点击
├── dependencies/
│   └── SFML/                 # SFML 库（头文件 & 静态库）
└── x64/Debug/                # 编译输出
    ├── brick-v1.exe          # 可执行文件
    └── *.dll                 # 运行时依赖
```

## 🚀 快速开始

### 环境要求

- **Windows 10/11**
- **Visual Studio 2022**（Community 版本即可）
- SFML 2.6.2（已包含在 `dependencies/SFML/` 中）

### 构建步骤

1. 克隆仓库：
   ```bash
   git clone <repo-url>
   cd brick-v1
   ```

2. 使用 Visual Studio 2022 打开 `brick-v1.sln`

3. 选择配置 **Debug | x64** 或 **Release | x64**

4. 按 `F7` 构建解决方案

5. 运行生成的 `x64/Debug/brick-v1.exe`

### 直接运行

如果你只是想玩游戏，可以直接运行预编译的 `.exe`：

```bash
cd x64/Debug
./brick-v1.exe
```

> ⚠️ 确保 `assets/` 文件夹和所有 `.dll` 文件与 `.exe` 在同一目录下。

## 🎮 操作指南

### 主菜单
| 按键 | 操作 |
|------|------|
| `↑` `↓` | 切换选项 |
| `Enter` | 确认选择 |
| `Esc` | 返回上级菜单 |

### 游戏中
| 操作 | 说明 |
|------|------|
| **拖拽鼠标** | 从球的位置拖拽，设定发射方向和力度 |
| **释放鼠标** | 发射球体 |
| `←` `→` / `A` `D` | 移动挡板 |
| `P` | 暂停 / 继续 |
| `Esc` | 返回主菜单 |

### 难度选择
| 难度 | Boss HP | 特点 |
|------|---------|------|
| 🟢 Normal | 20 HP | 适合新手 |
| 🟡 Hard | 30 HP | 中等挑战 |
| 🔴 Insane | 40 HP | 极限挑战 |

## 🔧 技术实现亮点

- **单文件架构**：所有游戏逻辑集中在 `brick-v1.cpp` 中（~1200 行），结构清晰，包含完整的 Game 类
- **8 种游戏状态**：MainMenu → DifficultyMenu → HowToPlay → Aiming → Playing → Paused → GameOver → Victory
- **AABB 碰撞检测**：高效的矩形碰撞检测用于球-砖块、球-Boss 交互
- **粒子特效系统**：砖块击中后产生粒子效果
- **球体拖尾渲染**：球体运动轨迹可视化
- **全屏适应**：800×600 逻辑分辨率，自动 letterbox 缩放适配任意窗口大小
- **60 FPS 帧率上限**：稳定流畅的游戏体验

## 📝 待办事项

- [ ] 添加更多 Boss 类型和攻击模式
- [ ] 支持手柄操作
- [ ] 添加分数排行榜
- [ ] 关卡编辑器
- [ ] 更多砖块排列模式

## 📄 许可证

本项目仅供学习和娱乐使用。

---

*Made with ❤️ and SFML*
