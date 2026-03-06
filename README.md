# FOC_SVPWM

## 项目简介

本项目当前聚焦于 **三轴云台系统中的单轴电驱节点固件**，目标是把现有的 `STM32G431 + FOC/SVPWM` 工程整理为可复用、可移植的智能轴驱动基础。它不是整机全部软件，而是未来三轴云台里 `yaw / pitch / roll` 三块相同驱动板的软件起点。

在整体系统中：
- `RDK X5` 负责视觉识别、目标跟踪与任务策略
- `STM32F407VGT6` 主控板负责双 IMU 融合、三轴协调与角度环
- 本仓库对应的 `STM32G431` 轴节点负责 **本轴编码器采样、速度环、电流环、FOC/SVPWM 与本地保护**

## 系统架构

下面这张图对应当前已经收敛的分布式系统方案：

```mermaid
flowchart TB
    subgraph L5["L5 上位机任务层（RDK X5）"]
        X5["RDK X5\n视觉识别 / 目标跟踪 / 任务策略\n输出目标语义：角度 / 角速度 / 模式"]
    end

    subgraph L4["L4 系统协调层（基座主控板）"]
        F407["STM32F407VGT6\n双 IMU 融合 / 模式管理 / 三轴协调\n角度环 / 稳定控制 / 协议桥接"]
        BaseIMU["基座 IMU"]
    end

    subgraph L3["L3 执行层（3 个智能轴节点）"]
        YawNode["Yaw 轴节点\nSTM32G431\n编码器采样 / 速度环 / FOC / 保护"]
        PitchNode["Pitch 轴节点\nSTM32G431\n编码器采样 / 速度环 / FOC / 保护"]
        RollNode["Roll 轴节点\nSTM32G431\n编码器采样 / 速度环 / FOC / 保护\n相机端 IMU 转发"]
    end

    subgraph Actuators["执行机构与传感器"]
        YawMotor["Yaw 电机 + 离轴绝对值编码器"]
        PitchMotor["Pitch 电机 + 离轴绝对值编码器"]
        RollMotor["Roll 电机 + 离轴绝对值编码器"]
        CamIMU["相机端 IMU"]
    end

    subgraph Video["视频链路（独立于控制链路）"]
        Camera["MIPI 传感器模组"]
        SerDes["相机端串化 / 桥接"]
        RotLink["三轴无限位高速旋转视频链路"]
        VideoRx["基座端解串 / 视频适配"]
    end

    X5 <-->|"UART 921600\nGimbalCommand / GimbalState"| F407
    BaseIMU --> F407

    F407 <-->|"CAN\n目标指令 / 状态 / 诊断"| YawNode
    F407 <-->|"CAN\n目标指令 / 状态 / 诊断"| PitchNode
    F407 <-->|"CAN\n目标指令 / 状态 / 诊断"| RollNode

    YawNode --> YawMotor
    PitchNode --> PitchMotor
    RollNode --> RollMotor

    CamIMU --> RollNode

    Camera --> SerDes
    SerDes --> RotLink
    RotLink --> VideoRx
    VideoRx --> X5
```

这张图强调两个关键点：
- **控制链路与视频链路相互独立**
- **FOC / 速度环下沉到轴节点，角度环与三轴协调保留在主控板**

## 电驱部分定位

本仓库重点解决的是云台电驱闭环中最底层、最实时的一层：
- 无刷直驱云台电机控制
- 三相电流采样与 PWM/SVPWM 输出
- 基于 FOC 的力矩控制
- 本轴速度环执行
- 编码器角度反馈接入
- 过流、失联、异常状态下的本地保护

后续三轴系统会采用 **3 块完全相同的智能轴驱动板**，每块板都基于本仓库的软件框架演进。

## 当前仓库结构

- `Core/Inc`, `Core/Src`：STM32CubeMX 生成的启动、外设、中断与主循环框架
- `components/FOC`：当前已抽出的 FOC/SVPWM 算法组件
- `Drivers/`：STM32 HAL / CMSIS 驱动
- `cmake/`：ARM GCC 工具链与 CubeMX 的 CMake 集成
- `docs/plans`：架构设计与实施计划
- `docs/interfaces`：后续 UART / CAN / 状态机接口文档
- `docs/bringup`：后续上电调试与联调清单

## 当前开发方向

当前规划是把该工程逐步演进为：
- 单轴智能驱动节点
- 保持 FOC 运行在 PWM/ADC 同步快环
- 使用 `SysTick` 负责中频控制节拍
- 使用 `CAN` 与主控板通信
- 通过统一接口封装电机驱动、编码器、速度环和状态上报

## 构建方式

```bash
cmake --preset Debug
cmake --build --preset Debug
```

如需 Release 构建：

```bash
cmake --preset Release
cmake --build --preset Release
```

## 相关文档

- 总体架构：`docs/plans/2026-03-06-3axis-gimbal-architecture-design.md`
- 实施计划：`docs/plans/2026-03-06-3axis-gimbal-implementation-plan.md`

## 当前状态说明

本仓库已经完成 FOC 组件抽离与三轴云台电驱架构收敛，下一阶段将重点推进：
- `CAN` 协议定义
- 单轴节点模块化改造
- 编码器与速度环接入
- 本地安全状态机与节点上报
