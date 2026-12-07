# Repository Guidelines

## Project Structure & Module Organization

This repository contains STM32F103C8T6 RFID check-in firmware written in C.

- `1.SOURCE/`: main STM32CubeIDE project, `BTL_RFID_CHECKIN`.
- `3.TestSOURCE/`: separate `RFID_CHECKIN_TEST` firmware project with application modules under `Dev_V2/`.
- `2.DOCUMENT/`: documentation placeholder.

Both firmware projects contain `Core/` for startup, interrupts, and peripheral initialization; `Drivers/` for STM32 HAL/CMSIS; and `.ioc` files for CubeMX configuration. Main application code lives in `1.SOURCE/Dev/`: `M0_APP` (application), `M1_Sys` (system), `M2_BSP` (board support), `M3_DRIVER` (drivers), `M4_MiddleWare` (including FreeRTOS), and `M5_test` (hardware exercises). `Debug/` and `Release/` hold build outputs.

## Build, Test, and Development Commands

Import either project into STM32CubeIDE using its `.project` file. Select the intended build configuration and use **Project > Build Project**. Use the matching `.launch` configuration to flash and debug on the target board.

With GNU Make and the STM32 Arm toolchain on `PATH`, existing generated makefiles support:

```powershell
make -C "1.SOURCE/Debug" all
make -C "3.TestSOURCE/Debug" all
```

These build the main and test firmware, respectively. Regenerate build files through CubeIDE after changing source lists or include paths; avoid editing generated makefiles directly.

## Coding Style & Naming Conventions

Match adjacent code: handwritten modules generally use four-space indentation and braces on separate lines. Preserve Cube-generated formatting and place custom initialization inside `USER CODE` blocks. Use paired `.c`/`.h` files, names such as `app_system`, `bsp_led`, and `driver_gpio`, and existing API prefixes such as `BSP_LED_`. Keep hardware access in BSP/driver layers. No repository-wide formatter or linter configuration is provided; avoid unrelated formatting and vendor-library edits.

## Testing Guidelines

Tests are firmware and hardware exercises, including `M5_test/test_*.c`; no automated host-test framework or coverage threshold is configured. Build the affected project, flash the board, and exercise changed peripherals and application flows. Record wiring, firmware configuration, expected behavior, and observed UART/LCD output. Use `test_<component>.c` for new hardware exercises.

## Commit & Pull Request Guidelines

History uses short, descriptive subjects such as `fix uart` and `added app_doorlock`; no strict commit format is established. Prefer imperative subjects naming the affected module. PRs should explain behavior changes, identify the project and hardware tested, link relevant issues, and include logs or photos when useful. Review generated binary changes before including them.
