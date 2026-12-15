---
type: Architecture
title: Library
description: libmpsse 1.3 is compiled into the module because it is not packaged and its public symbols collide with everything else.
resource: libmpsse/
tags: [mpsse, libmpsse, vendor, visibility]
status: draft
generated: { by: grok/4.7, at: 2026-12-14T20:15:00Z }
sources:
  - id: upstream
    resource: https://github.com/devttys0/libmpsse/commit/3bfdfa325b973cf2eda31cb8130779dccf415c6f
    title: devttys0/libmpsse 3bfdfa32
    author: Craig Heffner
    last_modified: 2023-08-11
  - id: itp
    resource: https://bugs.debian.org/869389
    title: Debian ITP 869389, never uploaded
---

# Why it is compiled in

libmpsse 1.3 is the library this extension binds. It is not installed from a package manager on the systems this extension supports:

- Homebrew has no formula.
- Debian and Ubuntu have no `libmpsse-dev`. Bug [#869389](https://bugs.debian.org/869389) was an ITP in 2017 and was not uploaded. A later Ubuntu PPA carried a different 1.4.0 tree and is not a distribution package.
- The FreeBSD port was removed in 2020.

Upstream's own build is not something to point pkg-config at. `AC_INIT` is 1.3, there is no `.pc` file, `make install` uses `install -D` (absent on macOS), the product is `libmpsse.so` even on Darwin, and the exported symbols include `Open`, `Close`, `Read` and `Write`.

Compiling `libmpsse/mpsse.c`, `support.c` and `fast.c` into `mpsse.so` with `-fvisibility=hidden` leaves one exported symbol, `_get_module`. The module's external libraries are libftdi1 and libusb, which are packaged.[^upstream]

# What is upstream

Commit `3bfdfa325b973cf2eda31cb8130779dccf415c6f` (2023-08-11). `mpsse.c`, `mpsse.h`, `support.h` and `fast.c` are unmodified. `config.h` is the `PACKAGE_VERSION "1.3"` line configure would write; `Version()` reads it.

`support.c` has one added line, `#include <stdlib.h>`. It calls `malloc`. PHP 8.4 and 8.5 phpize compile extensions as C23, which rejects an implicit declaration. The call is unchanged.

# What is not patched

`FastTransfer()` is not rewritten. `build_block_buffer()` returns a pointer, and the function compares that pointer to `MPSSE_OK` (0). When the allocation succeeds the pointer is non-NULL, the comparison fails, the block is leaked, and `wdata` is not sent. The binding still calls it. See [Guards](guards.md).

[^upstream]: devttys0/libmpsse 3bfdfa32
