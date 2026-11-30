/* Microkernel arm64 (BCM2711) kernel linker script.
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 * need:: COMP_BOOT_0007
 */

OUTPUT_ARCH(aarch64)
ENTRY(_start)

/* QEMU -M raspi4b loads the AArch64 kernel image at 0x80000 (kernel8.img
 * convention) and starts the cores there. The kernel runs identity-mapped
 * from the first instruction through the MMU bring-up. */
KERNEL_LOAD = 0x80000;
STACK_SIZE = 0x10000; /* 64 KiB boot stack */

/* The kernel runs identity-mapped, so the physical image bounds equal the
 * link addresses. The PMM reserves this region through these symbols. */
__kernel_phys_start = KERNEL_LOAD;

SECTIONS
{
    . = KERNEL_LOAD;

    .text : {
        KEEP(*(.text.boot))
        . = ALIGN(2048);
        KEEP(*(.vectors))
        *(.text .text.*)
    }

    .rodata : ALIGN(4096) {
        *(.rodata .rodata.*)
    }

    .data : ALIGN(4096) {
        *(.data .data.*)
    }

    /* LLVM source-based coverage sections (empty unless MICROKERNEL_COVERAGE).
     */
    . = ALIGN(8);
    __llvm_prf_data : {
        __start___llvm_prf_data = .;
        KEEP(*(__llvm_prf_data))
        __stop___llvm_prf_data = .;
    }

    . = ALIGN(8);
    __llvm_prf_cnts : {
        __start___llvm_prf_cnts = .;
        KEEP(*(__llvm_prf_cnts))
        __stop___llvm_prf_cnts = .;
    }

    . = ALIGN(8);
    __llvm_prf_names : {
        __start___llvm_prf_names = .;
        KEEP(*(__llvm_prf_names))
        __stop___llvm_prf_names = .;
    }

    . = ALIGN(4096);
    __bss_start = .;
    .bss (NOLOAD) : {
        *(.bss .bss.*)
        *(COMMON)
    }
    . = ALIGN(4096);
    __bss_end = .;

    . = ALIGN(16);
    . += STACK_SIZE;
    __stack_top = .;

    __kernel_end = .;
    __kernel_phys_end = __kernel_end;

    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}
