/**
 * @file     arch.c
 * @brief    arm64 (BCM2711) kernel hardware abstraction layer
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0007 COMP_BOOT_0008 COMP_BOOT_0009 */

#include <stddef.h>
#include <stdint.h>
#include <kernel/arch.h>
#include <kernel/console.h>
#include <kernel/printk.h>
#include "arm64.h"

void arch_early_init(void) {
    console_backend_init();
}

void arch_cpu_init(void) {
    /* Install the EL1 exception vector table and enable the identity MMU. */
    __asm__ volatile("msr vbar_el1, %0"
                     :
                     : "r"((uint64_t)arm64_vectors)
                     : "memory");
    __asm__ volatile("isb" ::: "memory");
    arm64_mmu_init();
}

void arm64_fatal(const void *frame, uint64_t esr, uint64_t elr, uint64_t far,
                 uint64_t isp) {
    (void)frame;
    printk("!!! kernel exception ESR=%llx ELR=%llx FAR=%llx SP=%llx\n",
           (unsigned long long)esr, (unsigned long long)elr,
           (unsigned long long)far, (unsigned long long)isp);
    arch_cpu_halt();
}

void arm64_irq_handler(const void *frame) {
    (void)frame;
    uint32_t intid = arm64_gic_ack();
    if (intid == ARM64_GIC_PPI_CNTP) {
        arm64_timer_tick();
        arm64_gic_eoi(intid);
        return;
    }
    if (intid != ARM64_GIC_SPURIOUS_ID) {
        /* No other interrupt source is enabled in this build. Park the line
         * so an unexpected source cannot storm the CPU. */
        arm64_gic_disable_irq(intid);
        arm64_gic_eoi(intid);
    }
}

void arch_timer_init(void) {
    arm64_timer_init();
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
