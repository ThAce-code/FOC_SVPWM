# 3-Axis Gimbal Implementation Plan

> **For Claude:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Turn the current `STM32G431 + FOC_SVPWM` codebase into the first reusable intelligent axis-node firmware, while freezing the interfaces needed by the future `STM32F407VGT6` main controller and `RDK X5` upper computer.

**Architecture:** Implement the system in layers. First lock protocol and module boundaries in docs. Then refactor the current repository into a generic single-axis node with `CAN`, encoder input, speed loop, and FOC adapter. Keep FOC on PWM/ADC timing, move medium-rate control to `SysTick`, and keep slow services in the cooperative scheduler.

**Tech Stack:** STM32CubeMX-generated STM32G4 HAL, C11, CMake + Ninja, existing `components/FOC`, future `CAN` and UART protocol docs.

---

## Assumptions and Constraints

- This workspace is not a Git repository, so "commit" steps become local checkpoints unless the project is moved into Git first.
- The current repository is used as the **axis-node** firmware base, not the `STM32F407VGT6` main-controller firmware base.
- Validation in this workspace uses successful compilation via CMake presets rather than unit tests, because the project currently has no test framework.
- Main-controller and `RDK X5` work are planned through interface documents first; code implementation can happen in follow-up repositories or follow-up branches.

## Deliverables

- Axis-node firmware skeleton and module boundaries inside this repository.
- Frozen protocol documents for:
  - `RDK X5 <-> STM32F407VGT6`
  - `STM32F407VGT6 <-> STM32G431 axis node`
- Scheduler refactor for axis-node timing ownership.
- FOC wrapped behind a reusable motor-driver adapter.
- Buildable debug firmware for a single intelligent axis node.

### Task 1: Freeze External Interfaces First

**Files:**
- Create: `docs/interfaces/uart-x5-main-controller.md`
- Create: `docs/interfaces/can-main-controller-axis-node.md`
- Create: `docs/interfaces/axis-node-state-machine.md`
- Reference: `docs/plans/2026-03-06-3axis-gimbal-architecture-design.md`

**Step 1: Write the interface documents skeleton**

Create the three documents with these mandatory sections:
- purpose
- transport assumptions
- message IDs
- payload fields
- timeout policy
- fault handling
- versioning strategy

**Step 2: Fill the UART protocol for `RDK X5 <-> STM32F407VGT6`**

Document exact semantic messages:
- `HEARTBEAT`
- `CMD_CONTROL`
- `CMD_CENTER`
- `STATE_BASIC`
- `STATE_DIAG`
- `PARAM_READ_WRITE`

Include required fields:
- `seq`
- `timestamp_ms`
- `mode`
- `target_angle_deg[3]`
- `target_rate_dps[3]`
- `tracking_valid`
- `tracking_confidence`
- `timeout_ms`

**Step 3: Fill the CAN protocol for `STM32F407VGT6 <-> STM32G431`**

Document exact message directions and periods:
- main controller to axis node target command
- axis node to main controller status report
- axis node to main controller diagnostic report
- roll node to main controller camera-end IMU forward frame

Include node identity rules:
- node IDs for `yaw`, `pitch`, `roll`
- sequence handling
- timeout handling
- local-fault escalation

**Step 4: Define the axis-node state machine document**

Document states:
- `INIT`
- `IDLE`
- `RUN`
- `HOLD`
- `SAFE`
- `CALIBRATION`

Document legal transitions and triggers.

**Step 5: Checkpoint**

Record that the protocol and state-machine docs are complete. If the workspace is moved into Git, commit these files first.

### Task 2: Create the Axis-Node Module Skeleton in This Repository

**Files:**
- Create: `components/axis_node/axis_node_app.h`
- Create: `components/axis_node/axis_node_app.c`
- Create: `components/axis_node/axis_comm_can.h`
- Create: `components/axis_node/axis_comm_can.c`
- Create: `components/axis_node/axis_state.h`
- Create: `components/axis_node/axis_state.c`
- Create: `components/control/speed_controller.h`
- Create: `components/control/speed_controller.c`
- Create: `components/device/encoder_if.h`
- Create: `components/device/encoder_if.c`
- Create: `components/device/motor_driver.h`
- Create: `components/device/motor_driver.c`
- Modify: `CMakeLists.txt`

**Step 1: Add empty module headers with ownership comments in the declarations**

Each header should expose only the public API needed by other modules. Start with function declarations and structs, not implementation.

