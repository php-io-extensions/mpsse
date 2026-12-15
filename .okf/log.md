# Update Log

## 2026-12-14

* **Version**: 0.11.0 in `composer.json` and `PHP_MPSSE_VERSION` (`php_mpsse.h`). `branch-alias` `dev-main` is `0.11.x-dev`. libmpsse stays 1.3.
* **Update**: Installers put the target PHP's bin directory first on `PATH` and pass that `php-config`, so an NTS `php-config` earlier on `PATH` cannot configure a ZTS build. — [Build](runbooks/build.md).
* **Creation**: ext-mpsse 0.11.0, libmpsse 1.3 compiled in and bound 1:1 under `Mpsse\`. — [Module](architecture/module.md), [Library](architecture/library.md), [Guards](architecture/guards.md), [Functions](api/functions.md), [Constants](api/constants.md), [Build](runbooks/build.md).
