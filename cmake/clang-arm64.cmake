##
# @file     clang-arm64.cmake
# @brief    LLVM cross-toolchain configuration for arm64 microkernel targets
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

# LLVM cross-toolchain configuration for Microkernel. Kernel target:
# aarch64-unknown-none-elf (Ring 0, BCM2711 QEMU raspi4b, ADR_0024).
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(CMAKE_C_COMPILER   clang)
set(CMAKE_ASM_COMPILER clang)
set(CMAKE_AR           llvm-ar)
set(CMAKE_RANLIB       llvm-ranlib)
set(CMAKE_LINKER       ld.lld)
set(CMAKE_OBJCOPY      llvm-objcopy)
set(CMAKE_OBJDUMP      llvm-objdump)
set(CMAKE_NM           llvm-nm)
set(CMAKE_STRIP        llvm-strip)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_FLAGS_INIT   "-target aarch64-unknown-none-elf")
set(CMAKE_ASM_FLAGS_INIT "-target aarch64-unknown-none-elf")
