#include <FreeRTOS.h>
#include <task.h>
#include <stm32f4xx_ll_gpio.h>
#include <stm32/hal_stm32_gpio.hpp>

// ---------------------------------------------------------------------------
// YOUR PART (Maryan writes this)
//
// Task 1: blink the LED (PC13, active low) every 500 ms.
//   - a function: static void blink_task(void* param)
//   - inside: hal_stm32_gpio_t like in obc-fw main.cpp, then for(;;) { toggle; wait }
//   - wait with vTaskDelayUntil, not vTaskDelay. why: see README


// static- only this file can see the func(like namespace)
// void - returns nothing (freeRTOS never expects a rask to return)
// void* param - freeRTOS hands every task one pointer to anything we dont need it.
static void blink_task(void* param)
{
    //tels compiler that its ignored on purpose
    (void)param;
    // 1. the LED (PC13) is my "screen"
	hal_stm32_gpio_t led(GPIOC, LL_GPIO_PIN_13, hal_gpio_mode_t::OUTPUT);
	if(led.init() != hal_status_t::OK)
	{
		while(true) {}
	}
	(void)led.set(); // LED off: the pin starts low, which would light it

	TickType_t last = xTaskGetTickCount();
    for(;;){
        (void)led.toggle();
		vTaskDelayUntil(&last, pdMS_TO_TICKS(500));
    } // loop with no end
}
// Task 2: a second task with a different priority (later: read the LIS2MDL).
//
// Then in main(), before vTaskStartScheduler():
//   xTaskCreate(function, "name", stack words, param, priority, handle)
// ---------------------------------------------------------------------------

int main()
{
	// xTaskCreate(...) calls go here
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
