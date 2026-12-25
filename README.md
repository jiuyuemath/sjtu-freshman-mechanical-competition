# 上海交通大学新生机械创意大赛｜亚军项目

**Freshman Mechanical Competition · School of Mechanical Engineering, Shanghai Jiao Tong University**

> 🥈 本项目为“潍柴动力杯”第十四届上海交通大学机械与动力工程学院新生机械创意大赛参赛作品，最终获得第二名（亚军）。项目由机械建模与控制代码两部分组成，机器人采用麦克纳姆轮底盘、摩擦轮式发射装置和舵机供弹机构。

## English Overview

This repository contains our runner-up project for the Freshman Mechanical Competition hosted by the School of Mechanical Engineering at Shanghai Jiao Tong University. The project consists of two parts: mechanical modeling and control firmware.

The robot is built around an Arduino Uno with a Qiguopai expansion/driver board and is remotely operated with a Qiguopai controller. Its mecanum-wheel chassis supports forward, backward, rotational, and lateral motion. A dual-motor friction-wheel launcher propels foam projectiles, while MG90S 360-degree servos operate the ammunition-feeding mechanism.

The mechanical design includes laser-cut base plates, slide rails, and spacers, together with 3D-printed components such as feeding trays and support structures. The firmware provides omnidirectional chassis control, two-level launch-motor speed control, servo actions, a timed automatic sequence, and software safety functions including emergency stop and connection-loss protection.

One notable design iteration addressed excessive friction in the feeding tray. We cut a plastic garbage-bag handle into a ring and fitted it inside the tray to create a smoother contact surface for the balls, paddles, and tray wall. This simple low-friction liner worked very well in testing and remained in the final design.

In our practical tests, the friction-wheel launcher delivered medium-to-high accuracy and a high maximum range. It was easy to achieve the expected results when extreme precision was not required, although its precision ceiling was lower than that of a well-engineered catapult. These are qualitative observations rather than standardized benchmark results.

## 赛事背景

本届赛题为 **“破壁攻城战”**。红、蓝两队分别驻守中央城墙两侧，通过越墙抛射、穿孔直射和防御拦截展开 **1V1 攻防**。每场比赛连续计时 **5 分钟**，最终得分更高的一方获胜。

### 场地与得分方式

| 项目 | 手册规定 |
| --- | --- |
| 比赛主区域 | 5500 mm × 2500 mm |
| 中央城墙 | 两座并排的城墙，各高 600 mm，间隔 400 mm |
| 地面穿孔 | 使用红、蓝小球；小球停留在中央区每个计 10 分，停留在对方城内每个计 15 分 |
| 高空投石 | 使用黄色小球；打入对方外城、内城、瞭望塔分别计 30、50、70 分 |
| 比赛小球 | 官方统一提供的 EVA 球，直径均为 30 mm，单颗质量约 3 g |

### 车检关键约束

| 项目 | 上限或要求 |
| --- | --- |
| 静态尺寸 | 不超过 400 mm × 400 mm × 350 mm |
| 动态尺寸 | 不超过 500 mm × 500 mm × 450 mm |
| 整车重量 | 不超过 3 kg，包含电池及所有比赛机构 |
| 电路电压 | 任意两点间额定电压不得超过 12 V |
| 发射速度 | 小球发射速度不得超过 15 m/s |
| 控制方式 | 仅限无线遥控，如蓝牙、PS2 手柄等 |

完整规则见 [`2026 新生机械赛赛事手册（新版）`](docs/competition-manual-2026.pdf)。本仓库收录当前提供的新版手册，实际规则仍应以组委会最新正式发布并生效的文件与公告为准。

## 方案概览

| 子系统 | 设计方案 |
| --- | --- |
| 主控 | Arduino Uno，扩展奇果派驱动板 |
| 遥控 | 奇果派手柄与蓝牙模块，程序通过 `PS2X_lib` 读取手柄输入 |
| 底盘 | 四轮麦克纳姆底盘，支持前进、后退、旋转和横向平移 |
| 发射 | 双电机摩擦轮式发射装置，支持启停和转速档位控制 |
| 供弹 | MG90S 360° 舵机驱动供弹机构 |
| 执行器驱动 | 项目硬件包含 BTS7960 驱动板，复现时需按实物核对具体接线 |
| 制造 | 激光切割与 3D 打印相结合 |

