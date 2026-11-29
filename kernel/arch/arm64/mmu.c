/**
 * @file     mmu.c
 * @brief    arm64 (BCM2711) identity page tables for the kernel-only build
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_MEM_0006 */

#include <stdint.h>
#include <kernel/printk.h>
#include "arm64.h"

/* 4 KiB granule, T0SZ=16: the walk starts at level 0 and 2 MiB blocks at level
 * 2 map the kernel image. The kernel identity maps its own image region as
 * normal write-back memory and the BCM2711 device window as Device-nGnRE
 * memory. */
#define ARM64_TCR_T0SZ 16ULL
#define ARM64_TCR_IRGN0_WBWA (1ULL << 8)
#define ARM64_TCR_ORGN0_WBWA (1ULL << 10)
#define ARM64_TCR_SH0_INNER (3ULL << 12)
#define ARM64_TCR_T1SZ (16ULL << 16)
#define ARM64_TCR_EPD1                                                         \
    (1ULL << 23) /* Disable TTBR1 walks during identity boot */
#define ARM64_TCR_IRGN1_WBWA (1ULL << 24)
#define ARM64_TCR_ORGN1_WBWA (1ULL << 26)
#define ARM64_TCR_SH1_INNER (3ULL << 28)
#define ARM64_TCR_TG1_4K (2ULL << 30)
#define ARM64_TCR_IPS_40BIT (2ULL << 32) /* 1 TiB physical address space */

#define ARM64_ATTR_NORMAL 0ULL /* MAIR attribute index 0: WB-RWA */
#define ARM64_ATTR_DEVICE 1ULL /* MAIR attribute index 1: Device-nGnRE */
#define ARM64_SH_INNER 3ULL
#define ARM64_SH_OUTER 2ULL
#define ARM64_DESC_PXN (1ULL << 53)
#define ARM64_DESC_UXN (1ULL << 54)

static uint64_t arm64_l0_table[512] __attribute__((aligned(4096)));
static uint64_t arm64_l1_table[512] __attribute__((aligned(4096)));
static uint64_t arm64_l2_low[512] __attribute__((aligned(4096)));
static uint64_t arm64_l2_dev[512] __attribute__((aligned(4096)));

static uint64_t arm64_table_desc(const uint64_t *table) {
    return (uint64_t)(uintptr_t)table | 0x3ULL;
}

static uint64_t arm64_block_desc(uint64_t base, uint64_t attr, uint64_t sh,
                                 uint64_t upper_attrs) {
    return (base & 0x0000FFFFFFE00000ULL) | upper_attrs | (attr << 2) |
           (sh << 8) | (1ULL << 10) | 0x1ULL;
}

void arm64_mmu_init(void) {
    for (size_t i = 0; i < 512; i++) {
        arm64_l0_table[i] = 0;
        arm64_l1_table[i] = 0;
        arm64_l2_low[i] = 0;
        arm64_l2_dev[i] = 0;
    }

    /* Low 1 GiB (kernel image, stack, BSS, DTB): normal write-back, UXN. */
    for (size_t i = 0; i < 512; i++) {
        arm64_l2_low[i] = arm64_block_desc((uint64_t)i << 21, ARM64_ATTR_NORMAL,
                                           ARM64_SH_INNER, ARM64_DESC_UXN);
    }
    arm64_l1_table[0] = arm64_table_desc(arm64_l2_low);

    /* BCM2711 device window 0xFE000000..0xFFFFFFFF: Device-nGnRE, PXN+UXN. */
    for (size_t i = 0; i < 16; i++) {
        arm64_l2_dev[496 + i] = arm64_block_desc(
            0xFE000000ULL + ((uint64_t)i << 21), ARM64_ATTR_DEVICE,
            ARM64_SH_OUTER, ARM64_DESC_PXN | ARM64_DESC_UXN);
    }
    arm64_l1_table[3] = arm64_table_desc(arm64_l2_dev);
    arm64_l0_table[0] = arm64_table_desc(arm64_l1_table);

    uint64_t ttbr0 = (uint64_t)(uintptr_t)arm64_l0_table;
    uint64_t mair = 0xFFULL | (0x04ULL << 8);
    uint64_t tcr = ARM64_TCR_T0SZ | ARM64_TCR_IRGN0_WBWA |
                   ARM64_TCR_ORGN0_WBWA | ARM64_TCR_SH0_INNER | ARM64_TCR_T1SZ |
                   ARM64_TCR_EPD1 | ARM64_TCR_IRGN1_WBWA |
                   ARM64_TCR_ORGN1_WBWA | ARM64_TCR_SH1_INNER |
                   ARM64_TCR_TG1_4K | ARM64_TCR_IPS_40BIT;

    arm64_mmu_enable(ttbr0, 0ULL, tcr, mair);
    printk("[microkernel] arm64 EL1 MMU and caches enabled\n");
}
