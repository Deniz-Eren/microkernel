/**
 * @file     cpu.h
 * @brief    arm64 user-space TLS pointer read and CPU relax primitives
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_BOOT_0002 */

#include <stdint.h>

#define ARCH_UTSNAME_MACHINE "aarch64"
#define ARCH_ELF_MACHINE_NAME "aarch64"

static inline void *arch_tls_self_ptr(void) {
    /* TPIDR_EL0 addresses the TLS block: the self pointer lives at offset 0
     * (%fs:0 convention). Raw ThreadSpawn threads keep TPIDR_EL0 at the zeroed
     * bottom of their user stack, so the load yields NULL until libc installs
     * the real TLS block. */
    void *const *base;
    __asm__ volatile("mrs %0, tpidr_el0" : "=r"(base));
    return base ? *base : (void *)0;
}

static inline void arch_cpu_relax(void) {
    __asm__ volatile("yield" : : : "memory");
}
