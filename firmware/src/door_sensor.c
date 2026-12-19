#include "door_sensor.h"
#include "board_pins.h"
#include "tm4c123gh6pm.h"

/* Set by the ISR, cleared by the main loop -> must be volatile */
static volatile bool edge_pending = false;

static bool     stable_open   = false;   /* last accepted (debounced) state */
static bool     settling      = false;   /* waiting for the signal to settle */
static uint32_t last_edge_ms  = 0;

/**
 * @brief Reads the physical door switch pin and converts it to open/closed state.
 * @return true for an open door according to the configured polarity.
 */
static bool door_read_raw(void)
{
    bool pin_high = (GPIO_PORTA_DATA_R & DOOR_SWITCH_PIN) != 0;
#if DOOR_OPEN_LEVEL
    return pin_high;
#else
    return !pin_high;
#endif
}

/**
 * @brief Configures PA4 as a door switch input with interrupt-based edge detection.
 */
void DoorSensor_Init(void)
{
    /* 1. Clock Port A (harmless if relay.c already did it) */
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R0;
    while ((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R0) == 0) {}

    /* 2. PA4 = plain digital input with internal pull-up */
    GPIO_PORTA_AMSEL_R &= ~DOOR_SWITCH_PIN;
    GPIO_PORTA_AFSEL_R &= ~DOOR_SWITCH_PIN;
    GPIO_PORTA_PCTL_R  &= ~0x000F0000;     /* PCTL nibble for PA4 */
    GPIO_PORTA_DIR_R   &= ~DOOR_SWITCH_PIN;
    GPIO_PORTA_PUR_R   |=  DOOR_SWITCH_PIN;
    GPIO_PORTA_DEN_R   |=  DOOR_SWITCH_PIN;

    /* 3. Interrupt on BOTH edges (door opening and closing) */
    GPIO_PORTA_IM_R  &= ~DOOR_SWITCH_PIN;  /* mask while configuring */
    GPIO_PORTA_IS_R  &= ~DOOR_SWITCH_PIN;  /* edge-sensitive */
    GPIO_PORTA_IBE_R |=  DOOR_SWITCH_PIN;  /* both edges */
    GPIO_PORTA_ICR_R  =  DOOR_SWITCH_PIN;  /* clear any old flag */
    GPIO_PORTA_IM_R  |=  DOOR_SWITCH_PIN;  /* unmask PA4 */

    /* 4. Read the starting state so we don't report a fake change */
    stable_open  = door_read_raw();
    settling     = false;
    edge_pending = false;

    /* 5. NVIC: priority 3 for IRQ 0 (bits 7:5 of PRI0), then enable it */
    NVIC_PRI0_R = (NVIC_PRI0_R & ~0x000000E0) | (3U << 5);
    NVIC_EN0_R  = (1U << GPIOA_IRQ_NUM);
}

/**
 * @brief Returns the last accepted, debounced door state.
 * @return true when the door is open, false when it is closed.
 */
bool DoorSensor_IsOpen(void)
{
    return stable_open;
}

/**
 * @brief Handles GPIO Port A edge interrupts and schedules debounce processing.
 */
void GPIOPortA_Handler(void)
{
    if (GPIO_PORTA_MIS_R & DOOR_SWITCH_PIN) {
        GPIO_PORTA_ICR_R = DOOR_SWITCH_PIN;   /* acknowledge, or it fires forever */
        edge_pending = true;
    }
}

/**
 * @brief Debounces recent switch edges and reports one confirmed state change.
 * @param now_ms Current millisecond time value.
 * @return true once a new stable state differs from the last accepted state.
 */
bool DoorSensor_Process(uint32_t now_ms)
{
    /* Every new edge restarts the settle timer (this is what kills bounce) */
    if (edge_pending) {
        edge_pending = false;
        last_edge_ms = now_ms;
        settling     = true;
    }

    /* Unsigned subtraction keeps working when the ms counter wraps around */
    if (settling && (uint32_t)(now_ms - last_edge_ms) >= DOOR_DEBOUNCE_MS) {
        settling = false;
        bool open_now = door_read_raw();
        if (open_now != stable_open) {
            stable_open = open_now;
            return true;            /* real change -> caller sends DOOR:xxx */
        }
    }
    return false;
}
