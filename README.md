# freertos-blackpill

Small FreeRTOS practice project for SE_54 (OS/RTOS). Black Pill (STM32F411), not CODESat.
Setup (kernel config, CMake, linker script) was generated as boilerplate. The blink task in `src/main.cpp` is mine, the busy task was written with AI help and I can explain every line.

It builds against the HAL of CODESat (a student CubeSat project), which is a private repository: `../codesat-git/hal` must sit next to this folder, so it doesn't build on its own.

## What each file does

| File | One line |
| --- | --- |
| `vendor/FreeRTOS-Kernel/` | FreeRTOS kernel V11.1.0, unchanged copy from GitHub (MIT) |
| `config/FreeRTOSConfig.h` | all kernel settings: tick 1000 Hz, preemption on, 5 priorities, 32 KB heap, hooks |
| `CMakeLists.txt` | builds kernel + hal (from `../codesat-git/hal`) + my code into `app.elf` |
| `ld/stm32f411ceu6.ld` | memory map: where flash and RAM are, and what goes where |
| `src/runtime.cpp` | empty `_init` that the C library wants |
| `src/main.cpp` | my tasks, `vTaskStartScheduler()`, and two error hooks |

The CODESat startup file (from hal) has the vector table. Three lines at the bottom of
`FreeRTOSConfig.h` put FreeRTOS's SVC, PendSV and SysTick handlers into it.

## Build and flash

The build uses whatever branch `../codesat-git/hal` has checked out.

```sh
cmake -S . -B build --toolchain ../codesat-git/hal/cmake/arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

Checked 5 Dec: builds, flashed, the tick counter went up about 1000 per second, CPU sat in the idle task.
Checked 6 Dec: `blink_task` blinks the LED on the board (500 ms on, 500 ms off).

Flash and debug: same as obc-fw (Obsidian: Manual/Tools - build, flash, debug), just with `build/app.elf`.

## Words to say in the oral (where they show up here)

- **tick**: SysTick interrupt, 1000/s (`configTICK_RATE_HZ`). Time in FreeRTOS is counted in ticks.
- **task states**: Running, Ready, Blocked (waiting on delay/queue), Suspended.
- **preemption**: `configUSE_PREEMPTION 1`. A higher priority task that becomes Ready takes the CPU right away.
- **context switch**: PendSV handler saves the registers of one task and loads the next.
- **vTaskDelay vs vTaskDelayUntil**: Delay = N ticks from *now* (the work time adds drift). DelayUntil = wake at a fixed time, exact period. Periodic tasks use DelayUntil.
- **queue vs mutex**: queue = send data from one task to another (copy). mutex = lock around a shared thing (the I2C bus), has an owner.
- **priority inversion**: low task holds the mutex, high task waits, a medium task runs instead of the low one, so the high one waits for the medium one.
- **priority inheritance**: the fix. While the low task holds the mutex, it gets the high task's priority. FreeRTOS mutexes do this, binary semaphores don't.
