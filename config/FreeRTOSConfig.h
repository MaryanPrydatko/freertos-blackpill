// FreeRTOS settings for the Black Pill (STM32F411, Cortex-M4F).
// The kernel reads this file. Every setting is one line: what it does.
// Docs: https://www.freertos.org/Documentation/02-Kernel/03-Supported-devices/02-Customization
#pragma once

// gives SystemCoreClock (CPU speed in Hz, set by system_stm32f4xx.c)
#include <stm32f4xx.h>

// --- scheduler ---
#define configUSE_PREEMPTION 1 // 1 = a higher priority task that becomes ready runs at once
#define configUSE_TIME_SLICING 1 // tasks with the same priority take turns every tick
#define configCPU_CLOCK_HZ (SystemCoreClock) // 16 MHz (internal HSI clock, nothing changed it)
#define configTICK_RATE_HZ 1000 // tick = SysTick interrupt 1000 times per second, so 1 tick = 1 ms
#define configMAX_PRIORITIES 5 // priorities 0 (idle) to 4 (highest)
#define configMINIMAL_STACK_SIZE 128 // idle task stack, in words (4 bytes each), so 512 bytes
#define configTICK_TYPE_WIDTH_IN_BITS TICK_TYPE_WIDTH_32_BITS // tick counter is 32 bit
#define configIDLE_SHOULD_YIELD 1 // idle task gives way to other priority 0 tasks
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1 // Cortex-M finds the highest ready priority with one instruction (CLZ)

// --- memory ---
#define configSUPPORT_DYNAMIC_ALLOCATION 1 // xTaskCreate / xQueueCreate take RAM from the FreeRTOS heap
#define configSUPPORT_STATIC_ALLOCATION 0 // no ...Static() versions
#define configTOTAL_HEAP_SIZE (32 * 1024) // FreeRTOS heap: 32 KB of the 128 KB RAM (heap_4)

// --- features ---
#define configUSE_MUTEXES 1 // mutex = a lock with an owner, has priority inheritance
#define configUSE_COUNTING_SEMAPHORES 1
#define configUSE_TASK_NOTIFICATIONS 1
#define configQUEUE_REGISTRY_SIZE 0
#define configUSE_TIMERS 0 // no software timers for now

// --- hooks (functions FreeRTOS calls in special cases, defined in main.cpp) ---
#define configUSE_IDLE_HOOK 0
#define configUSE_TICK_HOOK 0
#define configCHECK_FOR_STACK_OVERFLOW 2 // check every context switch, calls vApplicationStackOverflowHook
#define configUSE_MALLOC_FAILED_HOOK 1 // heap full, calls vApplicationMallocFailedHook

// --- API functions to include ---
#define INCLUDE_vTaskDelay 1 // sleep N ticks from now (drifts)
#define INCLUDE_vTaskDelayUntil 1 // sleep until a fixed time (exact period, no drift)
#define INCLUDE_vTaskPrioritySet 1
#define INCLUDE_uxTaskPriorityGet 1
#define INCLUDE_vTaskDelete 1
#define INCLUDE_vTaskSuspend 1 // also lets portMAX_DELAY mean "wait forever"
#define INCLUDE_xTaskGetSchedulerState 1
#define INCLUDE_uxTaskGetStackHighWaterMark 1 // how much stack a task never used

// --- interrupt priorities (Cortex-M: lower number = more urgent) ---
#define configPRIO_BITS 4 // STM32F4 uses 4 bits, so priorities 0..15
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY 15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5 // interrupts 5..15 may call ...FromISR functions; 0..4 never
#define configKERNEL_INTERRUPT_PRIORITY (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS)) // SysTick and PendSV run lowest
#define configMAX_SYSCALL_INTERRUPT_PRIORITY (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

// --- debug ---
// a check failed: stop everything and stay here, so GDB shows where
#define configASSERT(x)                                                                                                          \
	if((x) == 0)                                                                                                                 \
	{                                                                                                                            \
		__disable_irq();                                                                                                         \
		for(;;) {}                                                                                                               \
	}

// --- connect the FreeRTOS port to the vector table ---
// the startup file (hal) has empty weak handlers with ST's names. these lines rename
// FreeRTOS's handlers so they replace them.
#define vPortSVCHandler SVC_Handler // starts the first task
#define xPortPendSVHandler PendSV_Handler // the context switch
#define xPortSysTickHandler SysTick_Handler // the tick
