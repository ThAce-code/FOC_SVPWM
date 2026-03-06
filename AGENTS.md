# Repository Guidelines

## Project Structure & Module Organization

- `Core/Inc` and `Core/Src` contain STM32CubeMX-generated startup, interrupt, and peripheral glue for the current `STM32G431` target.
- `components/FOC` holds the reusable FOC/SVPWM algorithm sources currently linked into the firmware.
- `cmake/` contains the ARM toolchain and CubeMX CMake integration.
- `Drivers/` contains STM32 HAL and CMSIS vendor code; treat it as generated or third-party unless a change is unavoidable.
- `docs/plans`, `docs/interfaces`, and `docs/bringup` store architecture, protocol, and bring-up documentation.

## Build, Test, and Development Commands

- `cmake --preset Debug` — configure a debug build in `build/Debug`.
- `cmake --build --preset Debug` — compile the firmware and verify integration changes.
- `cmake --preset Release` — configure an optimized release build.
- `cmake --build --preset Release` — build the release image.

Use debug builds for normal development. Run a build after any change to `Core/`, `components/`, or `CMakeLists.txt`.

## Coding Style & Naming Conventions

- Language: C11 with existing STM32 HAL style.
- Indentation: 4 spaces; no tabs in edited files.
- Keep module boundaries explicit: platform-facing code in `Core/` or future `platform/`, reusable logic in `components/`.
- Use `snake_case` for functions and variables, `UPPER_SNAKE_CASE` for macros, and suffix structs/types with `_t` where consistent.
- Prefer small adapter modules over exposing generated globals across the codebase.

## Testing Guidelines

- There is currently no unit-test framework in this repository.
- The minimum validation is a successful `Debug` build.
- When adding modules, keep them buildable in isolation and document manual bring-up steps under `docs/bringup`.

## Commit & Pull Request Guidelines

- This workspace is currently not a Git repository, so there is no local commit history to follow.
- If the project is moved into Git, use short Conventional Commit-style messages, for example: `feat: add axis CAN state adapter` or `refactor: wrap foc behind motor driver`.
- PRs should include: scope summary, affected paths, build result, hardware impact, and linked design docs from `docs/plans` or `docs/interfaces`.

## Agent-Specific Instructions

- Keep FOC timing tied to PWM/ADC-triggered fast paths; do not move it into a generic tick scheduler.
- Treat this repository as the future intelligent axis-node firmware base unless the user explicitly redirects scope.
