/**
 * @file     test_wx.c
 * @brief    Ring 0 arm64 TTBR1_EL1 and kheap W^X PTE invariant checks
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: VER_MEM_0005 */

#include <stdint.h>
#include "arm64.h"
#include "kernel_test.h"
#include <kernel/arch.h>
#include <kernel/kheap.h>
#include <kernel/printk.h>
#include <kernel/vmm.h>

/* Verify higher-half execution and W^X VMSAv8-64 PTE permissions across .text,
 * .rodata, .data, kheap, HHDM, and the BCM2711 device window. */
void arch_wx_self_test(void) {
    extern char __text_start[];
    extern char __rodata_start[];
    extern char __data_start[];
    uint64_t root = vmm_kernel_pml4();
    uint64_t text = vmm_get_pte_to(root, (uint64_t)(uintptr_t)__text_start);
    uint64_t rodata = vmm_get_pte_to(root, (uint64_t)(uintptr_t)__rodata_start);
    uint64_t data = vmm_get_pte_to(root, (uint64_t)(uintptr_t)__data_start);
    /* The HHDM uses 2 MiB block descriptors: RW, PXN, UXN. */
    uint64_t hhdm =
        vmm_get_pte_to(root, (uint64_t)(uintptr_t)phys_to_virt(0x100000ULL));
    /* The shared device window lives in the TTBR0_EL1 boot root. */
    uint64_t dev = vmm_get_pte_to(vmm_get_cr3(), 0xFE201000ULL);

    int ok = (uint64_t)(uintptr_t)&arch_wx_self_test >= KERNEL_VIRT_BASE;
    ok = ok && (text & ARM64_DESC_VALID) != 0 &&
         (text & ARM64_DESC_AP_MASK) == ARM64_DESC_AP_RO_EL1 &&
         (text & ARM64_DESC_PXN) == 0 && (text & ARM64_DESC_UXN) != 0;
    ok = ok && (rodata & ARM64_DESC_VALID) != 0 &&
         (rodata & ARM64_DESC_AP_MASK) == ARM64_DESC_AP_RO_EL1 &&
         (rodata & ARM64_DESC_PXN) != 0 && (rodata & ARM64_DESC_UXN) != 0;
    ok = ok && (data & ARM64_DESC_VALID) != 0 &&
         (data & ARM64_DESC_AP_MASK) == ARM64_DESC_AP_RW_EL1 &&
         (data & ARM64_DESC_PXN) != 0 && (data & ARM64_DESC_UXN) != 0;
    ok = ok && (hhdm & ARM64_DESC_VALID) != 0 &&
         (hhdm & ARM64_DESC_TABLE) == 0 &&
         (hhdm & ARM64_DESC_AP_MASK) == ARM64_DESC_AP_RW_EL1 &&
         (hhdm & ARM64_DESC_PXN) != 0 && (hhdm & ARM64_DESC_UXN) != 0;
    ok =
        ok && (dev & ARM64_DESC_VALID) != 0 && (dev & ARM64_DESC_TABLE) == 0 &&
        ((dev >> ARM64_DESC_ATTR_IDX_SHIFT) & 0x7u) == ARM64_MAIR_ATTR_DEVICE &&
        (dev & ARM64_DESC_PXN) != 0 && (dev & ARM64_DESC_UXN) != 0;

    /* Kernel heap pages must be RW EL1 and non-executable (PXN + UXN). */
    void *probe = kmalloc(64);
    if (probe != NULL) {
        uint64_t heap = vmm_get_pte_to(root, (uint64_t)(uintptr_t)probe);
        ok = ok && (heap & ARM64_DESC_VALID) != 0 &&
             (heap & ARM64_DESC_AP_MASK) == ARM64_DESC_AP_RW_EL1 &&
             (heap & ARM64_DESC_PXN) != 0 && (heap & ARM64_DESC_UXN) != 0;
        kfree(probe);
    } else {
        ok = 0;
    }

    if (!ok) {
        printk("!!! kernel exception arm64 W^X self test failed\n");
        arch_cpu_halt();
    }
    printk("[OK] arm64 higher-half kernel image verified\n");
    printk("[OK] arm64 W^X VMSAv8-64 maps verified\n");
}
