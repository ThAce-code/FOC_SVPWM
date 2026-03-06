# 3-Axis Gimbal + Camera Architecture Design

## Goal

Design a 3-axis unlimited-rotation gimbal architecture that is decoupled, portable, and suitable for engineering-scale evolution rather than a one-off prototype.

## Confirmed System Decisions

### Product Positioning

- Upper computer and lower control are separated.
- The upper computer performs visual recognition, target tracking, and mission logic.
- The MCU side performs attitude estimation, stabilization, angle-loop coordination, axis-level speed/current control, and safety fallback.

### High-Level Control Partition

- `RDK X5`
  - Visual recognition
  - Target tracking
  - Target management
  - Mission logic
- `STM32F407VGT6` main controller
  - System mode management
  - Dual-IMU fusion
  - 3-axis coordination
  - Gimbal stabilization
  - 3-axis angle loop
  - Bridge between upper computer and axis nodes
- `3 x STM32G431` identical intelligent axis nodes
  - One node per axis
  - Absolute encoder sampling
  - Speed loop
  - Current loop / FOC / SVPWM
  - Local protection and status reporting

### Mechanical and Electrical Constraints

- Three axes are all direct-drive brushless hollow-shaft gimbal motors.
- `yaw / pitch / roll` are all unlimited rotation.
- Each axis uses an off-axis absolute encoder.
- The payload is light-load.
- The system is battery powered.
- The main power bus is `12V`.

### Sensor Placement

- One IMU at the base.
- One IMU at the camera end.
- The camera-end IMU is locally connected to the `roll` axis node, then forwarded to the main controller over `CAN`.

### Board Topology

- One base main control board.
- Three identical distributed intelligent axis driver boards, placed near each motor.
- Axis boards are intentionally modular and identical for reuse, maintenance, and migration.

### Communication Topology

- `RDK X5 <-> STM32F407VGT6`: `UART @ 921600`
- `STM32F407VGT6 <-> 3 x STM32G431`: `CAN`

### Video Topology

- Camera side uses a native `MIPI` sensor module.
- `MIPI` exists only locally near the camera.
- Video is serialized or bridged locally on the moving camera side.
- Cross-axis transmission uses an engineering-grade high-speed rotating link.
- The base side deserializes or adapts the video stream for the `RDK X5`.
- Native `MIPI` and native long-run `USB` are not treated as the cross-3-axis architecture baseline.

## Architecture Principles

### 1. Semantic Separation

- The upper computer expresses intention, not low-level motor behavior.
- The main controller decides how the gimbal should move safely and smoothly.
- The axis nodes execute local servo control.

### 2. Multi-Layer Decoupling

- Vision and mission logic are decoupled from gimbal stabilization.
- System coordination is decoupled from single-axis servo control.
- Control algorithms are decoupled from MCU peripherals.
- Video transport is decoupled from control transport.

### 3. Portability

- The current `STM32G431 + FOC/SVPWM` project is reused as the software basis of the axis node.
- Axis node software should remain generic enough to be reused across `yaw / pitch / roll`.
- Platform-specific code should be contained within platform adapter layers.

### 4. Fault Containment

- Upper-computer issues should not directly collapse axis-level stability.
- A single axis fault should be handled locally first, then escalated to the main controller.
- Video link design should not contaminate control-link reliability.

## Full System Layering

### L5 Mission and Vision Layer (`RDK X5`)

Responsibilities:

- Target detection and tracking
- Target selection and lock management
- Auto-center, mission mode switching, and upper-level logic
- Output semantic gimbal commands to the main controller

Outputs:

- Gimbal mode request
- Target angle request or target angular-rate request
- Tracking validity and confidence
- Mission control commands

Non-responsibilities:

- No direct motor-current command
- No direct FOC participation
- No axis-driver timing control

### L4 System Coordination Layer (`STM32F407VGT6`)

Responsibilities:

- Receive commands from `RDK X5`
- Fuse base IMU and camera-end IMU
- Maintain gimbal mode state machine
- Perform 3-axis stabilization and 3-axis coordination
- Run 3-axis angle loop
- Convert semantic commands into per-axis targets for distributed nodes
- Aggregate status from all axis nodes and publish system state upward

Outputs:

- Per-axis target rate or torque-related references to axis nodes
- System status and diagnostics to `RDK X5`

### L3 Axis Servo Layer (`3 x STM32G431`)

