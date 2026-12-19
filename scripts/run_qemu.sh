#!/bin/bash

set -euo pipefail

project_dir=$(realpath "$(dirname -- "${BASH_SOURCE[0]}")/..")
build_dir=${project_dir}/build

mkdir -p "$build_dir"
cd "$build_dir"

cmake -S $project_dir -B $build_dir --preset clang-debug -DMM_RUNNING_IN_QEMU=ON
cmake --build .

echo "Starting QEMU..."
exec qemu-system-aarch64 \
    -machine raspi3b \
    -accel tcg \
    -kernel "kernel8.img" \
    -display none \
    -serial stdio \
    -monitor none \
    -semihosting-config enable=on,target=native
