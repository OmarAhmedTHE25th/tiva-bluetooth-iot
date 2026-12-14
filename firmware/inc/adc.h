#ifndef ADC_H_
#define ADC_H_

#include <stdint.h>

#define ADC_MODULE_0        0
#define ADC_MODULE_1        1

#define ADC_SS0             0
#define ADC_SS1             1
#define ADC_SS2             2
#define ADC_SS3             3

/* Channel 0 is PE3/AIN0, used by the LM35 driver. */
#define ADC_CHANNEL_0       0
#define ADC_CHANNEL_1       1
#define ADC_CHANNEL_2       2
#define ADC_CHANNEL_3       3
#define ADC_CHANNEL_4       4
#define ADC_CHANNEL_5       5
#define ADC_CHANNEL_6       6
#define ADC_CHANNEL_7       7
#define ADC_CHANNEL_8       8
#define ADC_CHANNEL_9       9
#define ADC_CHANNEL_10      10
#define ADC_CHANNEL_11      11

#define ADC_MAX_VALUE       4095

/* Configures ADC0 sequencer 3; this driver configures PE3 as its analog pin. */
void ADC_Init(uint8_t channel);

/* Reads one 12-bit ADC sample. */
uint16_t ADC_Read(void);

/* Converts a 12-bit sample to millivolts using the 3.3 V reference. */
uint32_t ADC_ToMillivolts(uint16_t adcValue);

#endif /* ADC_H_ */
