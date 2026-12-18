# 上海交通大学新生机械赛｜亚军项目

**Freshman Mechanical Competition · School of Mechanical Engineering, Shanghai Jiao Tong University**

> 🥈 本项目为上海交通大学机械与动力工程学院新生机械赛参赛作品，最终获得第二名（亚军）。项目成果由机械建模与控制代码两部分组成。

## English Overview

This repository contains our runner-up project for the Freshman Mechanical Competition hosted by the School of Mechanical Engineering at Shanghai Jiao Tong University. It consists of two parts: SolidWorks CAD models and Arduino-based control firmware.

The CAD directory contains 35 part files organized by component type. The firmware implements PS2 controller input, mecanum-wheel driving, launcher and aiming servos, friction-wheel control, a timed automatic sequence, and several software safety mechanisms.

## 仓库结构

```text
.
├── models/                              # SolidWorks 机械零件模型
│   ├── 导轨/                            # L80、L100、L150、L200 导轨
│   ├── 弹盘/                            # 弹盘与扇孔弹盘
│   ├── 拨片/                            # 不同规格的拨片
│   ├── 支撑柱/                          # 不同高度的支撑柱
│   └── *.SLDPRT                         # 底板、挡板、螺柱等其他零件
├── firmware/
│   └── robot_controller/
│       └── robot_controller.ino         # Arduino 控制程序
├── .gitattributes                       # 文本与二进制文件的 Git 规则
├── .gitignore                           # 临时文件和构建产物忽略规则
└── README.md
```

## 机械模型

模型目录共包含 **35 个 SolidWorks 零件文件（`.SLDPRT`）**，保留了原始中文文件名，便于与比赛时期的设计资料对应。

| 分类 | 数量 | 内容示例 |
| --- | ---: | --- |
| 导轨 | 4 | L80、L100、L150、L200 导轨 |
| 弹盘 | 4 | 弹盘、弹盘 ex、扇孔弹盘、扇孔弹盘 ex |
| 拨片 | 8 | D1.7–D2.2 拨片及部分加长版本 |
| 支撑柱 | 6 | H37、H40、H63、H120、H132、H200 支撑柱 |
| 其他零件 | 13 | 底板、垫板、挡板、螺柱、插销等 |

使用支持 `.SLDPRT` 的 SolidWorks 版本即可打开零件。原始文件未注明 SolidWorks 版本，实际兼容性请以本机软件为准。

当前仓库仅包含零件模型，不包含装配体（`.SLDASM`）、工程图（`.SLDDRW`）或渲染图。

## 控制程序

控制程序位于 [`firmware/robot_controller/robot_controller.ino`](firmware/robot_controller/robot_controller.ino)。为便于使用 Arduino IDE 打开，原始 `v6.7.6.5.cpp` 已按 Arduino 草图规范更名并放入同名目录，**代码内容未作修改**。

### 主要功能

- 基于 PS2 手柄的无线遥控与自动重连。
- 麦克纳姆轮底盘的前进、后退、横移和旋转控制。
- 摇杆死区、输入曲线、速度渐变与短时反向制动。
- 抛射舵机和瞄准舵机的状态机控制。
- 双摩擦轮电调的两档速度控制。
- 前进、横移、旋转组成的定时自动动作序列。
- 手柄断连保护、紧急停止和 L2 档 8 秒限时保护。

### 手柄操作

| 手柄输入 | 功能 |
| --- | --- |
| 左摇杆 Y 轴 | 前进、后退 |
| 左摇杆 X 轴 | 旋转 |
| 右摇杆 X 轴 | 左右横移 |
| `R1`（按住） | 使能手动底盘运动 |
| 十字键上、下 | 固定速度前进、后退 |
| 十字键左、右 | 固定速度旋转 |
| `TRIANGLE` | 触发抛射舵机动作 |
| `CROSS` | 触发瞄准舵机动作 |
| `L1`（按住） | 摩擦轮低速档，输出 1390 μs |
| `L2`（按住） | 摩擦轮高速档，输出 1500 μs；持续 8 秒后自动降至低速档 |
| `SQUARE` | 启动定时自动动作序列 |
| `START` | 进入紧急停止；再次按下时尝试解除 |

解除紧急停止前，程序会检查手柄连接是否正常、`R1` 是否松开，以及双摇杆是否回到死区范围内。

### 引脚定义

| 模块 | 信号 | 引脚或地址 |
| --- | --- | --- |
| PS2 接收器 | `CLK` | D13 |
| PS2 接收器 | `CMD` | D11 |
| PS2 接收器 | `DAT` | D12 |
| PS2 接收器 | `ATT` | D10 |
| 抛射舵机 | PWM | D6 |
| 瞄准舵机 | PWM | D5 |
| 摩擦轮电调 1 | PWM | D8 |
| 摩擦轮电调 2 | PWM | D9 |
| Emakefun 电机驱动板 | I²C 地址 | `0x60` |

电机驱动板通道映射如下：

| 电机 | 正转通道 | 反转通道 |
| --- | ---: | ---: |
| M1／左前 | 8 | 9 |
| M2／右前 | 11 | 10 |
| M3／左后 | 12 | 13 |
| M4／右后 | 15 | 14 |

### 依赖库

- `PS2X_lib`：读取 PS2 手柄输入。
- `Emakefun_MotorDriver`：驱动 Emakefun 电机驱动板，请使用与实际硬件匹配的库版本。
- `Servo`：Arduino 标准舵机库，同时用于舵机与电调信号输出。
- `math.h`：数学函数支持。

### 编译与上传

1. 安装 Arduino IDE，并安装上述依赖库。
2. 打开 `firmware/robot_controller/robot_controller.ino`。
3. 根据实际主控板选择开发板与端口。原始资料未注明具体主控板型号，不要直接套用其他硬件的板型设置。
4. 对照引脚表检查接线、电平、电源和电机驱动板地址。
5. 先在无负载条件下编译、上传并测试，再逐步接入底盘和抛射机构。
6. 串口监视器波特率设置为 **9600**，可查看手柄、底盘和安全状态日志。

### 安全提示

- 首次测试时请架空底盘，并确保摩擦轮、抛射机构及其运动范围内没有人员或障碍物。
- 上电后程序会以 1000 μs 输出对电调进行约 3 秒的初始化；仍应根据实际电调说明确认启动和校准流程。
- 软件断连保护和紧急停止不能替代独立的硬件急停、保险和可靠供电。
- 自动动作由固定时间控制，不含位置闭环；场地、电量和负载变化都可能影响实际运动距离。

## 文件说明与许可

本仓库保留了比赛原始模型和控制逻辑，仅进行了目录整理、代码文件更名及说明文档补充。

当前尚未添加开源许可证。若计划公开仓库或允许他人复用，请由团队成员确认后添加合适的 `LICENSE` 文件。
