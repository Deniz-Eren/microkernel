/**
 * @file     reloc.h
 * @brief    arm64 ELF64 machine and dynamic relocation constants
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_LIBC_0001 */

#include <stddef.h>

#define ARCH_ELF_MACHINE 183u
#define ARCH_R_NONE 0u
#define ARCH_R_ABS64 257u
#define ARCH_R_GLOB_DAT 1025u
#define ARCH_R_JUMP_SLOT 1026u
#define ARCH_R_RELATIVE 1027u

/* Instruction cache maintenance over [addr, addr + len) per the Arm ARM
 * (CTR_EL0 DminLine bits [19:16] and IminLine bits [3:0]; each field encodes
 * the log2 of the cache line size in words, so the line size is 4 << field).
 * The sequence cleans the data cache by virtual address, barriers, invalidates
 * the instruction cache by virtual address, and barriers again so the next
 * instruction fetch observes the written bytes. */
static inline void arch_icache_sync_range(const void *addr, size_t len) {
    if (len == 0u) {
        return;
    }
    uintptr_t start = (uintptr_t)addr;
    uintptr_t end = start + len;
    uint64_t ctr;
    __asm__ volatile("mrs %0, ctr_el0" : "=r"(ctr));
    uintptr_t dline = (uintptr_t)4 << ((ctr >> 16) & 0xFu);
    uintptr_t iline = (uintptr_t)4 << (ctr & 0xFu);
    for (uintptr_t a = start & ~(dline - 1u); a < end; a += dline) {
        __asm__ volatile("dc cvau, %0" : : "r"(a) : "memory");
    }
    __asm__ volatile("dsb ish" : : : "memory");
    for (uintptr_t a = start & ~(iline - 1u); a < end; a += iline) {
        __asm__ volatile("ic ivau, %0" : : "r"(a) : "memory");
    }
    __asm__ volatile("dsb ish" : : : "memory");
    __asm__ volatile("isb" : : : "memory");
}
