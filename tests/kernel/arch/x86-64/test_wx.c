/**
 * @file     test_wx.c
 * @brief    Ring 0 x86-64 CR3 kernel image, kheap, and HHDM W^X PTE checks
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: VER_MEM_0001 */

#include <stdint.h>
#include "kernel_test.h"
#include <kernel/arch.h>
#include <kernel/kheap.h>
#include <kernel/printk.h>
#include <kernel/vmm.h>

/* Walk CR3 kernel page tables after vmm_init() and kheap_init() to assert
 * higher-half execution and W^X permissions across .text, .rodata, .data,
 * kheap, and HHDM. */
void arch_wx_self_test(void) {
    extern char __text_start[];
    extern char __rodata_start[];
    extern char __data_start[];
    uint64_t root = vmm_kernel_pml4();
    uint64_t text = vmm_get_pte_to(root, (uint64_t)(uintptr_t)__text_start);
    uint64_t rodata = vmm_get_pte_to(root, (uint64_t)(uintptr_t)__rodata_start);
    uint64_t data = vmm_get_pte_to(root, (uint64_t)(uintptr_t)__data_start);
    uint64_t hhdm =
        vmm_get_pte_to(root, (uint64_t)(uintptr_t)phys_to_virt(0x200000ULL));

    int ok = (uint64_t)(uintptr_t)&arch_wx_self_test >= KERNEL_VIRT_BASE;
    ok = ok && (text & VMM_PRESENT) != 0 && (text & VMM_WRITE) == 0 &&
         (text & VMM_NX) == 0 && (text & VMM_USER) == 0;
    ok = ok && (rodata & VMM_PRESENT) != 0 && (rodata & VMM_WRITE) == 0 &&
         (rodata & VMM_NX) != 0 && (rodata & VMM_USER) == 0;
    ok = ok && (data & VMM_PRESENT) != 0 && (data & VMM_WRITE) != 0 &&
         (data & VMM_NX) != 0 && (data & VMM_USER) == 0;
    ok = ok && (hhdm & VMM_PRESENT) != 0 && (hhdm & VMM_WRITE) != 0 &&
         (hhdm & VMM_NX) != 0 && (hhdm & VMM_USER) == 0;

    void *probe = kmalloc(64);
    if (probe != NULL) {
        uint64_t heap = vmm_get_pte_to(root, (uint64_t)(uintptr_t)probe);
        ok = ok && (heap & VMM_PRESENT) != 0 && (heap & VMM_WRITE) != 0 &&
             (heap & VMM_NX) != 0 && (heap & VMM_USER) == 0;
        kfree(probe);
    } else {
        ok = 0;
    }

    if (!ok) {
        printk("!!! kernel exception x86-64 W^X self test failed\n");
        arch_cpu_halt();
    }
    printk("[OK] x86-64 W^X kernel page tables verified\n");
}
