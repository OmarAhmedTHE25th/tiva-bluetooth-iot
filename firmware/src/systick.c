#include "systick.h"
#include "tm4c123gh6pm.h"

static volatile uint32_t msTicks = 0;
static volatile uint8_t secondFlag = 0;

/**
 * @brief Configures the SysTick timer to generate a 1 ms interrupt.
 */
void SysTick_Init(void)
{
    NVIC_ST_CTRL_R = 0;
    NVIC_ST_RELOAD_R = SYSTICK_RELOAD_1MS - 1;
    NVIC_ST_CURRENT_R = 0;
    NVIC_ST_CTRL_R = 0x07;
}

/**
 * @brief Advances the millisecond counter and sets a flag once per second.
 */
void SystickHandler(void)
{
    msTicks++;
    if ((msTicks % 1000) == 0)
    {
        secondFlag = 1;
    }
}

/**
 * @brief Returns the elapsed system time in milliseconds.
 * @return Millisecond counter maintained by the SysTick interrupt.
 */
uint32_t Millis(void)
{
    return msTicks;
}

/**
 * @brief Checks and consumes the once-per-second notification.
 * @return 1 when at least one second elapsed, otherwise 0.
 */
uint8_t SysTick_SecondElapsed(void)
{
    if (secondFlag)
    {
        secondFlag = 0;
        return 1;
    }
    return 0;
}
