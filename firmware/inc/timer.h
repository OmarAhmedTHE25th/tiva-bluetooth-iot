#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

/* Starts the supplied SysTick timebase. Enable global interrupts separately. */
void Timer_Init(void);

/* Milliseconds since Timer_Init. */
uint32_t Timer_Millis(void);

/* Returns 1 once per second; reading the flag clears it. */
uint8_t Timer_SecondElapsed(void);

#endif

