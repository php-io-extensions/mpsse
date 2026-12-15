#!/bin/bash

# Builds ext-mpsse in a disposable copy and installs it into each PHP given.
#
#   ./install-macos.sh                      # Homebrew php@8.4 (NTS) and php@8.4-zts
#   ./install-macos.sh /path/to/bin/php ... # specific PHP binaries
#
# For each PHP: phpize/configure/make against that PHP's php-config, copy the
# .so into its extension_dir, re-sign it ad hoc so amfid accepts it on first
# load, and enable it with 30-mpsse.ini in its conf.d scan dir.
# libmpsse is compiled into the module. The machine needs libftdi1 and libusb.

set -Eeuo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
INI_NAME="30-mpsse.ini"
LIB_SOURCES=(mpsse.c mpsse.h support.c support.h fast.c config.h)

die() { printf '✖ %s\n' "$*" >&2; exit 1; }
step() { printf '▶ %s\n' "$*"; }

command -v pkg-config >/dev/null 2>&1 && pkg-config --exists 'libftdi1 >= 1.5' 'libusb-1.0 >= 1.0.16' || die "libftdi1 1.5+ and libusb-1.0 1.0.16+ not found; brew install libftdi libusb pkg-config"

[[ "$(uname -s)" == "Darwin" ]] || die "This installer is for macOS; on Debian and Raspberry Pi OS run install-debian-trixie.sh."

if [[ $# -gt 0 ]]; then
    PHP_BINS=("$@")
else
    PHP_BINS=(/opt/homebrew/opt/php@8.4/bin/php /opt/homebrew/opt/php@8.4-zts/bin/php)
fi

BUILD_DIR=""
cleanup() { if [[ -n "$BUILD_DIR" ]]; then rm -rf "$BUILD_DIR"; fi; }
trap cleanup EXIT

stage_sources() {
    local dest="$1"
    cp "${SCRIPT_DIR}/config.m4" "${SCRIPT_DIR}/mpsse.c" "${SCRIPT_DIR}/php_mpsse.h" "${SCRIPT_DIR}/mpsse_arginfo.h" "${dest}/"
    mkdir -p "${dest}/libmpsse"
    local f
    for f in "${LIB_SOURCES[@]}"; do
        cp "${SCRIPT_DIR}/libmpsse/${f}" "${dest}/libmpsse/"
    done
}

for PHP_BIN in "${PHP_BINS[@]}"; do
    BIN_DIR="$(dirname "$PHP_BIN")"
    PHPIZE="${BIN_DIR}/phpize"
    PHP_CONFIG="${BIN_DIR}/php-config"
    for tool in "$PHP_BIN" "$PHPIZE" "$PHP_CONFIG"; do
        [[ -x "$tool" ]] || die "$tool not found or not executable"
    done

    step "Building for $("$PHP_BIN" -r 'echo PHP_VERSION, PHP_ZTS ? " ZTS" : " NTS";') (${PHP_BIN})"
    BUILD_DIR="$(mktemp -d "${TMPDIR:-/tmp}/mpsse-build.XXXXXX")"
    stage_sources "$BUILD_DIR"
    # PATH often has a different php-config (NTS beside ZTS). phpize's configure
    # follows that unless this bin dir is first and --with-php-config is explicit.
    if ! (cd "$BUILD_DIR" \
        && export PATH="${BIN_DIR}:${PATH}" \
        && "$PHPIZE" \
        && ./configure --enable-mpsse --with-php-config="$PHP_CONFIG" \
        && make -j"$(sysctl -n hw.ncpu)") >"${BUILD_DIR}/build.log" 2>&1; then
        tail -40 "${BUILD_DIR}/build.log" >&2
        die "Build failed for ${PHP_BIN}"
    fi

    EXT_DIR="$("$PHP_BIN" -r 'echo ini_get("extension_dir");')"
    SCAN_DIR="$("$PHP_BIN" -r 'echo PHP_CONFIG_FILE_SCAN_DIR;')"
    [[ -d "$EXT_DIR" ]] || die "extension_dir ${EXT_DIR} does not exist"
    [[ -n "$SCAN_DIR" && -d "$SCAN_DIR" ]] || die "conf.d scan dir '${SCAN_DIR}' does not exist"

    install -m 0755 "${BUILD_DIR}/modules/mpsse.so" "${EXT_DIR}/mpsse.so"
    codesign --force --sign - "${EXT_DIR}/mpsse.so" >/dev/null 2>&1
    printf 'extension=mpsse\n' > "${SCAN_DIR}/${INI_NAME}"

    "$PHP_BIN" -r 'exit(extension_loaded("mpsse") ? 0 : 1);' || die "mpsse did not load in ${PHP_BIN}"
    step "Installed ${EXT_DIR}/mpsse.so, enabled by ${SCAN_DIR}/${INI_NAME}"

    rm -rf "$BUILD_DIR"
    BUILD_DIR=""
done
