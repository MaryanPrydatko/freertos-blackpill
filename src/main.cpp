#include <FreeRTOS.h>
#include <stm32/hal_stm32_gpio.hpp>
#include <stm32f4xx_ll_gpio.h>
#include <task.h>

// ---------------------------------------------------------------------------
// My tasks. A FreeRTOS task is a normal function with 3 rules:
//   - it takes one void* (FreeRTOS hands every task one pointer to anything)
//   - it returns nothing (void)
//   - it never ends: FreeRTOS doesn't expect a task to return
// static = only this file can see the function (like the unnamed namespace)
// ---------------------------------------------------------------------------

// Task 1: the LED (PC13, active low) toggles every 500 ms, so it blinks once a second
static void blink_task(void* param)
{
	(void)param; // not used: tells the compiler that's on purpose

	// the LED is made once, before the loop: it lives on this task's own stack
	hal_stm32_gpio_t led(GPIOC, LL_GPIO_PIN_13, hal_gpio_mode_t::OUTPUT);
	if(led.init() != hal_status_t::OK)
	{
		while(true) {}
	}
	(void)led.set(); // LED off: the pin starts low, which would light it

	// last = when I last woke up, in ticks (1 tick = 1 ms). starts at "now"
	TickType_t last = xTaskGetTickCount();
	for(;;)
	{
		(void)led.toggle();
		// sleep until last + 500 ms, then FreeRTOS moves last forward by itself.
		// &last: it has to change my variable, so it needs where it is.
		// while waiting the task is Blocked (uses no CPU), the CPU runs the idle task.
		// DelayUntil, not vTaskDelay: fixed wake-up times, so the toggle's own time
		// and any task cutting in don't add up into drift
		vTaskDelayUntil(&last, pdMS_TO_TICKS(500));
	}
}

// Task 2 (Mon 7 Dec): a busy task with a lower priority. The blink must stay exact
// while it hogs the CPU = preemption

int main()
{
	// start the task: function, name (for the debugger), stack size in words
	// (128 = 512 bytes, from FreeRTOSConfig.h, taken from the 32 KB FreeRTOS heap),
	// parameter (none), priority (1 = just above idle at 0), handle (not needed)
	xTaskCreate(blink_task, "blink", configMINIMAL_STACK_SIZE, nullptr, 1, nullptr);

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
