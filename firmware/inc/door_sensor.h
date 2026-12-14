#ifndef DOOR_SENSOR_H
#define DOOR_SENSOR_H

#include <stdint.h>
#include <stdbool.h>

/* Configure PA4 as input with pull-up and enable its interrupt on both edges. */
void DoorSensor_Init(void);

/* Debounced door state (true = open). */
bool DoorSensor_IsOpen(void);

/*
 * Call this from the main loop as often as possible, passing the current
 * time in milliseconds (from the timer module).
 * Returns true ONCE each time the door state really changes
 * (after DOOR_DEBOUNCE_MS of a stable signal). Then read DoorSensor_IsOpen().
 */
bool DoorSensor_Process(uint32_t now_ms);

/* Interrupt handler - IRQ 0, vector 16 (see startup/startup_ewarm.c) */
void GPIOPortA_Handler(void);

#endif // DOOR_SENSOR_H
