# libmpsse 1.3

Unmodified sources from [devttys0/libmpsse](https://github.com/devttys0/libmpsse) commit `3bfdfa325b973cf2eda31cb8130779dccf415c6f` (2023-08-11), the tree `AC_INIT` calls 1.3.

`mpsse.c`, `mpsse.h`, `support.h` and `fast.c` are upstream. `support.c` has one added line, `#include <stdlib.h>`, because it calls `malloc` and PHP 8.5 compiles extensions as C23, which rejects an implicit declaration. `config.h` is the one line configure would generate for `Version()` (`PACKAGE_VERSION`). `LICENSE` is upstream's BSD-2-Clause notice.

These files are compiled into ext-mpsse. They are not installed as a shared library. libmpsse has no Homebrew formula and no Debian or Ubuntu package (the 2017 ITP never landed), and the upstream makefile installs a `libmpsse.so` with `install -D`, which macOS does not have, and exports `Open`, `Close`, `Read` and `Write` as global symbols. The extension links the system libftdi1 instead.
