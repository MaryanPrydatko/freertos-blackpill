#include <FreeRTOS.h>
#include <task.h>

// ---------------------------------------------------------------------------
// YOUR PART (Maryan writes this)
//
// Task 1: blink the LED (PC13, active low) every 500 ms.
//   - a function: static void blink_task(void* param)
//   - inside: hal_stm32_gpio_t like in obc-fw main.cpp, then for(;;) { toggle; wait }
//   - wait with vTaskDelayUntil, not vTaskDelay. why: see README
//
// Task 2: a second task with a different priority (later: read the LIS2MDL).
//
// Then in main(), before vTaskStartScheduler():
//   xTaskCreate(function, "name", stack words, param, priority, handle)
// ---------------------------------------------------------------------------

int main()
{
	// xTaskCreate(...) calls go here

	// starts the tick and the first task. never returns while it works.
	vTaskStartScheduler();

	// only reached if there was not enough heap for the idle task
	for(;;) {}
}

// ---------------------------------------------------------------------------
// Hooks: FreeRTOS calls these when something is wrong (switched on in FreeRTOSConfig.h).
// extern "C" because the kernel is C and looks for these exact names.
// They stop with interrupts off, so GDB shows where it went wrong.
// ---------------------------------------------------------------------------
extern "C" void vApplicationStackOverflowHook(TaskHandle_t /*task*/, char* /*name*/)
{
	taskDISABLE_INTERRUPTS();
	for(;;) {}
}

extern "C" void vApplicationMallocFailedHook()
{
	taskDISABLE_INTERRUPTS();
	for(;;) {}
}