## 实物照片与设计演进

### 最终版：双发射机构

**整车前视**

![最终版双发射机构整车前视](docs/images/final-robot-front.jpg)

**整车俯视**

![最终版双发射机构整车俯视](docs/images/final-robot-top.jpg)

**整车侧视**

![最终版双发射机构整车侧视](docs/images/final-robot-side.jpg)

[观看最终版双发射机构演示视频](docs/videos/final-dual-launcher.mp4)

### 设计演进与测试记录

| 阶段或方案 | 资料 | 说明 |
| --- | --- | --- |
| 初版：滑梯平射 | [演示视频](docs/videos/initial-slide-launcher.mp4) | 早期滑梯平射方案 |
| 最终版：双发射机构 | [演示视频](docs/videos/final-dual-launcher.mp4) | 最终采用的双发射机构 |
| 速射测试 | [测试视频](docs/videos/rapid-fire-test.mp4) | 连续发射测试记录 |
| 防空网原型 | [测试视频](docs/videos/anti-air-net-prototype.mp4) | 测试设计，最终未采用 |
| 侧面防护原型 | [测试视频](docs/videos/side-defense-prototype.mp4) | 测试设计，最终未采用 |

视频可在 GitHub 中点击链接播放或下载。

**防空网测试原型（最终未采用）**

![防空网测试原型](docs/images/anti-air-net-prototype.jpg)

## 发射装置与设计表现

本设计采用**摩擦轮式发射方案**。两个发射电机带动摩擦轮旋转，泡沫球经过摩擦轮时获得速度并射出。程序可以控制两个发射电机的启停和转速档位，并配合供弹舵机完成发射流程。

根据队伍的实际测试与比赛体验：

- **精准性中等偏上**，能够满足常规比赛任务要求。
- 在对命中精度要求不高的情况下，**很容易达到预期效果**，方案具有较好的易用性和复现性。
- **射程上限较高**，具有较大的射程调节余量。
- 极限精度仍受摩擦轮一致性、供弹状态、球体差异和机械装配等因素影响，**精度上限不如设计优良的投石机方案**。

上述结论为定性总结，当前资料中未包含标准化测距、散布半径或重复命中率数据。

### 比赛发射物

- 类型：EVA 泡沫球。
- 单颗质量：约 **3 g**，与新版赛事手册一致。
- 直径：**3 cm（30 mm）**，与赛事手册第 3.2.5 节的规定一致。

## 机械设计与制造

机械部分采用激光切割与 3D 打印相结合的制造方式：

| 制造方式 | 主要部件 |
| --- | --- |
| 激光切割 | 底板、垫板、滑轨、垫片及其他板状结构 |
| 3D 打印 | 供弹弹盘、支撑结构及其他非标零件 |

激光切割件的推荐板材厚度如下：

| 部件 | 厚度 |
| --- | ---: |
| 底板 | **4 mm** |
| 垫板 | **2 mm** |
| 其他激光切割件 | **3 mm** |

`models/` 目录共包含 **35 个 SolidWorks 零件文件（`.SLDPRT`）**，保留了原始中文文件名，便于与比赛时期的设计资料对应。

| 模型分类 | 数量 | 内容示例 |
| --- | ---: | --- |
| 导轨 | 4 | L80、L100、L150、L200 导轨 |
| 弹盘 | 4 | 弹盘、弹盘 ex、扇孔弹盘、扇孔弹盘 ex |
| 拨片 | 8 | D1.7–D2.2 拨片及部分加长版本 |
| 支撑柱 | 6 | H37、H40、H63、H120、H132、H200 支撑柱 |
| 其他零件 | 13 | 底板、垫板、挡板、螺柱、插销等 |

