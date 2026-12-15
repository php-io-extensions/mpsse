<div align="center" id="header">

<h1>ext-mpsse</h1>

<h3>libmpsse 1.3 bindings for PHP 8.4+: SPI, I²C and GPIO on FTDI MPSSE chips</h3>

[![CI](https://img.shields.io/github/actions/workflow/status/php-io-extensions/mpsse/ci.yml?style=flat-square&label=CI)](https://github.com/php-io-extensions/mpsse/actions/workflows/ci.yml)
[![Packagist](https://img.shields.io/packagist/v/php-io-extensions/mpsse?style=flat-square)](https://packagist.org/packages/php-io-extensions/mpsse)
[![PHP](https://img.shields.io/packagist/dependency-v/php-io-extensions/mpsse/php?style=flat-square&label=PHP)](https://packagist.org/packages/php-io-extensions/mpsse)
[![License](https://img.shields.io/github/license/php-io-extensions/mpsse?style=flat-square)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-linux_%7C_macos-blue?style=flat-square&logo=linux&logoColor=white)](https://github.com/devttys0/libmpsse)
[![OKF](https://img.shields.io/badge/OKF-0.2-6f42c1?style=flat-square&label=knowledge%20bundle)](.okf/index.md)
[![PIE](https://img.shields.io/badge/PIE-installable-4f5b93?style=flat-square&logo=php&logoColor=white)](https://github.com/php/pie)

</div>

An FTDI FT232H, FT2232H or FT4232H speaks SPI, I²C and GPIO through its MPSSE engine. [libmpsse](https://github.com/devttys0/libmpsse) is the small C library that opens the chip through libftdi, sets the clock and the SPI mode, and moves bytes.

**ext-mpsse** binds that library one to one. Each public function in `mpsse.h` is a PHP function of the same name in the `Mpsse` namespace. The context is a `Mpsse\MpsseContext` that owns the C pointer. Return codes are libmpsse's (`MPSSE_OK`, `MPSSE_FAIL`), never thrown.

libmpsse is compiled into the module. It is not a Homebrew formula, and it is not a Debian or Ubuntu package (the 2017 ITP never landed). Upstream's makefile also installs `libmpsse.so` with `install -D`, which macOS does not have, and it exports `Open`, `Close`, `Read` and `Write` as global symbols. Shipping those as a shared library next to PHP is the wrong shape. The sources live in [`libmpsse/`](libmpsse/) at upstream commit `3bfdfa32`, compiled with `-fvisibility=hidden`, and the module links the system libftdi1. `microscrap/mpsse` is a separate package: a pure-PHP port of the same ideas on top of ext-ftdi.

```php
use function Mpsse\Close;
use function Mpsse\ErrorString;
use function Mpsse\Open;
use function Mpsse\Start;
use function Mpsse\Stop;
use function Mpsse\Transfer;
use function Mpsse\Write;
use const Mpsse\IFACE_A;
use const Mpsse\MSB;
use const Mpsse\ONE_MHZ;
use const Mpsse\SPI0;

$spi = Open(0x0403, 0x6014, SPI0, ONE_MHZ, MSB, IFACE_A, '', '')
    ?? throw new RuntimeException('Open() failed');

if ($spi->open !== 1) {
    throw new RuntimeException(ErrorString($spi));
}

Start($spi);
$read = Transfer($spi, "\x9F\x00\x00\x00", 4);   // SPI flash JEDEC ID, or false
Stop($spi);
Write($spi, "\x06", 1);                          // write enable, MPSSE_OK or MPSSE_FAIL

Close($spi);
```

`Open()` returns a context even when the device is missing (`$spi->open === 0`). It returns null only when `malloc` fails. An empty description or serial means NULL to libmpsse: match any device of that VID/PID.

## Requirements

| | |
|---|---|
| OS | Linux or macOS. Windows is excluded in `composer.json`. |
| PHP | 8.4 or newer, NTS or ZTS. |
| Libraries | libftdi1 1.5 or newer and libusb-1.0 1.0.16 or newer, with headers, found through `pkg-config`. libmpsse itself is compiled in. |
| Device access | Read-write access to the USB device. On Linux, a udev rule such as `SUBSYSTEM=="usb", ATTR{idVendor}=="0403", MODE="0660", GROUP="plugdev"`. Opening a device detaches `ftdi_sio` from that interface. |

```bash
# Debian, Ubuntu, Raspberry Pi OS
sudo apt install build-essential pkg-config libftdi1-dev libusb-1.0-0-dev php8.4-dev

# macOS
brew install php@8.4 libftdi libusb pkgconf
```

## Installation

### With PHP PIE

libftdi1 and libusb must be installed first. `configure` looks them up. `sudo` where the extension directory is root-owned:

```bash
pie install php-io-extensions/mpsse
```

### Install script

```bash
git clone https://github.com/php-io-extensions/mpsse.git
cd mpsse

./install-debian-trixie.sh             # Debian Trixie, Ubuntu 24.04+, Raspberry Pi OS
./install-macos.sh                     # Homebrew php@8.4 and php@8.4-zts
./install-macos.sh /path/to/bin/php    # either script takes specific PHP binaries
```

### phpize

```bash
phpize
./configure --enable-mpsse
make -j"$(nproc 2>/dev/null || sysctl -n hw.ncpu)"
sudo make install
```

Enable it with `extension=mpsse.so`, then:

```console
$ php --ri mpsse

mpsse

mpsse support => enabled
Version => 0.11.0
libmpsse => 1.3
libftdi1 => 1.5
```

## API

Names are libmpsse's, in the `Mpsse` namespace, because the C names are unprefixed. `Mpsse\DO` is the data-out pin mask (2). PHP cannot parse a constant named `DO` (`do` is a keyword), so read it with `constant('Mpsse\DO')`. Every other numeric macro and enum member in `mpsse.h` is `Mpsse\NAME`.

### Object

| Class | Wraps | Lifetime |
|---|---|---|
| `Mpsse\MpsseContext` | `struct mpsse_context *` | Created by `MPSSE()`, `Open()` or `OpenIndex()`. Released by `Close()` or garbage collection. Read-only properties read the struct live: `description`, `mode`, `status`, `flushAfterRead`, `vid`, `pid`, `clock`, `xsize`, `open`, `endianess`, `tris`, `pstart`, `pstop`, `pidle`, `gpioh`, `trish`, `bitbang`, `tx`, `rx`, `txrx`, `tack`, `rack`. `endianess` keeps libmpsse's spelling. `toArray()` returns them all. |

It cannot be created with `new`, cloned or serialized. A second `Close()` does nothing. Any other call on a released context throws `Error`.

### Functions

| Group | Functions |
|---|---|
| Open | `MPSSE(mode, freq, endianess): ?MpsseContext`, `Open(vid, pid, mode, freq, endianess, interface, description, serial)`, `OpenIndex(..., index)`, `Close`, `ErrorString`, `Version(): int` |
| Setup | `SetMode`, `EnableBitmode`, `SetClock`, `GetClock`, `GetVid`, `GetPid`, `GetDescription`, `SetLoopback`, `SetCSIdle`, `FlushAfterRead` |
| Transfer | `Start`, `Stop`, `Write(ctx, data, size): int`, `Read(ctx, size): string\|false`, `Transfer(ctx, data, size): string\|false`, `WriteBits`, `ReadBits` |
| I²C ack | `GetAck`, `SetAck`, `SendAcks`, `SendNacks` |
| Pins | `PinHigh`, `PinLow`, `SetDirection`, `WritePins`, `ReadPins`, `PinState`, `Tristate` |
| Fast SPI | `FastWrite(ctx, data, size): int`, `FastRead(ctx, size): array{result, data}`, `FastTransfer(ctx, wdata, size): array{result, data}` |

`Version()` is libmpsse's packed byte: high nibble major, low nibble minor. 1.3 is `0x13`.

### Behavior

- **Return codes** are `MPSSE_OK` (0) and `MPSSE_FAIL` (-1). `ErrorString()` explains a failed open.
- **`Read()` and `Transfer()`** return the bytes, or false when libmpsse returns NULL. The malloc'd buffer is freed. A size of 0 comes back as `""`.
- **`FastRead()` and `FastTransfer()`** return the code and the bytes together. The three `Fast*` calls share one global buffer inside libmpsse; the binding holds a mutex across each call.
- **`FastTransfer()`** is upstream's function, unchanged. It compares the pointer from `build_block_buffer()` to `MPSSE_OK` and then writes `fast_rw_buf`, so on an open SPI context it leaks that block and does not send `wdata`.
- **Arguments** outside the C type, the enum, or a shift the library would perform throw `ValueError`. `ReadBits()` size is 1..8, because size 0 indexes `rdata[-1]` and size above 8 is clamped. `WriteBits()` size is 0..8, so the clamp does not happen silently. Pin numbers are 0..11. VID and PID are 0..65535. Endianness is `MSB` or `LSB`. Mode is `SPI0`..`SPI3`, `I2C`, `GPIO` or `BITBANG`.
- **`MPSSE()`** tries each device in libmpsse's `supported_devices` table, on interface A. It does not call C `MPSSE()`: that function `Close()`s a failed attempt without `ftdi_deinit()`, which leaks the libusb context. The PHP function releases those attempts itself. With no device present it returns the last unopened context, matching the C function's result.

### Not bound

`support.h` (`raw_write`, `raw_read`, `gpio_write`, `is_valid_context`, and the rest) and `fast_rw_buf`. Those are internal to libmpsse.

## Running the test suite

Pest v4, no device. Build, then point `php` at the module:

```bash
phpize && ./configure --enable-mpsse && make -j"$(nproc 2>/dev/null || sysctl -n hw.ncpu)"
composer install
php -n -d extension="$PWD/modules/mpsse.so" vendor/bin/pest
```

`-n` skips `php.ini`, so the suite tests this build. A module only loads in the PHP whose `phpize` built it. Checks against a real FT232H are scratch scripts, never part of the suite.

## Agentic documentation

[`.okf/`](.okf/) is an [Open Knowledge Format](https://github.com/GoogleCloudPlatform/knowledge-catalog/blob/main/okf/SPEC.md) bundle: why libmpsse is compiled in, every guard against a crash or a leak in 1.3, and the function and constant lists. Start at [`.okf/index.md`](.okf/index.md). [`AGENTS.md`](AGENTS.md) is the short rule sheet.

## License

MIT for the binding. libmpsse's sources in [`libmpsse/`](libmpsse/) stay under Craig Heffner's BSD-2-Clause license, which is reproduced in [`libmpsse/LICENSE`](libmpsse/LICENSE).
