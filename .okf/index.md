---
okf_version: "0.2"
---

# ext-mpsse

* [Module](architecture/module.md) - Scope, file layout, what is compiled in, linkage, ZTS cache, class registration.
* [Library](architecture/library.md) - Why libmpsse 1.3 is compiled into the module, the one source edit, hidden symbols.
* [Guards](architecture/guards.md) - Where libmpsse 1.3 would crash, leak or truncate from PHP, and the binding code that prevents each case.

# API

* [Functions](api/functions.md) - Every bound libmpsse call, return conventions, argument ranges, what is not bound.
* [Constants](api/constants.md) - Every mpsse.h enum member and numeric define, namespaced, and `Mpsse\DO`.

# Runbooks

* [Build, install, test](runbooks/build.md) - libftdi1/libusb prerequisites, gen_stub, the two installers, Pest, PIE.