使用支持 `.SLDPRT` 的 SolidWorks 版本即可打开零件，实际版本兼容性以本机软件为准。当前仓库不包含装配体（`.SLDASM`）、工程图（`.SLDDRW`）、渲染图或直接用于加工的 DXF、STL 文件；重新制造前需从模型导出对应格式并核对尺寸。

### 弹盘减摩环：沿用至终版的改进

早期测试中，拨片带动球在弹盘内转动时，球、拨片与盘内壁之间存在较大的摩擦，影响转动和供弹的顺畅性。

为解决这一问题，我们将一段**垃圾袋塑料提手**剪下，制成环形衬圈并安装在弹盘内侧。较光滑的塑料表面替代了部分原有接触面，减少了球、拨片与打印盘壁之间的直接摩擦。这个结构简单、成本很低的改进在实际测试中效果很好，因此一直沿用到了最终版弹盘。

**减摩环所用塑料提手材料**

![用于制作减摩环的垃圾袋塑料提手材料](docs/images/garbage-bag-handle-material.jpg)

**最终版弹盘顶部**

![最终版弹盘顶部实物](docs/images/feeding-tray-top.jpg)

**最终版弹盘侧面**

![最终版弹盘侧面实物](docs/images/feeding-tray-side.jpg)

## 控制程序

控制程序位于 [`firmware/robot_controller/robot_controller.ino`](firmware/robot_controller/robot_controller.ino)。原始程序已按 Arduino 草图规范更名并放入同名目录，**控制逻辑未作修改**。

### 主要功能

- 奇果派手柄无线遥控、输入读取、断连保护与自动重连。
- 麦克纳姆轮底盘的全向运动，包括横向平移。
- 摇杆死区、输入曲线、速度渐变和短时反向制动。
- 两个摩擦轮发射电机的启停与两档速度控制。
- 两组舵机执行机构的动作、复位和冷却状态控制。
- 前进、横移、旋转组成的定时自动动作序列。
- 紧急停止和 L2 高速档 8 秒限时保护。

### 手柄操作

| 手柄输入 | 功能 |
| --- | --- |
| 左摇杆 Y 轴 | 前进、后退 |
| 左摇杆 X 轴 | 底盘旋转 |
| 右摇杆 X 轴 | 左右横向平移 |
| `R1`（按住） | 使能手动底盘运动 |
| 十字键上、下 | 固定速度前进、后退 |
| 十字键左、右 | 固定速度旋转 |
| `TRIANGLE` | 触发 `throwServo` 对应的供弹／发射执行动作 |
| `CROSS` | 触发 `aimServo` 对应的辅助执行动作 |
| `L1`（按住） | 摩擦轮低速档，当前代码输出 1390 μs |
| `L2`（按住） | 摩擦轮高速档，当前代码输出 1500 μs；持续 8 秒后自动降至低速档 |
| `SQUARE` | 启动定时自动动作序列 |
| `START` | 进入紧急停止；再次按下时尝试解除 |

解除紧急停止前，程序会检查手柄连接是否正常、`R1` 是否松开，以及双摇杆是否回到死区范围内。

## 引脚与通道定义

以下内容来自当前代码，用于说明程序接口，并不替代完整的实物接线图。

| 模块 | 代码信号 | 引脚或地址 |
| --- | --- | --- |
| 手柄接收接口 | `CLK` | D13 |
| 手柄接收接口 | `CMD` | D11 |
| 手柄接收接口 | `DAT` | D12 |
| 手柄接收接口 | `ATT` | D10 |
| 舵机 1（`throwServo`） | PWM | D6 |
| 舵机 2（`aimServo`） | PWM | D5 |
| 摩擦轮控制 1 | PWM／脉宽输出 | D8 |
| 摩擦轮控制 2 | PWM／脉宽输出 | D9 |
| 扩展电机驱动板 | I²C 地址 | `0x60` |

底盘电机通道映射如下：

| 电机 | 正转通道 | 反转通道 |
| --- | ---: | ---: |
| M1／左前 | 8 | 9 |
| M2／右前 | 11 | 10 |
| M3／左后 | 12 | 13 |
| M4／右后 | 15 | 14 |

### 复现时需要核对的硬件差异

