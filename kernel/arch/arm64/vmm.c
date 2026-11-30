/**
 * @file     vmm.c
 * @brief    arm64 kernel heap page mapping for the identity-map stage
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_MEM_0007 */

#include <kernel/kheap.h>
#include <kernel/pmm.h>
#include <kernel/vmm.h>
#include <stdint.h>

int vmm_map_heap_page(uint64_t vaddr) {
    /* The identity-map stage backs every kernel heap page with the physical
     * frame at the same address. Claim that frame in the PMM so no other
     * consumer can alias the heap page. The full VMSAv8-64 VMM brings the
     * higher-half heap window and replaces this mapping path. */
    if ((vaddr & 0xFFFULL) != 0 || vaddr < KERNEL_HEAP_BASE ||
        vaddr >= KERNEL_HEAP_BASE + KERNEL_HEAP_MAX_SIZE) {
        return -1;
    }
    pmm_reserve(vaddr, 4096);
    return 0;
}
