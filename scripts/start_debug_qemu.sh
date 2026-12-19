#!/bin/bash

set -euo pipefail

project_dir=$(realpath "$(dirname -- "${BASH_SOURCE[0]}")/..")
build_dir=${project_dir}/build

mkdir -p "$build_dir"
cd "$build_dir"

cmake -S $project_dir -B $build_dir --preset clang-debug -DMM_RUNNING_IN_QEMU=ON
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
