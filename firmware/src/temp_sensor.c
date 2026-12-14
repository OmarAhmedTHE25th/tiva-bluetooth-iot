#include "temp_sensor.h"
#include "lm35.h"

void TempSensor_Init(void)
{
    LM35_Init();
}

int16_t TempSensor_ReadTenths(void)
{
    return LM35_ReadTenths();
}
