##
# @file     arm64.cmake
# @brief    Platform build settings for the arm64 (BCM2711) architecture target
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

set(MICROKERNEL_TARGET_TRIPLE "aarch64-unknown-none-elf")
set(MICROKERNEL_USERLAND_SUPPORTED OFF)

set(MICROKERNEL_USER_ARCH_CFLAGS
    -march=armv8-a
    -DMICROKERNEL_ARCH="arm64"
)

set(MICROKERNEL_KERNEL_ARCH_CFLAGS
    -march=armv8-a
    -mgeneral-regs-only
    -DMICROKERNEL_ARCH="arm64"
    -DMICROKERNEL_CONSOLE_BACKEND=console_backend_pl011
    -DARCH_ELF_MACHINE=183
)

set(MICROKERNEL_CRT0_SRC
    ""
)

set(MICROKERNEL_LDSO_START_SRC
    ""
)

set(MICROKERNEL_LIBC_ASM_SRCS
    ""
)

set(MICROKERNEL_USER_LINKER_SCRIPT
    ""
)

set(MICROKERNEL_USER_DYN_LINKER_SCRIPT
    ""
)

set(MICROKERNEL_KERNEL_LINKER_SCRIPT
    ${CMAKE_SOURCE_DIR}/kernel/arch/arm64/linker.ld
)

# The arm64 build compiles the Ring 0 kernel only. The portable core modules
# join the arm64 kernel as the architecture port grows; libc, Ring 3 servers,
# and the QEMU test suite stay x86-64 targets until the Ring 3 arm64 port
# operates. The DTB parser in kernel/arch/arm64/dtb.c supplies the boot memory
# map that kernel/core/pmm.c consumes through the boot memory HAL, and the
# signal, SHM, VMMap, IRQ event, and coverage hooks stay as -ENOSYS stubs in
# kernel/arch/arm64/bringup.c until their port tasks.
set(MICROKERNEL_KERNEL_CORE_SRCS
    ${CMAKE_SOURCE_DIR}/kernel/core/channel.c
    ${CMAKE_SOURCE_DIR}/kernel/core/ipc.c
    ${CMAKE_SOURCE_DIR}/kernel/core/kheap.c
    ${CMAKE_SOURCE_DIR}/kernel/core/pmm.c
    ${CMAKE_SOURCE_DIR}/kernel/core/sched.c
    ${CMAKE_SOURCE_DIR}/kernel/core/time.c
    ${CMAKE_SOURCE_DIR}/kernel/core/entropy.c
    ${CMAKE_SOURCE_DIR}/kernel/core/ustar.c
    ${CMAKE_SOURCE_DIR}/kernel/core/elf.c
    ${CMAKE_SOURCE_DIR}/kernel/core/syscall.c
    ${CMAKE_SOURCE_DIR}/kernel/core/proc.c
)

set(MICROKERNEL_KERNEL_ASM_SRCS
    ${CMAKE_SOURCE_DIR}/kernel/arch/arm64/boot.S
    ${CMAKE_SOURCE_DIR}/kernel/arch/arm64/vectors.S
    ${CMAKE_SOURCE_DIR}/kernel/arch/arm64/switch.S
    ${CMAKE_SOURCE_DIR}/kernel/arch/arm64/selftest.S
)
