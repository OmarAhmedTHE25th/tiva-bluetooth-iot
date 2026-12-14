#include "adc.h"
#include "tm4c123gh6pm.h"

void ADC_Init(uint8_t channel)
{
    volatile uint32_t delay;
    
    SYSCTL_RCGCADC_R |= 0x01;
    delay = SYSCTL_RCGCADC_R;
    
    SYSCTL_RCGCGPIO_R |= 0x10;
    delay = SYSCTL_RCGCGPIO_R;
    
    GPIO_PORTE_DIR_R &= ~0x08;
    GPIO_PORTE_AFSEL_R |= 0x08;
    GPIO_PORTE_DEN_R &= ~0x08;
    GPIO_PORTE_AMSEL_R |= 0x08;
    
    ADC0_ACTSS_R &= ~0x08;
    ADC0_EMUX_R &= ~0xF000;
    ADC0_SSMUX3_R = (channel & 0x0F);
    ADC0_SSCTL3_R = 0x06;
    ADC0_SAC_R = 0x00;
    ADC0_CTL_R &= ~0x01;
    ADC0_ACTSS_R |= 0x08;
}

uint16_t ADC_Read(void)
{
    uint16_t result;
    volatile uint32_t delay;
    
    ADC0_PSSI_R = 0x08;
    while((ADC0_RIS_R & 0x08) == 0);
    result = ADC0_SSFIFO3_R & 0xFFF;
    ADC0_ISC_R = 0x08;
    
    for(delay = 0; delay < 10; delay++);
    
    return result;
}

uint32_t ADC_ToMillivolts(uint16_t adcValue)
{
    return (adcValue * 3300UL) / 4095UL;
}
