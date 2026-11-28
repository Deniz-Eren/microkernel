/**
 * @file     arch.c
 * @brief    arm64 (BCM2711) kernel hardware abstraction layer
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0007 */

#include <stddef.h>
#include <stdint.h>
#include <kernel/arch.h>
#include <kernel/console.h>

void arch_early_init(void) {
    console_backend_init();
}

uint64_t arch_irq_save_disable(void) {
    uint64_t daif;
    __asm__ volatile("mrs %0, daif\n\t"
                     "msr daifset, #0xF"
                     : "=r"(daif)
                     :
                     : "memory");
    return daif;
}

void arch_irq_restore(uint64_t flags) {
    __asm__ volatile("msr daif, %0" : : "r"(flags) : "memory");
}

void arch_cpu_halt(void) {
    for (;;) {
        __asm__ volatile("wfi");
    }
}
