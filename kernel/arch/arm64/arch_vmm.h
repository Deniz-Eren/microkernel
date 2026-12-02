/**
 * @file     arch_vmm.h
 * @brief    arm64 virtual memory layout and HHDM address helpers
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_MEM_0001 */

#include <stdint.h>

/* arm64 higher-half layout: the kernel executes at KERNEL_VIRT_BASE through
 * TTBR1_EL1, the HHDM exposes all RAM, and user space lives in TTBR0_EL1 below
 * 0x0000FFFFFFFFFFFF (T0SZ = T1SZ = 16, 4 KiB granules). */
#define HHDM_OFFSET 0xFFFF800000000000ULL
#define KERNEL_VIRT_BASE 0xFFFFFFFF80000000ULL
#define KERNEL_PHYS_BASE 0x00080000ULL
#define KERNEL_HEAP_BASE 0xFFFFC00000000000ULL
#define USER_VA_MAX 0x00007FFFFFFFE000ULL

static inline void *phys_to_virt(uint64_t p) {
    return (void *)(uintptr_t)(p + HHDM_OFFSET);
}

static inline uint64_t virt_to_phys(const void *v) {
    return (uint64_t)(uintptr_t)v - HHDM_OFFSET;
}

static inline uint64_t kern_virt_to_phys(uint64_t vaddr) {
    return vaddr - KERNEL_VIRT_BASE + KERNEL_PHYS_BASE;
}
