#ifndef TEMP_SENSOR_H
#define TEMP_SENSOR_H

#include <stdint.h>

void TempSensor_Init(void);

/* Returns temperature in tenths of a degree Celsius (e.g. 275 means 27.5 C). */
int16_t TempSensor_ReadTenths(void);

#endif

