#ifndef RELAY_H
#define RELAY_H

#include <stdint.h>
#include <stdbool.h>

/* Configure PA2 (lamp) and PA3 (plug) as outputs. Both relays start OFF. */
void Relay_Init(void);

/* Called by protocol.c when the app sends LAMP:x / PLUG:x */
void Relay_SetLamp(bool on);
void Relay_SetPlug(bool on);

/* Read back the commanded state (true = relay ON). */
bool Relay_IsLampOn(void);
bool Relay_IsPlugOn(void);

#endif // RELAY_H
