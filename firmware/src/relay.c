#include "relay.h"
#include "board_pins.h"
#include "tm4c123gh6pm.h"

static bool lamp_on = false;
static bool plug_on = false;

/**
 * @brief Drives one relay pin while accounting for active-low or active-high hardware.
 * @param pin GPIO pin mask for the relay.
 * @param on Desired logical relay state.
 */
static void relay_write(uint32_t pin, bool on)
{
#if RELAY_ACTIVE_LOW
    bool pin_high = !on;
#else
    bool pin_high = on;
#endif
    if (pin_high) {
        GPIO_PORTA_DATA_R |= pin;
    } else {
        GPIO_PORTA_DATA_R &= ~pin;
    }
}

/**
 * @brief Configures relay GPIO pins and initializes both relays to off.
 */
void Relay_Init(void)
{
    /* 1. Clock Port A and wait until it is ready */
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R0;
    while ((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R0) == 0) {}

    /* 2. Plain digital GPIO on PA2, PA3 (no analog, no alternate function) */
    GPIO_PORTA_AMSEL_R &= ~RELAY_PINS;
    GPIO_PORTA_AFSEL_R &= ~RELAY_PINS;
    GPIO_PORTA_PCTL_R  &= ~0x0000FF00;     /* PCTL nibbles for PA2, PA3 */

    /* 3. Put the OFF level in the data register BEFORE making the pins
     *    outputs, so the relays never click on during power-up. */
    relay_write(LAMP_RELAY_PIN, false);
    relay_write(PLUG_RELAY_PIN, false);

    /* 4. Outputs + digital enable */
    GPIO_PORTA_DIR_R |= RELAY_PINS;
    GPIO_PORTA_DEN_R |= RELAY_PINS;

    lamp_on = false;
    plug_on = false;
}

/**
 * @brief Sets the lamp relay state and updates cached application state.
 * @param on true to energize the lamp relay, false to turn it off.
 */
void Relay_SetLamp(bool on)
{
    lamp_on = on;
    relay_write(LAMP_RELAY_PIN, on);
}

/**
 * @brief Sets the plug relay state and updates cached application state.
 * @param on true to energize the plug relay, false to turn it off.
 */
void Relay_SetPlug(bool on)
{
    plug_on = on;
    relay_write(PLUG_RELAY_PIN, on);
}

/**
 * @brief Reports whether the lamp relay is logically on.
 * @return true when the lamp relay is on, false otherwise.
 */
bool Relay_IsLampOn(void) { return lamp_on; }

/**
 * @brief Reports whether the plug relay is logically on.
 * @return true when the plug relay is on, false otherwise.
 */
bool Relay_IsPlugOn(void) { return plug_on; }
