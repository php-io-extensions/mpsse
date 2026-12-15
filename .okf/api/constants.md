---
type: API
title: Constants
description: Every mpsse.h enum member and numeric define, registered as Mpsse\NAME, plus DO.
resource: mpsse.stub.php
tags: [mpsse, constants, mpsse.h]
status: draft
generated: { by: grok/4.7, at: 2026-12-14T20:15:00Z }
sources:
  - id: header
    resource: libmpsse/mpsse.h
    title: mpsse.h
---

# Where they live

`@cvalue` constants in `mpsse.stub.php`, registered as `Mpsse\NAME` (`REGISTER_LONG_CONSTANT("Mpsse\\SPI0", SPI0, ...)`). They are not global. ext-ftdi can be loaded in the same process; `BITMODE_RESET` there and `Mpsse\BITMODE_RESET` here do not collide.

`NULL_CONTEXT_ERROR_MSG` is a string macro and is not registered.

# DO

`enum pins` has `DO = 2`. `do` is a PHP keyword, so `const DO` is a parse error and `\Mpsse\DO` is not valid PHP source. `mpsse.c` registers `Mpsse\DO` after `register_mpsse_symbols()`. User code reads it with `constant('Mpsse\DO')`.

# Groups

| Group | Names |
|---|---|
| Result and endianness | `MPSSE_OK`, `MPSSE_FAIL`, `MSB`, `LSB` |
| Sizes and timings | `CHUNK_SIZE`, `SPI_RW_SIZE`, `SPI_TRANSFER_SIZE`, `I2C_TRANSFER_SIZE`, `LATENCY_MS`, `TIMEOUT_DIVISOR`, `USB_TIMEOUT`, `SETUP_DELAY`, `CMD_SIZE`, `MAX_SETUP_COMMANDS`, `SS_TX_COUNT` |
| Levels | `LOW`, `HIGH`, `NUM_GPIOL_PINS`, `NUM_GPIO_PINS`, `DEFAULT_TRIS`, `DEFAULT_PORT` |
| Bitmode | `BITMODE_RESET`, `BITMODE_MPSSE` |
| `enum interface` | `IFACE_ANY`, `IFACE_A`, `IFACE_B`, `IFACE_C`, `IFACE_D` |
| `enum clock_rates` | `ONE_HUNDRED_KHZ` through `SIXTY_MHZ` |
| `enum modes` | `SPI0`, `SPI1`, `SPI2`, `SPI3`, `I2C`, `GPIO`, `BITBANG` |
| `enum pins` | `SK`, `DO`, `DI`, `CS`, `GPIO0`, `GPIO1`, `GPIO2`, `GPIO3` |
| `enum gpio_pins` | `GPIOL0`..`GPIOL3`, `GPIOH0`..`GPIOH7` |
| `enum i2c_ack` | `ACK`, `NACK` |
| `enum mpsse_commands` | `INVALID_COMMAND`, `ENABLE_ADAPTIVE_CLOCK`, `DISABLE_ADAPTIVE_CLOCK`, `ENABLE_3_PHASE_CLOCK`, `DISABLE_3_PHASE_CLOCK`, `TCK_X5`, `TCK_D5`, `CLOCK_N_CYCLES`, `CLOCK_N8_CYCLES`, `PULSE_CLOCK_IO_HIGH`, `PULSE_CLOCK_IO_LOW`, `CLOCK_N8_CYCLES_IO_HIGH`, `CLOCK_N8_CYCLES_IO_LOW`, `TRISTATE_IO` |
| `enum low_bits_status` | `STARTED`, `STOPPED` |

Values come from `mpsse.h` at compile time. `IFACE_*` aliases libftdi's `INTERFACE_*` values.

[^header]: mpsse.h
