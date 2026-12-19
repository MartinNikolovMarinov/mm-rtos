#!/bin/bash

set -euo pipefail

build_dir=$(realpath "$(dirname -- "${BASH_SOURCE[0]}")/../build")

cd -- "$build_dir"

if [ -f qemu-debug.pid ]; then
    # If Qemu debug pid file is created then kill that process.
    echo "Terminating QEMU"
    kill $(cat qemu-debug.pid)
    rm -f qemu-debug.pid
else
    echo "QEMU Already terminated"
fi