Required public APIs:
- `axis_node_app_init()`
- `axis_node_app_fast_step()`
- `axis_node_app_mid_step()`
- `axis_node_app_slow_step()`
- `axis_comm_can_init()`
- `axis_comm_can_poll()`
- `axis_state_publish_*()` and `axis_state_get_*()`
- `speed_controller_init()` and `speed_controller_step()`
- `encoder_if_init()` and `encoder_if_read()`
- `motor_driver_init()`, `motor_driver_set_current_ref()`, `motor_driver_fast_step()`

**Step 2: Add minimal `.c` implementations that compile**

Use stub implementations first. Do not move logic yet. The goal is to make the build pass with the new file structure.

**Step 3: Register the new files in `CMakeLists.txt`**

Add all new module source files to `target_sources()` and corresponding include directories to `target_include_directories()`.

**Step 4: Run the debug build**

Run:
- `cmake --preset Debug`
- `cmake --build --preset Debug`

Expected:
- Configure succeeds
- Build succeeds
- No unresolved symbol errors from the new module skeleton

**Step 5: Checkpoint**

Record the compile result and keep the repository at a buildable state before moving logic.

### Task 3: Wrap Existing FOC Behind a Motor Driver Adapter

**Files:**
- Modify: `components/FOC/foc_svpwm.h`
- Modify: `components/FOC/foc_svpwm.c`
- Modify: `components/device/motor_driver.h`
- Modify: `components/device/motor_driver.c`
- Create: `components/device/motor_feedback.h`

**Step 1: Define motor-driver-facing data types**

Create `components/device/motor_feedback.h` with exact data containers for:
- phase current feedback
- bus voltage
- encoder electrical angle input
- `id/iq` current reference
- PWM or duty-cycle output

**Step 2: Move direct FOC ownership into `motor_driver.c`**

Refactor the new motor-driver adapter so that only `motor_driver.c` touches the generated `foc_svpwm_*` API.

Keep external callers limited to:
- set current target
- supply latest feedback snapshot
- execute fast control step

**Step 3: Minimize leaked generated details**

Remove any new direct dependency from high-level modules onto generated global variables such as `foc_svpwm_U`, `foc_svpwm_Y`, and `foc_svpwm_DW`.

**Step 4: Rebuild in debug mode**

Run:
- `cmake --build --preset Debug`

Expected:
- Build succeeds
- Only `motor_driver.c` depends on the generated FOC interface

**Step 5: Checkpoint**

Record that the generated FOC code is now wrapped behind a local adapter boundary.

### Task 4: Switch Axis-Node Timing Ownership to `SysTick` + Fast ISR Split

**Files:**
- Modify: `Core/Src/main.c`
- Modify: `Core/Src/stm32g4xx_it.c`
- Modify: `Core/Inc/stm32g4xx_it.h`
- Modify: `Core/Src/stm32g4xx_hal_timebase_tim.c`
- Create: `components/service/scheduler.h`
- Create: `components/service/scheduler.c`
- Modify: `CMakeLists.txt`

**Step 1: Define the scheduler public API**

Create `components/service/scheduler.h` with APIs for:
- `scheduler_init()`
- `scheduler_on_systick()`
- `scheduler_take_slow_flag()`
- `scheduler_take_service_flag()`
- `scheduler_get_tick_ms()`

**Step 2: Move medium-rate ownership to `SysTick`**

Refactor interrupt ownership so that:
- FOC remains triggered from PWM/ADC-related fast ISR entry
- `SysTick` owns medium-rate axis-node work such as speed-loop cadence and software timing base
- the cooperative main loop owns communication polling, diagnostics, and calibration helpers

**Step 3: Update `main.c` to the layered execution model**

Reshape `while (1)` to call:
- `scheduler_take_slow_flag()` -> `axis_node_app_slow_step()`
- `scheduler_take_service_flag()` -> `axis_comm_can_poll()` and service helpers
- background housekeeping when no flags are pending

**Step 4: Build and verify no HAL timebase conflict remains**

Run:
- `cmake --build --preset Debug`

Expected:
- Build succeeds
- No duplicate or conflicting SysTick/timebase ownership errors

**Step 5: Checkpoint**

Record the final timing model in `docs/interfaces/axis-node-state-machine.md` if any tick periods changed during implementation.

### Task 5: Add CAN Command Path and Axis Runtime State Exchange

**Files:**
- Modify: `components/axis_node/axis_comm_can.h`
- Modify: `components/axis_node/axis_comm_can.c`
- Modify: `components/axis_node/axis_state.h`
- Modify: `components/axis_node/axis_state.c`
- Create: `components/protocol/axis_can_protocol.h`
- Create: `components/protocol/axis_can_protocol.c`
- Modify: `Core/Inc/main.h`
- Modify: `Core/Src/main.c`
- Modify: `CMakeLists.txt`

