##
# @file     arm64.cmake
# @brief    Platform build settings for the arm64 (BCM2711) architecture target
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

set(MICROKERNEL_TARGET_TRIPLE "aarch64-unknown-none-elf")
# llvm-readelf -h Machine name for the AAELF64 (EM_AARCH64) ELF ABI check.
set(MICROKERNEL_ELF_MACHINE_NAME "AArch64")
set(MICROKERNEL_USERLAND_SUPPORTED ON)

# The arm64 build compiles the full Ring 3 userland: the static libc.a, crt0.o,
# and the static Ring 3 QEMU test executables, the dynamic loader stage
# (libc.so, ld.so, ldd, and ldconfig), the core Ring 3 servers, the bin/ shell
# and utilities linked dynamically against libc.so, the zlib and OpenSSL shared
# port libraries, and the tzcode and tar dynamic port executables. The virtio
# blkdrv and netserv servers, smptest, and the openssh port stay gated in the
# root CMakeLists.txt until their arm64 port tasks land (ADR_0024).
set(MICROKERNEL_STATIC_LIBC_SUPPORTED ON)
set(MICROKERNEL_DYNLOADER_SUPPORTED ON)
set(MICROKERNEL_USER_LINK_BUILTINS ON)
set(MICROKERNEL_USER_MAX_PAGE_SIZE 4096)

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
    ${CMAKE_SOURCE_DIR}/libc/arch/arm64/crt0.S
)

set(MICROKERNEL_LDSO_START_SRC
    ${CMAKE_SOURCE_DIR}/libc/arch/arm64/ldso_start.S
)

set(MICROKERNEL_LIBC_ASM_SRCS
    ${CMAKE_SOURCE_DIR}/libc/arch/arm64/setjmp.S
)

set(MICROKERNEL_USER_LINKER_SCRIPT
    ${CMAKE_SOURCE_DIR}/libc/arch/arm64/user.ld
)

set(MICROKERNEL_USER_DYN_LINKER_SCRIPT
    ${CMAKE_SOURCE_DIR}/libc/arch/arm64/user-dyn.ld
)

# ld.lld defaults to a 64 KiB AArch64 max-page-size; the kernel maps user
# segments with 4 KiB pages, so every shared-object link pins 4096.
set(MICROKERNEL_USER_SO_LINK_FLAGS
    -zmax-page-size=4096
)

set(MICROKERNEL_KERNEL_LINKER_SCRIPT
    ${CMAKE_SOURCE_DIR}/kernel/arch/arm64/linker.ld
)

# The arm64 kernel compiles the portable core modules the EL0 port needs. The
# DTB parser in kernel/arch/arm64/dtb.c supplies the boot memory map that
# kernel/core/pmm.c consumes through the boot memory HAL. kernel/core/vmm.c
# serves the portable VMMap syscalls for the static Ring 3 libc tests, and
# kernel/core/intr.c dispatches GIC-400 SPIs to Ring 3 IPC pulses. The signal
# and SHM ports join through kernel/core/signal.c and kernel/core/shm.c; the
# coverage hooks stay as -ENOSYS stubs in kernel/arch/arm64/bringup.c until the
# userland build switch ports.
set(MICROKERNEL_KERNEL_CORE_SRCS
    ${CMAKE_SOURCE_DIR}/kernel/core/channel.c
    ${CMAKE_SOURCE_DIR}/kernel/core/ipc.c
    ${CMAKE_SOURCE_DIR}/kernel/core/kheap.c
    ${CMAKE_SOURCE_DIR}/kernel/core/pmm.c
    ${CMAKE_SOURCE_DIR}/kernel/core/sched.c
    ${CMAKE_SOURCE_DIR}/kernel/core/signal.c
    ${CMAKE_SOURCE_DIR}/kernel/core/shm.c
    ${CMAKE_SOURCE_DIR}/kernel/core/time.c
    ${CMAKE_SOURCE_DIR}/kernel/core/entropy.c
    ${CMAKE_SOURCE_DIR}/kernel/core/ustar.c
    ${CMAKE_SOURCE_DIR}/kernel/core/elf.c
    ${CMAKE_SOURCE_DIR}/kernel/core/intr.c
    ${CMAKE_SOURCE_DIR}/kernel/core/syscall.c
    ${CMAKE_SOURCE_DIR}/kernel/core/proc.c
    ${CMAKE_SOURCE_DIR}/kernel/core/vmm.c
)

set(MICROKERNEL_KERNEL_ASM_SRCS
    ${CMAKE_SOURCE_DIR}/kernel/arch/arm64/boot.S
    ${CMAKE_SOURCE_DIR}/kernel/arch/arm64/vectors.S
    ${CMAKE_SOURCE_DIR}/kernel/arch/arm64/switch.S
    ${CMAKE_SOURCE_DIR}/kernel/arch/arm64/selftest.S
)
