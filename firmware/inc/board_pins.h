#ifndef BOARD_PINS_H
#define BOARD_PINS_H

#include <stdint.h>
#include <stdbool.h>

/*
 * Board pin map - CSE322 project (same for every team).
 *
 *   Component            Module pin   TM4C123 pin
 *   Lamp relay           IN           PA2
 *   Plug relay           IN           PA3
 *   Magnetic door switch one wire     PA4   (other wire to GND)
 *   LM35                 OUT          PE3 (AIN0)
 *   HC-05                TXD          PB0 (U1Rx)
 *   HC-05                RXD          PB1 (U1Tx)
 */

/* ---------- Port A (GPIO outputs / door input) ---------- */
#define LAMP_RELAY_PIN      (1U << 2)   /* PA2 */
#define PLUG_RELAY_PIN      (1U << 3)   /* PA3 */
#define DOOR_SWITCH_PIN     (1U << 4)   /* PA4 */

#define RELAY_PINS          (LAMP_RELAY_PIN | PLUG_RELAY_PIN)

/*
 * Most 2-channel 5 V relay modules are ACTIVE-LOW:
 * IN = 0 V  -> relay ON,  IN = 3.3 V -> relay OFF.
 * If your module switches ON when the pin is HIGH, set this to 0.
 */
#define RELAY_ACTIVE_LOW    1

/*
 * Door switch wiring: PA4 has an internal pull-up, the other wire goes to GND.
 * Reed switch (normally open): magnet near (door closed) -> contacts closed
 * -> PA4 reads 0. Magnet away (door open) -> PA4 reads 1.
 * If your sensor works the other way (normally closed), set this to 0.
 */
#define DOOR_OPEN_LEVEL     1

/* Time the door signal must stay unchanged before we accept it (ms). */
#define DOOR_DEBOUNCE_MS    50U

/* GPIO Port A is IRQ number 0 in the NVIC. */
#define GPIOA_IRQ_NUM       0U

/* ---------- Port E / Port B (owned by other modules) ---------- */
#define LM35_PIN            (1U << 3)   /* PE3 = AIN0 */
#define BT_RX_PIN           (1U << 0)   /* PB0 = U1Rx */
#define BT_TX_PIN           (1U << 1)   /* PB1 = U1Tx */

#endif // BOARD_PINS_H
