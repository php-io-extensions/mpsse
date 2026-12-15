---
type: Architecture
title: Guards
description: Where libmpsse 1.3 would crash, leak or truncate from PHP, and the binding code that prevents each case.
resource: mpsse.c
tags: [mpsse, libmpsse, lifetime, leak]
status: draft
generated: { by: grok/4.7, at: 2026-12-14T20:15:00Z }
sources:
  - id: binding
    resource: mpsse.c
    title: mpsse.c
  - id: upstream-c
    resource: libmpsse/mpsse.c
    title: upstream mpsse.c
  - id: upstream-fast
    resource: libmpsse/fast.c
    title: upstream fast.c
---

# Released context

`Close()` frees the struct. The object stores NULL. A second `Close()` does nothing. Every other function, and every property read, throws `Error` ("released by Close()") instead of passing NULL. `Start()` and `Stop()` write `mpsse->status` on the failure path. `FlushAfterRead()`, `PinState()` and `Tristate()` dereference the pointer with no NULL check.[^upstream-c]

# libusb leak on a failed open

`OpenIndex()` calls `ftdi_init()`. If the device is missing, `open` stays 0 and the libusb context is live. `Close()` deinits only when `open` is set, then `free()`s the struct. `mpsse_release()` calls `ftdi_deinit()` first when `open` is 0 and `ftdi.usb_ctx` is set, then `Close()`.

C `MPSSE()` uses that `Close()` on every failed attempt except the last. PHP `MPSSE()` walks `supported_devices` with `Open()` and `mpsse_release()` and does not call C `MPSSE()`. The result matches the C function: the first opened device, or the last unopened context.[^binding]

# Buffers

`Read()` and `Transfer()` return `malloc`'d memory. The binding copies it into a PHP string and `free()`s it. NULL with a size above 0 is false. NULL with size 0 is `""`, because `malloc(0)` and a failed 0-byte read are the same pointer.

# Sizes and pins

| Call | Library | Binding |
|---|---|---|
| `ReadBits(size)` | size above 8 becomes 8; size below 1 indexes `rdata[size - 1]` after `InternalRead` | `ValueError` unless size is 1..8 |
| `WriteBits(size)` | size above 8 becomes 8 | `ValueError` unless size is 0..8 |
| `Read` / `Transfer` / `Fast*` size | negative `size` is a huge `malloc` or a skipped loop | `ValueError` below 0 or above `INT_MAX`; a write size also cannot exceed the string |
| `PinHigh` / `PinLow` / `PinState` | a negative pin is a negative shift; `gpio_write` treats `pin < 4` as the low nibble even when pin is negative | `ValueError` unless pin is 0..11 (`NUM_GPIO_PINS - 1`) |

Mode must be one of `SPI0`..`BITBANG`. Endianness must be `MSB` or `LSB`. Interface must be `IFACE_ANY`..`IFACE_D`. VID and PID are 0..65535. `SetClock` frequency is 0..`UINT32_MAX`. `Open` frequency is 0..`INT_MAX`, because that parameter is a C `int` passed into `SetClock`'s `uint32_t`.

# Fast buffer

`fast_rw_buf` is one global array. `FastWrite`, `FastRead` and `FastTransfer` use it. The binding holds `mpsse_fast_mutex` across each of those three calls so two ZTS threads do not interleave a command and its payload.

# FastTransfer

`FastTransfer()` is not rewritten. `build_block_buffer()` returns a pointer. The function compares that pointer to `MPSSE_OK` (0) and, on the true branch, writes `fast_rw_buf` without sending `wdata`. When the allocation succeeds the pointer is non-NULL, the comparison fails, and the block is leaked. An unopened context returns `MPSSE_FAIL` before that path. The PHP function still calls `FastTransfer()`.[^upstream-fast]

[^binding]: mpsse.c
[^upstream-c]: upstream mpsse.c
[^upstream-fast]: upstream fast.c
