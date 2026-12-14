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
