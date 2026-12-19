#include "timer.h"
#include "systick.h"

/**
 * @brief Initializes the software timer subsystem.
 */
void Timer_Init(void)
{
    SysTick_Init();
}

/**
 * @brief Returns the current millisecond time base.
 * @return Milliseconds elapsed since Timer_Init.
 */
uint32_t Timer_Millis(void)
{
    return Millis();
}

/**
 * @brief Checks whether another whole second has elapsed.
 * @return 1 when a second elapsed, otherwise 0.
 */
uint8_t Timer_SecondElapsed(void)
{
    return SysTick_SecondElapsed();
}

/**
 * @brief Blocks for an approximate number of milliseconds.
 * @param ms Delay duration in milliseconds.
 */
void Timer_DelayMs(uint32_t ms)
{
    uint32_t start = Timer_Millis();
    while ((uint32_t)(Timer_Millis() - start) < ms) {}
}
