##
# @file     KernelTargets.cmake
# @brief    Shared Ring 0 compiler, include, and linker settings
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

set(KERNEL_CFLAGS
    -ffreestanding
    -nostdlib
    -nostdinc
    -fno-builtin
    -fno-stack-protector
    -fno-pic
    -fno-pie
    -fno-asynchronous-unwind-tables
    ${MICROKERNEL_KERNEL_ARCH_CFLAGS}
    -Wall
    -Wextra
    -Werror
    "SHELL:-isystem ${SYSROOT_DIR}/usr/include"
    "SHELL:-isystem ${CLANG_RESOURCE_DIR}/include"
)

set(KERNEL_COMMON_INCLUDES
    ${CMAKE_SOURCE_DIR}/kernel
    ${CMAKE_SOURCE_DIR}/kernel/include
    ${CMAKE_SOURCE_DIR}/kernel/arch/${MICROKERNEL_ARCH}
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/arch/${MICROKERNEL_ARCH}
    ${CMAKE_SOURCE_DIR}/libc/include
    ${CMAKE_SOURCE_DIR}/libc/arch/${MICROKERNEL_ARCH}/include
)

set(KERNEL_COMMON_LINK_OPTIONS
    -static
    --no-pie
    -T ${MICROKERNEL_KERNEL_LINKER_SCRIPT}
    --build-id=none
    -z max-page-size=0x1000
)