Responsibilities:

- Absolute encoder sampling
- Local speed loop
- Local current loop and FOC/SVPWM
- Motor driver protection
- Axis-local health reporting
- Camera-end IMU acquisition on the `roll` node and forwarding to the main controller

Outputs:

- Motor PWM / SVPWM
- Axis state over `CAN`

### L2 Device Abstraction Layer

Responsibilities:

- IMU abstraction
- Encoder abstraction
- CAN / UART abstraction
- ADC / PWM / timer abstraction
- Local driver IC abstraction

### L1 Hardware Layer

Responsibilities:

- MCU peripherals
- Power stage
- Sensors
- Rotating interconnects
- Battery and power tree

## Hardware Architecture

### Base Side

Includes:

- `RDK X5`
- Main controller board based on `STM32F407VGT6`
- Base IMU
- Battery and `12V` main power distribution
- High-speed video receive or deserialization side

Responsibilities:

- Visual processing
- System coordination
- Power entry
- Global diagnostics and telemetry

### Axis Node Boards

Each axis board is identical in design and differs only by configuration:

- Axis ID
- Motor electrical parameters
- Encoder ratio and polarity
- Mechanical limits and calibration values

Each axis board includes at minimum:

- `STM32G431`
- 3-phase driver stage
- Current sampling
- Absolute encoder interface
- CAN transceiver
- Local voltage and current protection

### Rotating Interconnect Strategy

Cross-axis rotating interconnects should prioritize:

- `12V` power
- `CAN`
- Low-speed auxiliary signals
- Engineering-grade high-speed video link

They should avoid using long three-phase motor lines as the primary cross-axis architecture.

## Video Architecture

### Chosen Direction

- The camera uses a native `MIPI` sensor module.
- Native `MIPI` is kept local to the camera-side electronics.
- Camera-side electronics serialize or bridge the video for rotating transmission.
- The video path across the three unlimited-rotation axes is treated as an independent high-speed rotating subsystem.

### Why This Direction Was Chosen

- All three axes are unlimited rotation.
- The `RDK X5` remains fixed at the base.
- Native `MIPI` is poorly suited to cross multiple rotating joints directly.
- Native long-run `USB` is not preferred as a product-level baseline for a 3-axis unlimited-rotation architecture.
- A dedicated serialized high-speed path is more engineering-oriented and maintainable.

### Design Implications

- Video architecture must be designed independently from control architecture.
- The rotating video path must be treated as a dedicated subsystem with its own integrity, EMI, and connector budget.
- Control failure and video failure should degrade differently.

## Control Architecture

### Upper to Lower Command Ownership

- `RDK X5` owns mission intent.
- `STM32F407VGT6` owns system-level gimbal control.
- `STM32G431` axis nodes own axis-local servo execution.

### Closed-Loop Partition

- System-level angle coordination and stabilization: main controller
- Axis speed loop: axis node
- Axis current loop / FOC: axis node

### Why This Partition Was Chosen

- Dual-IMU stabilization is easier when coordinated centrally.
- Cross-axis coupling and horizon stabilization belong to the main controller.
- `CAN` is appropriate for target exchange but not for remote FOC timing.
- Identical axis nodes become highly reusable.

## Software Architecture

### `RDK X5` Software Modules

- `vision/tracker`
- `strategy/target_manager`
- `adapter/gimbal_link_uart`
- `ui/telemetry`

### Main Controller (`STM32F407VGT6`) Software Modules

- `command_router`
- `mode_manager`
- `attitude_estimator`
- `stabilizer`
- `angle_controller`
- `axis_command_mapper`
- `can_node_manager`
- `telemetry_service`
- `safety_monitor`

### Axis Node (`STM32G431`) Software Modules

- `axis_comm_can`
- `encoder_if`
- `speed_controller`
- `motor_driver`
- `foc_adapter`
- `axis_safety`
- `axis_state_reporter`

## Recommended Interface Model

### Upper Computer to Main Controller

Recommended semantic commands:

- `IDLE`
- `LOCK`
- `CENTER`
- `TRACK_ANGLE`
- `TRACK_RATE`
- `SAFE_STOP`

Recommended command object content:

- mode
- source
- sequence number
- timestamp
- target angle
- target angular rate
- max rate and max acceleration constraints
- tracking validity and confidence
- timeout

### Main Controller to Axis Nodes

Recommended node-target semantics:

