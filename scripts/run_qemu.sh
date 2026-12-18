#!/bin/bash

set -euo pipefail

build_dir=$(realpath "$(dirname -- "${BASH_SOURCE[0]}")/../build")

cd -- "$build_dir"

cmake --build .

# echo "Starting QEMU. Exits when kernel_main returns; Ctrl+C stops it early."
exec qemu-system-aarch64 \
    -machine raspi3b \
    -accel tcg \
    -kernel "kernel8.img" \
    -display none \
    -serial stdio \
    -monitor none \
    -semihosting-config enable=on,target=native
