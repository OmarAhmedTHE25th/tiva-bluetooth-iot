#ifndef SYSTICK_H_
#define SYSTICK_H_

#include <stdint.h>

#define SYSTICK_RELOAD_1MS      16000

/* Requires a 16 MHz system clock; enable global interrupts after initialization. */
void SysTick_Init(void);

uint32_t Millis(void);

/* Read-and-clear flag set once per second. */
uint8_t SysTick_SecondElapsed(void);

void SystickHandler(void);

#endif /* SYSTICK_H_ */
