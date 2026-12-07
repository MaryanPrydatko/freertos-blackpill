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
| `src/main.cpp` | the two tasks, `vTaskStartScheduler()`, and two error hooks |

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
Checked 7 Dec: with `busy_task` next to it, the blink stays exact (numbers below).

Flash and debug: same as obc-fw (Obsidian: Manual/Tools - build, flash, debug), just with `build/app.elf`.

## Comparison: CODESat's loop, FreeRTOS, EDF

### CODESat's main loop vs FreeRTOS

| | CODESat main loop (Gustav's scheduler) | FreeRTOS (this repo) |
| --- | --- | --- |
| Who switches tasks | the task itself, by returning (cooperative) | the kernel, on a tick or when a task wakes (preemptive) |
| A long task | blocks every task behind it until it returns | is interrupted as soon as a higher priority task is Ready |
| Longest wait for the most important task | one full run of another task | about one context switch (plus any critical section) |
| Cost | one stack, simple, easy to test on a laptop | a stack per task (512 B here), a 32 KB heap, more to set up |

### Measured on the board (7 Dec)

`blink_task` at priority 2 toggles every 500 ms. `busy_task` at priority 1 never sleeps. Two counters, read with openocd 4674 ms apart:

| Counter | First | Second | Means |
| --- | --- | --- | --- |
| `xTickCount` | 154 | 4828 | 4674 ms (1 tick = 1 ms) |
| `g_blinks` | 1 | 10 | one toggle every 500 ticks, none missed |
| `g_busy` | 249 475 | 7 665 270 | about 1.6 million loops a second |

The busy task gets all the free CPU, and the blink still wakes exactly on time: that's preemption. Side effect here: the idle task (priority 0) never runs.

### The same situation in CODESat's loop

A test in CODESat's scheduler (private repo, obc-fw PR #9) sets up the same thing: a blink task every 500 ms, added first (higher priority), next to a busy task that runs 300 ms. Busy starts 1 ms before the blink is due.

| | CODESat loop (laptop test) | CODESat loop (board) | FreeRTOS (board) |
| --- | --- | --- | --- |
| Blink due at | 500 ms | every 500 ms | every 500 ms |
| Blink runs at | 799 ms | 299 ms late, every time | on time |
| Late by (max) | 299 ms | 299 ms (`g_late_max_ms` = 0x12b) | 0 ms (`g_late_max_ms` = 0) |
| Why | the loop can't interrupt busy, the blink waits until busy returns | same | the kernel takes the CPU from busy the moment the blink wakes |

Measured on the board on 7 Dec, two reads about 5 s apart. Loop (obc-fw branch `mp-loop-lateness-demo`): g_blinks 25 then 34, late last and max 299 ms both times. FreeRTOS (this branch): g_blinks 8 then 18, xTickCount 3960 then 8636, g_busy up by about 7.4 million (about 1.6 million loops a second), late max 0. So the laptop test and the board agree.

The worst case in the loop is the longest run of any other task. EDF doesn't change that, it only picks who goes next. A busy task that never returns (like `busy_task` here) would stop the loop completely.

### Fixed priority vs EDF, in CODESat's scheduler

I added EDF as a second policy to the CODESat scheduler (private repo, obc-fw PR #8, written with AI help, I can explain every line). Same tasks, different order:

- **PRIORITY** (the default): the task added first runs first, whatever its deadline.
- **EDF**: the due task whose deadline comes first runs first.

From its tests: a task every 100 ms added first, a task every 20 ms added second. PRIORITY runs the 100 ms task first, EDF the 20 ms task. It stays cooperative: EDF picks better, but can't interrupt a task that's running.

### When I'd pick which

- Short jobs every 100 ms, like CODESat now: the cooperative loop. Simple, predictable, tested on the laptop.
- Hard deadlines that compete, or a job that can't be kept short: an RTOS with preemption.
- Fixed priority (rate monotonic) is easy to check: it fits if the CPU load U is at most n(2^(1/n) - 1), 0.83 for 2 tasks. EDF fits up to U = 1, but is harder to predict when overloaded.


## Words to say in the oral (where they show up here)

- **tick**: SysTick interrupt, 1000/s (`configTICK_RATE_HZ`). Time in FreeRTOS is counted in ticks.
- **task states**: Running, Ready, Blocked (waiting on delay/queue), Suspended.
- **preemption**: `configUSE_PREEMPTION 1`. A higher priority task that becomes Ready takes the CPU right away.
- **context switch**: PendSV handler saves the registers of one task and loads the next.
- **vTaskDelay vs vTaskDelayUntil**: Delay = N ticks from *now* (the work time adds drift). DelayUntil = wake at a fixed time, exact period. Periodic tasks use DelayUntil.
- **queue vs mutex**: queue = send data from one task to another (copy). mutex = lock around a shared thing (the I2C bus), has an owner.
- **priority inversion**: low task holds the mutex, high task waits, a medium task runs instead of the low one, so the high one waits for the medium one.
- **priority inheritance**: the fix. While the low task holds the mutex, it gets the high task's priority. FreeRTOS mutexes do this, binary semaphores don't.
