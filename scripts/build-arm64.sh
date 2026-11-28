#!/usr/bin/env bash
##
# @file     build-arm64.sh
# @brief    Build the arm64 (BCM2711) kernel into a kernel-only build tree
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

# Kernel-only arm64 build (MICROKERNEL_KERNEL_ONLY, ADR_0024). The x86-64 build
# invokes this script to produce build/arm64/kernel.elf for the boot.arm64 QEMU
# test.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="$ROOT/build/arm64"

cmake -S "$ROOT" -B "$OUT" -G Ninja \
    -DMICROKERNEL_ARCH=arm64 \
    -DCMAKE_TOOLCHAIN_FILE=cmake/clang-arm64.cmake \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON >/dev/null

cmake --build "$OUT" --target kernel.elf "$@"
