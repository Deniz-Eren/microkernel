/**
 * @file     arch_console.h
 * @brief    x86-64 baseline-safe early console function attribute
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_BOOT_0002 */

/* The x86-64 early console runs before the x86-64-v3 CPUID baseline gate, so
 * the dispatch functions must stay baseline-safe on x86-64. */
#define ARCH_CONSOLE_EARLY_FN                                                  \
    __attribute__((target("arch=x86-64,no-mmx,no-sse,no-sse2,no-avx,"          \
                          "no-avx2,no-fma,no-f16c,no-bmi,no-bmi2,no-lzcnt,"    \
                          "no-popcnt,no-movbe")))
