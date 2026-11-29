/**
 * @file     console.c
 * @brief    Console backend dispatch to the compile-time selected backend
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0006 */

#include <stddef.h>
#include <kernel/console.h>

/* The x86-64 early console runs before the x86-64-v3 CPUID baseline gate, so
 * the dispatch functions must stay baseline-safe on that architecture. */
#if defined(__x86_64__)
#define CONSOLE_EARLY_FN                                                       \
    __attribute__((target("arch=x86-64,no-mmx,no-sse,no-sse2,no-avx,"          \
                          "no-avx2,no-fma,no-f16c,no-bmi,no-bmi2,no-lzcnt,"    \
                          "no-popcnt,no-movbe")))
#else
#define CONSOLE_EARLY_FN
#endif

CONSOLE_EARLY_FN const console_backend_t *console_backend(void) {
    return &MICROKERNEL_CONSOLE_BACKEND;
}

CONSOLE_EARLY_FN void console_backend_init(void) {
    MICROKERNEL_CONSOLE_BACKEND.init();
}

/* The portable console HAL entry points. printk, coverage, and SYS_DEBUG_LOG
 * write through these functions (printk.c, cov.c, syscall.c). */
CONSOLE_EARLY_FN void arch_console_putc(char c) {
    MICROKERNEL_CONSOLE_BACKEND.putc(c);
}

CONSOLE_EARLY_FN void arch_console_write(const char *s, size_t n) {
    MICROKERNEL_CONSOLE_BACKEND.write(s, n);
}

CONSOLE_EARLY_FN void arch_console_write_raw(const char *s, size_t n) {
    MICROKERNEL_CONSOLE_BACKEND.write_raw(s, n);
}
