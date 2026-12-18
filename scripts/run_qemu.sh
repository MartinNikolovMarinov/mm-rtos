#!/bin/bash

set -euo pipefail

build_dir=$(realpath "$(dirname -- "${BASH_SOURCE[0]}")/../build")

cd -- "$build_dir"

cmake --build "$build_dir"

echo "Starting QEMU. Press Ctrl+C to stop."
exec qemu-system-aarch64 \
    -machine raspi3b \
    -accel tcg \
    -kernel kernel8.img \
    -display none \
    -serial stdio \
    -monitor none
