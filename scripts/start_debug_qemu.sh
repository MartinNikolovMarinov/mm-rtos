#!/bin/bash

set -euo pipefail

build_dir=$(realpath "$(dirname -- "${BASH_SOURCE[0]}")/../build")

cd -- "$build_dir"

cmake --build .

if [[ -d "qemu-debug.pid" ]]; then
    bash scripts/stop_debug_qemu.sh
fi

echo "Starting QEMU. Press Ctrl+A, then X to exit."
exec qemu-system-aarch64 \
    -machine raspi3b \
    -accel tcg \
    -kernel kernel8.img \
    -display none \
    -serial file:uart.log \
    -monitor none \
    -semihosting-config enable=on,target=native \
    -S -gdb tcp:127.0.0.1:1234 \
    -daemonize \
    -pidfile qemu-debug.pid
