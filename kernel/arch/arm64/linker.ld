/* Microkernel arm64 (BCM2711) kernel linker script.
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 * arm64 higher-half kernel layout (BCM2711, 4 KiB granules).
 *
 * The boot region (.text.boot, .boot.bss) is identity-mapped at KERNEL_LMA so
 * the trampoline can run with the MMU off and switch it on. The kernel image
 * is linked at KERNEL_VMA (TTBR1_EL1 higher half); its physical addresses are
 * LMA addresses exposed through __*_phys aliases. Text, rodata, data, and BSS
 * are page-aligned so W^X permissions never mix within one 4 KiB page.
 *
 * need:: COMP_BOOT_0008
 */

OUTPUT_ARCH(aarch64)
ENTRY(_start)

KERNEL_LMA    = 0x00080000;
KERNEL_VMA    = 0xFFFFFFFF80000000;
KERNEL_OFFSET = KERNEL_VMA - KERNEL_LMA;

SECTIONS
{
    . = KERNEL_LMA;
    __kernel_phys_start = .;

    /* Identity-mapped boot trampoline and its page tables. */
    .text.boot : {
        KEEP(*(.text.boot))
    }

    . = ALIGN(4096);
    .boot.bss (NOLOAD) : {
        *(.boot.bss)
    }

    . = ALIGN(4096);
    __boot_phys_end = .;

    /* Higher-half kernel image. */
    . = . + KERNEL_OFFSET;
    __kernel_virt_start = .;

    . = ALIGN(2048);
    .text : AT(ADDR(.text) - KERNEL_OFFSET) {
        __text_start = .;
        KEEP(*(.vectors))
        *(.text .text.*)
        __text_end = .;
    }

    . = ALIGN(4096);
    .rodata : AT(ADDR(.rodata) - KERNEL_OFFSET) {
        __rodata_start = .;
        *(.rodata .rodata.*)
        . = ALIGN(8);
        PROVIDE_HIDDEN(__start___sancov_guards = .);
        *(sancov_guards)
        PROVIDE_HIDDEN(__stop___sancov_guards = .);
        __rodata_end = .;
    }

    . = ALIGN(4096);
    .data : AT(ADDR(.data) - KERNEL_OFFSET) {
        __data_start = .;
        *(.data .data.*)
    }

    /* LLVM source-based coverage sections (empty unless MICROKERNEL_COVERAGE).
     * The x86-64 script uses the same separate KEEP() output sections so
     * llvm-cov matches the kernel profile to the kernel.elf coverage mapping
     * records. __data_end closes after the profile sections so the W^X remap
     * keeps the writable counters inside the RW data range. */
    . = ALIGN(8);
    __llvm_prf_data : AT(ADDR(__llvm_prf_data) - KERNEL_OFFSET) {
        __start___llvm_prf_data = .;
        KEEP(*(__llvm_prf_data))
        __stop___llvm_prf_data = .;
    }

    . = ALIGN(8);
    __llvm_prf_cnts : AT(ADDR(__llvm_prf_cnts) - KERNEL_OFFSET) {
        __start___llvm_prf_cnts = .;
        KEEP(*(__llvm_prf_cnts))
        __stop___llvm_prf_cnts = .;
    }

    . = ALIGN(8);
    __llvm_prf_names : AT(ADDR(__llvm_prf_names) - KERNEL_OFFSET) {
        __start___llvm_prf_names = .;
        KEEP(*(__llvm_prf_names))
        __stop___llvm_prf_names = .;
        __data_end = .;
    }

    . = ALIGN(4096);
    .bss (NOLOAD) : AT(ADDR(.bss) - KERNEL_OFFSET) {
        __bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(16);
        __bss_end = .;
        /* Boot stack: the pre-MMU trampoline uses its physical alias. */
        . = ALIGN(16);
        __kboot_stack = .;
        . += 0x10000;
        . = ALIGN(16);
        __kboot_stack_top = .;
    }

    . = ALIGN(4096);
    __kernel_virt_end = .;
    __kernel_phys_end = __kernel_virt_end - KERNEL_OFFSET;
    __bss_phys_start = __bss_start - KERNEL_OFFSET;
    __bss_phys_end = __bss_end - KERNEL_OFFSET;

    /DISCARD/ : {
        *(.eh_frame)
        *(.note.GNU-stack)
    }
}
