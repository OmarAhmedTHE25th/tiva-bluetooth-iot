# Tiva Bluetooth IoT

Bare-metal smart-home firmware for a Texas Instruments Tiva C TM4C123GH6PM
microcontroller. The project is designed to communicate with a Bluetooth
module over UART, control household loads through relays, and report door and
temperature information.

## What the project does

The firmware provides the building blocks for a Bluetooth-controlled home
controller:

- Controls a lamp and a plug through relay outputs.
- Receives newline-terminated commands from a Bluetooth module.
- Sends acknowledgements and status updates back over Bluetooth.
- Tracks door state and reports `DOOR:OPEN` or `DOOR:CLOSED`.
- Tracks temperature and reports it as `TEMP:XX.X`.
- Activates a temperature alarm when the measured temperature exceeds a
  configurable limit.

`main.c` initializes and connects the relay, door-sensor, temperature-sensor,
Bluetooth UART, protocol, and timer modules. Its main loop processes Bluetooth
commands, reports debounced door-state changes, and samples the LM35 once per
second to update the temperature and alarm state.

## Repository structure

```text
.
├── firmware/
│   ├── CMakeLists.txt          # Cross-compilation and firmware build rules
│   ├── inc/                    # Public headers and TM4C123 register definitions
│   │   ├── board_pins.h        # Board pin mapping
│   │   ├── adc.h               # ADC0 sequencer 3 interface
│   │   ├── door_sensor.h       # Door sensor interface
│   │   ├── protocol.h          # Home state and Bluetooth protocol interface
│   │   ├── relay.h             # Lamp and plug relay interface
│   │   ├── lm35.h              # LM35 temperature interface
│   │   ├── temp_sensor.h       # Temperature sensor interface
│   │   ├── timer.h             # Timer compatibility interface
│   │   ├── systick.h           # SysTick timebase interface
│   │   ├── tm4c123gh6pm.h      # MCU peripheral register definitions
│   │   └── uart_bt.h           # Bluetooth UART interface
│   ├── src/                    # C application and peripheral implementations
│   │   ├── main.c              # Application initialization and main loop
│   │   ├── protocol.c          # Command parsing and home-state management
│   │   ├── adc.c               # ADC0 driver
│   │   ├── lm35.c              # LM35 sampling and conversion
│   │   ├── systick.c           # 1 ms timebase and one-second flag
│   │   ├── uart_bt.c           # UART1 Bluetooth transport
│   │   ├── relay.c             # Relay driver implementation
│   │   ├── door_sensor.c       # Door sensor driver implementation
│   │   ├── temp_sensor.c       # Temperature sensor compatibility adapter
│   │   └── timer.c             # Timer compatibility adapter
│   └── startup/
│       ├── startup.c           # Reset handler and interrupt vector table
│       └── tm4c123gh6pm.ld     # TM4C123 linker script
└── .gitignore
```

## Bluetooth protocol

Commands are ASCII lines terminated with `\n`:

| Command | Effect |
| --- | --- |
| `LAMP:1` / `LAMP:0` | Turn the lamp relay on/off |
| `PLUG:1` / `PLUG:0` | Turn the plug relay on/off |
| `LIMIT:<value>` | Set the temperature alarm limit |
| `STATUS?` | Send the complete current state |

UART1 uses PB0 (RX) and PB1 (TX), 9600 baud, 8 data bits, no parity, and one
stop bit. Responses include acknowledgements such as `ACK:LAMP:1` and status
lines such as `LAMP:1`, `TEMP:25.0`, and `ALARM:0`.

## Building

Install CMake and an ARM GNU toolchain in the same environment that runs
CMake, then configure and build from the firmware directory. For WSL:

```bash
sudo apt update
sudo apt install cmake gcc-arm-none-eabi
cd firmware
cmake -S . -B cmake-build-wsl
cmake --build cmake-build-wsl
```

Run those commands from the repository root in WSL.
The CMake configuration targets an ARM Cortex-M4 with hardware floating point.
For Windows builds, use Windows CMake with the Windows ARM GNU toolchain.
Do not use the Windows `.exe` compiler from WSL or share a CMake build
directory between Windows and WSL; CMake caches absolute paths and
environment-specific compiler settings.
It produces:

- `tiva_smart_home.elf` - debug-symbol firmware image
- `tiva_smart_home.bin` - raw binary suitable for a programmer
- `tiva_smart_home.map` - linker map file

The toolchain must provide `arm-none-eabi-gcc` and
`arm-none-eabi-objcopy`.

## Application and peripherals

At startup, `main.c` enables the Cortex-M4 FPU, disables interrupts while
initializing modules, then enables interrupts before entering the main loop.
SysTick provides a 1 ms timebase used for temperature sampling and door
debouncing. The startup vector routes SysTick and GPIO Port A interrupts to
their handlers.

The ADC0 sequencer samples the LM35 on PE3/AIN0 and averages 16 readings.
`TempSensor_ReadC()` returns the result in degrees Celsius. The main loop
reports the initial temperature at startup and then refreshes it every second;
`Protocol_UpdateTemperature()` also evaluates and reports alarm-state changes.
The door sensor on PA4 uses an interrupt to detect edges and is debounced in
the main loop. Relays on PA2 and PA3 are initialized off and controlled by
Bluetooth commands.

The SysTick setup assumes a 16 MHz system clock, and UART1 uses the 16 MHz
PIOSC for its 9600-baud configuration. Update the timer and UART configuration
if the board clock setup changes.

## Hardware target

The firmware targets the TM4C123GH6PM MCU and uses its memory-mapped
peripheral registers directly. The startup code initializes the data and BSS
sections, installs the interrupt vector table, and calls `main`; no operating
system or vendor HAL is used.
