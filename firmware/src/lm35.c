#include "lm35.h"
#include "adc.h"

/**
 * @brief Initializes ADC0 for the LM35 analog input channel.
 */
void LM35_Init(void)
{
    ADC_Init(LM35_ADC_CHANNEL);
}

/**
 * @brief Samples the LM35 and converts the average reading to tenths of a degree.
 * @return Averaged temperature in tenths of degrees Celsius.
 */
int16_t LM35_ReadTenths(void)
{
    uint32_t sum = 0;
    uint8_t i;

    for (i = 0; i < LM35_SAMPLES; i++)
    {
        sum += ADC_Read();
    }

    return (int16_t)ADC_ToMillivolts((uint16_t)(sum / LM35_SAMPLES));
}
