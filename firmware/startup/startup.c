#include <stdint.h>

extern uint32_t _estack;
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

int main(void);
void SystickHandler(void);

void Default_Handler(void) {
    while (1);
}

void SystickHandler(void)    __attribute__((weak, alias("Default_Handler")));
void GPIOPortA_Handler(void) __attribute__((weak, alias("Default_Handler")));
void UART1_Handler(void)     __attribute__((weak, alias("Default_Handler")));

void Reset_Handler(void) {
    // Copy .data section to SRAM
    uint32_t *pSrc = &_sidata;
    uint32_t *pDst = &_sdata;
    while (pDst < &_edata) {
        *pDst++ = *pSrc++;
    }

    // Zero out .bss section in SRAM
    pDst = &_sbss;
    while (pDst < &_ebss) {
        *pDst++ = 0;
    }

    // Call main
    main();

    while (1);
}

__attribute__((section(".isr_vector"), used))
void (* const g_pfnVectors[])(void) = {
    (void (*)(void))((uint32_t)&_estack),
    Reset_Handler,
    Default_Handler,    // NMI
    Default_Handler,    // HardFault
    Default_Handler,    // MemManage
    Default_Handler,    // BusFault
    Default_Handler,    // UsageFault
    0, 0, 0, 0,
    Default_Handler,    // SVCall
    Default_Handler,    // Debug Monitor
    0,
    Default_Handler,    // PendSV
    SystickHandler,     // SysTick
    GPIOPortA_Handler,  // IRQ 0: GPIO Port A
    Default_Handler,    // IRQ 1: GPIO Port B
    Default_Handler,    // IRQ 2: GPIO Port C
    Default_Handler,    // IRQ 3: GPIO Port D
    Default_Handler,    // IRQ 4: GPIO Port E
    Default_Handler,    // IRQ 5: UART0
    UART1_Handler       // IRQ 6: UART1
};
