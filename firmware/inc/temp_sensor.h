#ifndef TEMP_SENSOR_H
#define TEMP_SENSOR_H

#include <stdint.h>

void TempSensor_Init(void);

/* Averaged temperature in tenths of a degree Celsius. */
int16_t TempSensor_ReadTenths(void);

/* Averaged temperature in degrees Celsius. */
float TempSensor_ReadC(void);

#endif
