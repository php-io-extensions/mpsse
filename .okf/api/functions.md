---
type: API
title: Functions
description: Every bound libmpsse call, return conventions, and what stays internal.
resource: mpsse.stub.php
tags: [mpsse, api, libmpsse]
status: draft
generated: { by: grok/4.7, at: 2026-12-14T20:15:00Z }
sources:
  - id: header
    resource: libmpsse/mpsse.h
    title: mpsse.h
  - id: stub
    resource: mpsse.stub.php
    title: mpsse.stub.php
---

# Namespace

Every function is `Mpsse\Name`, the C name unchanged. A global `Open` or `Read` would collide with user code. Classes are `Mpsse\MpsseContext`.

# Calls

| Group | Functions |
|---|---|
| Open | `MPSSE(mode, freq, endianess): ?MpsseContext`, `Open(vid, pid, mode, freq, endianess, interface, description, serial)`, `OpenIndex` adds `index`, `Close(): void`, `ErrorString(): string`, `Version(): int` |
| Setup | `SetMode(endianess): int`, `EnableBitmode(tf): void`, `SetClock(freq): int`, `GetClock(): int`, `GetVid(): int`, `GetPid(): int`, `GetDescription(): string`, `SetLoopback(enable): int`, `SetCSIdle(idle): void`, `FlushAfterRead(tf): void` |
| Bytes | `Start(): int`, `Stop(): int`, `Write(data, size): int`, `Read(size): string\|false`, `Transfer(data, size): string\|false`, `WriteBits(bits, size): int`, `ReadBits(size): int` |
| I²C | `GetAck(): int`, `SetAck(ack): void`, `SendAcks(): void`, `SendNacks(): void` |
| Pins | `PinHigh(pin): int`, `PinLow(pin): int`, `SetDirection(direction): int`, `WritePins(data): int`, `ReadPins(): int`, `PinState(pin, state): int`, `Tristate(): int` |
| Fast | `FastWrite(data, size): int`, `FastRead(size): array{result: int, data: string}`, `FastTransfer(wdata, size): array{result: int, data: string}` |

`Open` and `OpenIndex` return null only when `malloc` fails. A missing device is a context with `open === 0`. `""` for description or serial is NULL. `Version()` is the packed byte, high nibble major and low nibble minor.

`GetDescription()` returns `""` when the C pointer is NULL. `ErrorString()` returns `""` when libftdi returns NULL. libmpsse's own NULL-context message is not used, because a released context throws before the call.

# Not bound

`support.h`: `raw_write`, `raw_read`, `set_timeouts`, `freq2div`, `div2freq`, `build_block_buffer`, `set_bits_low`, `set_bits_high`, `gpio_write`, `is_valid_context`. `fast_build_block_buffer` and `fast_rw_buf`. The SWIG string variants of `Read` and `Transfer`.

[^header]: mpsse.h
[^stub]: mpsse.stub.php
