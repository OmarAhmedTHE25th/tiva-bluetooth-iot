#include "timer.h"
#include "systick.h"

void Timer_Init(void)
{
    SysTick_Init();
}

uint32_t Timer_Millis(void)
{
    return Millis();
}

uint8_t Timer_SecondElapsed(void)
{
    return SysTick_SecondElapsed();
}

void Timer_DelayMs(uint32_t ms)
{
    uint32_t start = Timer_Millis();
    while ((uint32_t)(Timer_Millis() - start) < ms) {}
}
