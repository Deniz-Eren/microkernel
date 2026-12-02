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

static inline void *arch_tls_self_ptr(void) {
    void *self;
    __asm__ volatile("mrs %0, tpidr_el0" : "=r"(self));
    return self;
}

static inline void arch_cpu_relax(void) {
    __asm__ volatile("yield" : : : "memory");
}
