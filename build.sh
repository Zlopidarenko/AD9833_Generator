#!/bin/sh
set -eu
cd "$(dirname "$0")"
command -v avr-gcc >/dev/null 2>&1 || { echo "avr-gcc not found; install avr-gcc and avr-libc" >&2; exit 1; }
command -v avr-objcopy >/dev/null 2>&1 || { echo "avr-objcopy not found" >&2; exit 1; }
make clean
make all
