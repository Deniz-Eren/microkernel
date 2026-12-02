/**
 * @file     arch_vmm.h
 * @brief    x86-64 virtual memory layout, HHDM helpers, and cache flags
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_MEM_0001 */

#include <stdint.h>

/* Higher-half direct map: virt = phys + HHDM_OFFSET (valid for all RAM). */
#define HHDM_OFFSET 0xFFFF800000000000ULL

/* Raw x86-64 cache-policy PTE bits used by x86-64 MMIO mappings. */
#define VMM_PWT (1ULL << 3)
#define VMM_PCD (1ULL << 4)

#define KERNEL_VIRT_BASE 0xFFFFFFFF80000000ULL
#define KERNEL_PHYS_BASE 0x00100000ULL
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
