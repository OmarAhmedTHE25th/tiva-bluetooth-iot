#include "temp_sensor.h"
#include "lm35.h"

/**
 * @brief Initializes the temperature sensor ADC frontend.
 */
void TempSensor_Init(void)
{
    LM35_Init();
}

/**
 * @brief Reads the LM35 and returns tenths of a degree Celsius.
 * @return Temperature scaled by 10, for example 255 for 25.5 C.
 */
int16_t TempSensor_ReadTenths(void)
{
    return LM35_ReadTenths();
}

/**
 * @brief Reads the LM35 and converts the value to degrees Celsius.
 * @return Current temperature in degrees Celsius.
 */
float TempSensor_ReadC(void)
{
    return (float)TempSensor_ReadTenths() / 10.0f;
}
