#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

/* Starts the SysTick timebase. Enable global interrupts separately. */
void Timer_Init(void);

/* Milliseconds since Timer_Init; use unsigned subtraction across wraparound. */
uint32_t Timer_Millis(void);

/* Returns 1 once per second; reading the flag clears it. */
uint8_t Timer_SecondElapsed(void);

/* Blocking delay; use only during start-up, with interrupts enabled. */
void Timer_DelayMs(uint32_t ms);

#endif
