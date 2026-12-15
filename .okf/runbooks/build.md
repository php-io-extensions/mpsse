---
type: Runbook
title: Build, install, test
description: libftdi1 and libusb prerequisites, gen_stub, scratch builds, the two installers, Pest, PIE.
resource: install-macos.sh
tags: [mpsse, build, linux, macos, pest, pie]
status: draft
generated: { by: grok/4.7, at: 2026-12-14T20:20:00Z }
sources:
  - id: mac
    resource: install-macos.sh
    title: install-macos.sh
  - id: debian
    resource: install-debian-trixie.sh
    title: install-debian-trixie.sh
  - id: config
    resource: config.m4
    title: config.m4
---

# Needs

php-dev per target PHP, a C compiler, pkg-config, libftdi1 ≥ 1.5 and libusb-1.0 ≥ 1.0.16. macOS `brew install libftdi libusb pkgconf`. Debian and Pi `apt install pkg-config libftdi1-dev libusb-1.0-0-dev`. libmpsse is not installed; it is compiled from `libmpsse/`.[^config]

# Stub to arginfo

Edit `mpsse.stub.php`, never `mpsse_arginfo.h`:

```bash
php "$(php-config --prefix)/lib/php/build/gen_stub.php" mpsse.stub.php
```

No `use` statements. `const DO` cannot appear in the stub. `Mpsse\DO` is registered in `mpsse.c`. Commit the stub and the arginfo together.

# Scratch build

```bash
phpize && ./configure --enable-mpsse && make -j"$(nproc 2>/dev/null || sysctl -n hw.ncpu)"
php -n -d extension="$PWD/modules/mpsse.so" vendor/bin/pest
```

Use the `phpize` and `php-config` of the PHP that will load the module. An NTS module does not load in ZTS.

`phpize --clean` deletes `tests/*.php`. PHP's phpize treats every `.php` file in `tests/` as a generated run-tests leftover. This suite is Pest, so those files are the tests. Remove the build products named in `.gitignore` instead.

# Installers

Both check `pkg-config --exists 'libftdi1 >= 1.5' 'libusb-1.0 >= 1.0.16'`. They do not look for a libmpsse package. They copy `config.m4`, `mpsse.c`, `php_mpsse.h`, `mpsse_arginfo.h` and the six `libmpsse` build files into a temp directory, put that PHP's bin directory first on `PATH`, configure with its `php-config`, install `mpsse.so`, write `30-mpsse.ini`, and check `extension_loaded('mpsse')`.[^mac][^debian]

- `install-macos.sh [php …]`: default Homebrew `php@8.4` and `php@8.4-zts`; ad-hoc `codesign`.
- `install-debian-trixie.sh [php …]`: default `php` on PATH; versioned `phpize8.4` fallback; `sudo` when not root.

# Tests

`tests/SurfaceTest.php`, Pest v4, no device. Run it under `php84` and `zhp`.

# PIE

`composer.json` `type: php-ext`, extension name `mpsse`, priority 30, NTS and ZTS, Windows excluded, `--enable-mpsse`. The build host needs libftdi1-dev, libusb headers and pkg-config. `.gitattributes` export-ignores tests, `phpunit.xml`, `.okf`, `AGENTS.md`. `composer.json` `version` and `PHP_MPSSE_VERSION` move together.

[^mac]: install-macos.sh
[^debian]: install-debian-trixie.sh
[^config]: config.m4
