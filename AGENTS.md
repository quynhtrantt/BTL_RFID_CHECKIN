# Repository Guidelines

## Project Structure & Module Organization

This repository contains an STM32F103C8T6 RFID check-in system written in C.

- `SOFTWARE/1.SOURCE/`: main STM32CubeIDE firmware project. Application modules live in `Dev/`, organized into application, system, BSP, driver, middleware, and hardware-test layers (`M0_APP` through `M5_test`).
- `SOFTWARE/3.TestSOURCE/`: separate test firmware project, with application modules in `Dev_V2/`.
- Both projects use `Core/` for initialization and interrupts, `Drivers/` for HAL/CMSIS, and `.ioc` files for CubeMX configuration.
- `HARDWARE/PCB_DESIGN/`: Altium schematic, PCB, and STEP assets.
- `TEST/`: Proteus simulation project and archived firmware source.
- `WEB_code/`: currently empty; no web build workflow exists.

Read `SOFTWARE/AGENTS.md` before changing firmware files.

## Build, Test, and Development Commands

Import the intended firmware project's `.project` into STM32CubeIDE, select a configuration, and use **Project > Build Project**. Flash and debug using the target board's debug configuration.

From the repository root, with GNU Make and the STM32 Arm toolchain on `PATH`:

```powershell
make -C "SOFTWARE/1.SOURCE/Debug" all
make -C "SOFTWARE/3.TestSOURCE/Debug" all
```

These compile the main and test firmware, respectively. Regenerate makefiles through CubeIDE when source lists or include paths change.

## Coding Style & Naming Conventions

Match adjacent C code: use four-space indentation in handwritten modules, paired `.c`/`.h` files, module names such as `app_system` and `bsp_led`, and existing API prefixes. Keep peripheral access in BSP/driver layers. Preserve generated formatting and CubeMX `USER CODE` blocks. No repository-wide formatter or linter is configured.

## Testing Guidelines

Tests are firmware and hardware exercises; no host-test framework or coverage threshold is established. Name new exercises `test_<component>.c` alongside existing `M5_test` modules. Build the affected project, then validate on hardware or the relevant Proteus simulation. Record wiring, configuration, expected behavior, and observed UART/LCD output.

## Commit & Pull Request Guidelines

History uses short descriptive subjects, including `fix uart` and `added app_doorlock`. Prefer imperative subjects naming the affected module. PRs should describe behavior changes, link relevant issues, identify hardware and firmware tested, and include logs or photos when useful. Exclude generated build artifacts and local IDE workspaces; preserve shared project configuration files.
