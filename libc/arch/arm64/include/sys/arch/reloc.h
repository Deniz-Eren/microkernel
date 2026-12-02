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

static inline void arch_icache_sync_range(const void *addr, size_t len) {
    (void)addr;
    (void)len;
    __asm__ volatile("dsb ish\nisb" : : : "memory");
}