1. 当前代码使用 `Emakefun_MotorDriver` 操作扩展驱动板。复现时需确认实际奇果派驱动板与该库、I²C 地址 `0x60` 及通道映射相匹配。
2. 当前代码将 D8、D9 作为 **ESC 电调信号输出**，停止、低速和高速分别为 1000、1390、1500 μs。若实物通过 BTS7960 直接驱动发射电机，应根据 BTS7960 的实际接线和控制逻辑修改程序，不能直接照搬 ESC 控制参数。
3. 对 360° 连续旋转 MG90S 舵机，`Servo.write()` 的写入值通常对应转向与速度，而不是绝对角度。中立点、方向和供弹时间需要根据实物校准。

## 编译与上传

### 依赖库

- `PS2X_lib`：读取手柄输入。
- `Emakefun_MotorDriver`：操作扩展电机驱动板。
- `Servo`：Arduino 标准舵机库，当前代码也用于产生摩擦轮控制脉宽。
- `math.h`：数学函数支持。

### 操作步骤

1. 安装 Arduino IDE 和上述依赖库。
2. 打开 `firmware/robot_controller/robot_controller.ino`。
3. 开发板选择 **Arduino Uno**，并选择实际连接的串口。
4. 对照实物检查手柄接口、驱动板地址、舵机、发射电机和底盘电机的接线。
5. 先断开发射机构并架空底盘，在无负载条件下编译、上传和测试。
6. 确认急停、手柄断连保护、电机方向和舵机动作正常后，再逐步进行发射测试。
7. 串口监视器设置为 **9600 波特率**，可查看手柄、底盘和安全状态日志。

## 仓库结构

```text
.
├── models/                              # SolidWorks 机械零件模型
│   ├── 导轨/                            # 4 种长度的导轨
│   ├── 弹盘/                            # 弹盘与扇孔弹盘
│   ├── 拨片/                            # 不同规格的拨片
│   ├── 支撑柱/                          # 不同高度的支撑柱
│   └── *.SLDPRT                         # 底板、挡板、螺柱等其他零件
├── docs/
│   ├── competition-manual-2026.pdf       # 2026 新生机械赛赛事手册（新版）
│   ├── images/                          # 项目实物、弹盘与设计原型照片
│   └── videos/                          # 演示与测试视频
├── firmware/
│   └── robot_controller/
│       └── robot_controller.ino         # Arduino Uno 控制程序
├── .gitattributes                       # 文本与二进制文件的 Git 规则
├── .gitignore                           # 临时文件、构建产物和敏感名单忽略规则
├── LICENSE                              # MIT License
└── README.md
```

## 安全提示

- 测试时确保摩擦轮、供弹机构和发射方向上没有人员或障碍物，不得将发射装置指向人员或动物。
- 首次测试请架空底盘，并优先使用无负载、低速度方式验证控制逻辑。
- 软件断连保护和紧急停止不能替代独立的硬件急停、保险和可靠供电。
- 自动动作由固定时间控制，不含位置闭环；电量、场地和负载变化都会影响实际运动距离。
- 摩擦轮转速较高，装调和测试时应避免手指、头发或衣物接近旋转部件。

## 团队

**亚军颁奖合影（左起：张扬、俞俊一、万昊南、黄明威、崔丁）**

![团队亚军颁奖合影](docs/images/team-runner-up-2026.png)

| 成员 | 分工 |
| --- | --- |
| 崔丁 | 队长，主要负责机械构建与设计 |
| 张扬 | 绘图 |
| 俞俊一 | 团队成员 |
| 万昊南 | 操作与 Vibe Coding |
| 黄明威 | 装填 |

## 文件说明与许可

本仓库保留比赛原始模型和控制逻辑，仅进行了目录整理、代码文件更名及说明文档补充。

本项目采用 [MIT License](LICENSE)，版权所有 © 2026 Cui Ding。使用、修改和再分发本项目时，请保留原版权及许可声明。

`docs/competition-manual-2026.pdf` 仅作为赛事资料收录，其权利归原权利人所有，不适用本项目的 MIT 许可证。获奖名单不属于本仓库的公开内容。
