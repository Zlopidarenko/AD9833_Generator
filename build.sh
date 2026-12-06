#!/bin/sh
set -eu
cd "$(dirname "$0")"
command -v avr-gcc >/dev/null 2>&1 || { echo "avr-gcc not found" >&2; exit 1; }
command -v avr-objcopy >/dev/null 2>&1 || { echo "avr-objcopy not found" >&2; exit 1; }
make clean
if [ -n "${F_CPU:-}" ]; then
    make all TARGET="${TARGET:-atmega88pa}" F_CPU="$F_CPU"
else
    make all TARGET="${TARGET:-atmega88pa}"
fi
