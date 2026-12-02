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
#include "arch_console.h"

ARCH_CONSOLE_EARLY_FN const console_backend_t *console_backend(void) {
    return &MICROKERNEL_CONSOLE_BACKEND;
}

ARCH_CONSOLE_EARLY_FN void console_backend_init(void) {
    MICROKERNEL_CONSOLE_BACKEND.init();
}

/* The portable console HAL entry points. printk, coverage, and SYS_DEBUG_LOG
 * write through these functions (printk.c, cov.c, syscall.c). */
ARCH_CONSOLE_EARLY_FN void arch_console_putc(char c) {
    MICROKERNEL_CONSOLE_BACKEND.putc(c);
}

ARCH_CONSOLE_EARLY_FN void arch_console_write(const char *s, size_t n) {
    MICROKERNEL_CONSOLE_BACKEND.write(s, n);
}

ARCH_CONSOLE_EARLY_FN void arch_console_write_raw(const char *s, size_t n) {
    MICROKERNEL_CONSOLE_BACKEND.write_raw(s, n);
}
