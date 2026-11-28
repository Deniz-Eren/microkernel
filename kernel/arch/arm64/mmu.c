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
#define ARM64_ATTR_NORMAL 0ULL /* MAIR attribute index 0: WB-RWA */
#define ARM64_ATTR_DEVICE 1ULL /* MAIR attribute index 1: Device-nGnRE */
#define ARM64_SH_INNER 3ULL
#define ARM64_SH_OUTER 2ULL

static uint64_t arm64_l0_table[512] __attribute__((aligned(4096)));
static uint64_t arm64_l1_table[512] __attribute__((aligned(4096)));
static uint64_t arm64_l2_low[512] __attribute__((aligned(4096)));
static uint64_t arm64_l2_dev[512] __attribute__((aligned(4096)));

static uint64_t arm64_table_desc(const uint64_t *table) {
    return (uint64_t)(uintptr_t)table | 0x3ULL;
}

static uint64_t arm64_block_desc(uint64_t base, uint64_t attr, uint64_t sh) {
    return (base & 0x0000FFFFFFE00000ULL) | (attr << 2) | (sh << 8) |
           (1ULL << 10) | 0x1ULL;
}

void arm64_mmu_init(void) {
    for (size_t i = 0; i < 512; i++) {
        arm64_l0_table[i] = 0;
        arm64_l1_table[i] = 0;
        arm64_l2_low[i] = 0;
        arm64_l2_dev[i] = 0;
    }

    /* Low 1 GiB (kernel image, stack, BSS, DTB): normal write-back. */
    for (size_t i = 0; i < 512; i++) {
        arm64_l2_low[i] = arm64_block_desc((uint64_t)i << 21, ARM64_ATTR_NORMAL,
                                           ARM64_SH_INNER);
    }
    arm64_l1_table[0] = arm64_table_desc(arm64_l2_low);

    /* BCM2711 device window 0xFE000000..0xFFFFFFFF: Device-nGnRE. */
    for (size_t i = 0; i < 16; i++) {
        arm64_l2_dev[496 + i] =
            arm64_block_desc(0xFE000000ULL + ((uint64_t)i << 21),
                             ARM64_ATTR_DEVICE, ARM64_SH_OUTER);
    }
    arm64_l1_table[3] = arm64_table_desc(arm64_l2_dev);
    arm64_l0_table[0] = arm64_table_desc(arm64_l1_table);

    uint64_t ttbr = (uint64_t)(uintptr_t)arm64_l0_table;
    uint64_t mair = 0xFFULL | (0x04ULL << 8);
    uint64_t tcr = ARM64_TCR_T0SZ | (ARM64_TCR_T0SZ << 16) |
                   (ARM64_SH_INNER << 12) | (ARM64_SH_INNER << 28) |
                   (0x1ULL << 8) | (0x1ULL << 10) | (0x1ULL << 46) |
                   (0x1ULL << 48) | (0x2ULL << 30);

    arm64_mmu_enable(ttbr, ttbr, tcr, mair);
    printk("[microkernel] arm64 EL1 MMU and caches enabled\n");
}