- target rate
- optional torque-related or feedforward term
- mode enable mask
- timeout
- sequence number

The main controller should not send raw PWM requests over `CAN`.

### Axis Nodes to Main Controller

Recommended status content:

- node online state
- encoder angle
- axis speed
- current-loop status
- bus voltage and local temperature
- fault flags
- camera-end IMU data on the `roll` node

## Scheduling Architecture

### Main Controller (`STM32F407VGT6`)

Recommended scheduling:

- `SysTick`: system tick and medium-frequency control tasks
- Main loop scheduler: angle-related slow tasks, communication services, mode management, telemetry, and background tasks
- Dedicated peripheral interrupts: UART reception and CAN reception with minimal ISR work

### Axis Nodes (`STM32G431`)

Recommended scheduling:

- PWM / ADC synchronized interrupt: current loop and FOC
- `SysTick` or dedicated medium-frequency tick: speed loop and estimator-like support logic if needed
- Main loop scheduler: CAN communication, diagnostics, calibration support, and non-critical services

### Reuse Strategy

- The current `FOC_SVPWM` codebase should evolve toward the generic axis-node software base.
- The existing scheduler style may continue for slow tasks.
- FOC must remain synchronized to PWM / ADC timing rather than generic tick scheduling.

## Fault Handling and Degradation Strategy

### Fault Levels

- Level 1: recoverable warning
- Level 2: degraded functionality
- Level 3: safe fault

### Representative Fault Sources

- Upper-computer command timeout
- Tracking invalid while communication remains alive
- IMU invalid
- Encoder invalid
- Overcurrent
- Driver fault
- Motor stall or persistent large error
- Thermal fault

### Degradation Policy

- Short command timeout: enter hold mode and keep stabilization
- Long command timeout: enter safe lock or center mode according to configuration
- Axis-local fault: axis node reports immediately, main controller decides system-level downgrade
- Video-link fault should not automatically imply motor shutdown unless mission policy requires it

## Calibration and Parameter Strategy

### Required Calibration Items

- IMU bias calibration
- Encoder zero calibration
- Encoder polarity and mapping verification
- Electrical parameter matching for each axis node
- Mechanical center and limit configuration

### Parameter Categories

- Control parameters
- Device parameters
- Safety parameters
- Communication parameters
- Calibration parameters

### Storage Strategy

- Runtime parameters in RAM
- Persistent parameters in non-volatile memory
- Factory defaults retained separately from current tuned values

## Portability Strategy

### Portable Assets

- Axis-node control components
- CAN protocol definitions
- Main-controller control semantics
- Upper-computer semantic command model

### Platform-Bound Assets

- STM32 peripheral initialization
- Board-specific driver mappings
- Video serializer and deserializer implementation details
- Battery and power-management circuitry

### Migration Goals

- Replace a sensor without rewriting control policy
- Replace the main controller without rewriting axis-node FOC
- Replace the video transport implementation without breaking the control protocol

## Recommended Development Sequence

1. Stabilize the current `STM32G431` software as a generic single-axis intelligent node.
2. Define `CAN` protocol between main controller and axis nodes.
3. Build the `STM32F407VGT6` main-controller software skeleton.
4. Bring up one axis node plus main controller over `CAN`.
5. Integrate base IMU and camera-end IMU forwarding.
6. Implement centralized angle-loop coordination and stabilization.
7. Expand from one axis to three identical nodes.
8. Integrate the `RDK X5` UART control link.
9. Integrate the engineered rotating high-speed video link.

## Final Recommendation

The recommended architecture is a distributed 3-layer control system:

- `RDK X5` for vision and mission intent
- `STM32F407VGT6` for system-level stabilization and coordination
- `3 x STM32G431` identical intelligent axis nodes for local servo control

This architecture best satisfies the stated goals:

- decoupling between vision, coordination, and actuation
- strong portability through explicit interfaces and module boundaries
- suitability for 3-axis unlimited-rotation mechanics
- compatibility with engineering-grade video transport design
- maximum reuse of the current `FOC_SVPWM` project as an axis-node software base

## Notes

- This workspace is not currently a Git repository, so the design document cannot be committed here.
- The next recommended step is to turn this design into an implementation plan, with separate plans for:
  - main controller software architecture
  - axis-node software refactor from the current `FOC_SVPWM` project
  - `CAN` protocol definition
  - hardware board partitioning and interface signals
