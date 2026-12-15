# Security Policy

## Supported versions

ext-mpsse is pre-1.0. No 0.x release receives security fixes or advisories; fixes land in the
next release line. Security support starts with 1.0.

| Version | Security fixes |
|---------|----------------|
| < 1.0   | No             |

## Reporting a vulnerability

Please don't open a public issue for a security problem.

Report it privately through GitHub: the **Report a vulnerability** button on the
[php-io-extensions/mpsse](https://github.com/php-io-extensions/mpsse) repository's **Security** tab.
If that isn't available, email **info@projectsaturnstudios.com**.

Include what you found, the affected version, your platform, PHP build (NTS or ZTS) and the
libftdi1 version (`php --ri mpsse` shows it), and steps to reproduce. Reports are read and weighed
for the release line in development; before 1.0 there is no response-time commitment.

A defect in libmpsse, libftdi1 or libusb itself belongs with those projects. Report it here as well
when ext-mpsse should guard against it, as it already does for `Close()` skipping `ftdi_deinit()`
on a context that never opened, and for `ReadBits()` indexing `rdata[size - 1]` when `size` is below 1.

## Security model

ext-mpsse binds libmpsse 1.3 one to one. Each function performs the libmpsse call with the
privileges of the PHP process, the same as C code linked into that process. Load it only where
every PHP script the process runs is trusted, such as a CLI program driving hardware. Do not load
it into a shared web host.

- **Device access.** Any FTDI device the process may open can be opened, reset, and driven through
  its pins. On Linux, opening a device detaches the kernel's `ftdi_sio` driver from that interface.
  Grant USB access through a udev rule scoped to the devices and group that need it, not by running
  PHP as root.
- **Pins.** `Write()`, `PinHigh()`, `PinLow()`, `WritePins()`, `Tristate()` and the rest drive the
  chip's pins. A script can clock a bus or short a line. That is the call it asked for.
- **Memory ownership.** A context is a PHP object that owns its C pointer. It cannot be created with
  `new`, cloned or serialized. `Close()` deinits a libusb context libmpsse would leak, and calls on
  a released context throw `Error`. `Read()` and `Transfer()` free the buffer libmpsse mallocs.
- **Arguments.** Sizes, pin numbers, USB IDs, modes and endianness are checked. Out-of-range values
  throw `ValueError`; nothing is truncated into a different value. `ReadBits()` will not take a size
  that indexes before the start of the buffer.

A report is in scope when ext-mpsse itself reads or writes memory it should not: a size check that
can be bypassed, a context used after `Close()`, a buffer libmpsse allocated that PHP never frees,
a crash reachable from well-formed PHP arguments. Effects of a valid libmpsse call the script asked
for, such as driving pins on an FT232H, are the documented behavior.
