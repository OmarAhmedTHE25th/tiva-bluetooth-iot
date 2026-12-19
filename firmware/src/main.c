/*
 * main.c - Home Appliances Control (CSE322 project)
 *
 * Ties all modules together:
 *   relay.c        PA2 lamp / PA3 plug relays
 *   door_sensor.c  PA4 magnetic door switch (interrupt + debounce)
 *   temp_sensor.c  LM35 on PE3 (ADC0)
 *   uart_bt.c      HC-05 on UART1 (PB0/PB1), 9600 baud
 *   protocol.c     text commands / replies with the mobile app
 *   timer.c        1 ms SysTick time base
 *
 * Main loop (never blocks for long):
 *   1. handle any command line from the app
 *   2. report a real door change  -> DOOR:OPEN / DOOR:CLOSED
 *   3. every 1000 ms read the LM35 -> TEMP:xx.x (+ ALARM:x on change)
 */
#include <stdint.h>
#include "timer.h"
#include "relay.h"
#include "door_sensor.h"
#include "temp_sensor.h"
#include "uart_bt.h"
#include "protocol.h"

#define TEMP_PERIOD_MS  1000U

/**
 * @brief Enables the Cortex-M4 floating-point coprocessor.
 */
static void enable_fpu(void)
{
    volatile uint32_t * const cpacr = (volatile uint32_t *)0xE000ED88U;
    *cpacr |= (0xFU << 20);
    __asm volatile ("dsb\n\tisb" ::: "memory");
}

/**
 * @brief Initializes all hardware modules and runs the main control loop.
 * @return Never returns during normal operation.
 */
int main(void)
{
    __asm volatile ("cpsid i" ::: "memory");
    enable_fpu();

    /* ---- Init order matters ---- */
    Timer_Init();          /* time base first                              */
    Relay_Init();          /* before Protocol_Init (it calls Relay_Set*)   */
    DoorSensor_Init();
    TempSensor_Init();
    UART_BT_Init();
    Protocol_Init(DoorSensor_IsOpen());

    /* First real reading, so the app does not start at the 25.0 default */
    Protocol_UpdateTemperature(TempSensor_ReadC());
    uint32_t last_temp_ms = Timer_Millis();

    __asm volatile ("cpsie i" ::: "memory");

    while (1) {
        uint32_t now = Timer_Millis();

        /* 1. Commands from the app: LAMP, PLUG, LIMIT, STATUS? */
        Protocol_ProcessIncoming();

        /* 2. Door: report only debounced, real changes */
        if (DoorSensor_Process(now)) {
            Protocol_UpdateDoor(DoorSensor_IsOpen());
        }

        /* 3. Temperature every second (alarm is evaluated inside) */
        if (now - last_temp_ms >= TEMP_PERIOD_MS) {
            last_temp_ms += TEMP_PERIOD_MS;     /* fixed rate, no drift */
            Protocol_UpdateTemperature(TempSensor_ReadC());
        }
    }
}