**Step 1: Define the in-firmware CAN payload structures**

Mirror the frozen CAN spec into `components/protocol/axis_can_protocol.h`.

Include C structs for:
- axis target command
- axis basic state
- axis diagnostic state
- camera-end IMU forward packet

**Step 2: Implement minimal encode/decode helpers**

Create small helpers that translate between packed bus frames and internal structs.

**Step 3: Connect runtime state exchange**

Use `axis_state.c` as the single storage point for:
- latest decoded command
- latest measured angle and speed
- latest local fault flags
- last command timestamp

**Step 4: Build and smoke-check message ownership**

Run:
- `cmake --build --preset Debug`

Expected:
- Build succeeds
- No circular includes between protocol, CAN comms, and axis-state storage

**Step 5: Checkpoint**

Record the final node-frame IDs and payload sizes in the protocol doc if implementation forced any change.

### Task 6: Introduce Encoder Mapping, Speed Loop, and Node Safety Skeleton

**Files:**
- Modify: `components/device/encoder_if.h`
- Modify: `components/device/encoder_if.c`
- Modify: `components/control/speed_controller.h`
- Modify: `components/control/speed_controller.c`
- Create: `components/axis_node/axis_safety.h`
- Create: `components/axis_node/axis_safety.c`
- Create: `components/common/axis_params.h`
- Create: `components/common/axis_params.c`
- Modify: `CMakeLists.txt`

**Step 1: Define encoder-to-joint mapping parameters**

In `components/common/axis_params.h`, define parameters for:
- axis ID
- encoder direction
- encoder zero offset
- encoder-to-joint ratio
- current limit
- speed limit
- fault thresholds

**Step 2: Implement encoder read and mapping stub**

`encoder_if_read()` should return a normalized structure containing:
- raw encoder angle
- mapped joint angle
- validity flag

**Step 3: Implement the first speed-loop boundary**

`speed_controller_step()` should take:
- target speed
- measured speed
- parameter block

It should output:
- current reference
- saturation flag

Use placeholder control math first if needed; the goal is the software boundary, not full tuning yet.

**Step 4: Add safety checks**

Create `axis_safety.c` to centralize checks for:
- command timeout
- invalid encoder sample
- overcurrent flag
- speed saturation persistence

**Step 5: Build and verify the node still compiles**

Run:
- `cmake --build --preset Debug`

Expected:
- Build succeeds
- No axis logic reaches directly into MCU peripheral code without going through interfaces

### Task 7: Document Bring-Up and Define the Next Repositories

**Files:**
- Create: `docs/bringup/axis-node-bringup-checklist.md`
- Create: `docs/plans/2026-03-06-main-controller-f407-implementation-plan.md`
- Create: `docs/plans/2026-03-06-rdk-x5-link-implementation-plan.md`
- Reference: `docs/plans/2026-03-06-3axis-gimbal-architecture-design.md`

**Step 1: Write the axis-node bring-up checklist**

Include exact hardware checks for:
- power rails
- encoder polarity
- CAN node ID
- PWM output disabled-on-boot behavior
- current-sense sanity
- command-timeout fallback

**Step 2: Write a short main-controller implementation plan**

Create a follow-up plan document covering:
- dual-IMU fusion
- 3-axis angle control
- CAN node manager
- UART protocol bridge to `RDK X5`

**Step 3: Write a short `RDK X5` integration plan**

Create a follow-up plan document covering:
- UART link service
- command generation from visual tracker
- telemetry display and logging

**Step 4: Final validation of this repository plan**

Run:
- `cmake --build --preset Debug`

Expected:
- The axis-node repository remains buildable after all documentation and skeleton additions

**Step 5: Checkpoint**

Record that axis-node implementation planning is complete and that the main-controller and upper-computer work can now proceed in parallel.

## Suggested Execution Order

- Execute Tasks 1 through 6 in this repository first.
- Then choose whether to start the `STM32F407VGT6` main-controller firmware or the `RDK X5` UART integration first.
- Do not begin high-speed rotating video implementation until the control path and axis-node `CAN` path are stable on bench hardware.

## Validation Commands

Use these commands as the baseline verification set:

- Configure: `cmake --preset Debug`
- Build: `cmake --build --preset Debug`

If the ARM toolchain is missing on the machine, stop and resolve toolchain setup before modifying more code.

## Handoff Notes

- The current repository is the correct place to build the reusable `STM32G431` axis-node base.
- The `STM32F407VGT6` main controller should be developed against the frozen UART and CAN docs created in Task 1.
- The `RDK X5` side should start only after the UART message schema is frozen.
- The engineered rotating high-speed video link remains a separate hardware workstream and should not block the axis-node control software refactor.
