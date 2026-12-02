/**
 * @file     reloc.h
 * @brief    x86-64 ELF64 machine and dynamic relocation constants
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_LIBC_0001 */

#include <stddef.h>

#define ARCH_ELF_MACHINE 62u
#define ARCH_R_NONE 0u
#define ARCH_R_ABS64 1u
#define ARCH_R_GLOB_DAT 6u
#define ARCH_R_JUMP_SLOT 7u
#define ARCH_R_RELATIVE 8u

static inline void arch_icache_sync_range(const void *addr, size_t len) {
    (void)addr;
    (void)len;
}
