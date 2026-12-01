/**
 * @file     arch.c
 * @brief    arm64 (BCM2711) kernel hardware abstraction layer
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0007 COMP_BOOT_0008 COMP_BOOT_0009 COMP_MEM_0006 */

#include <stddef.h>
#include <stdint.h>
#include <kernel/arch.h>
#include <kernel/console.h>
#include <kernel/printk.h>
#include <kernel/vmm.h>
#include "arm64.h"

/* ESR_EL1 exception classes and data-abort ISS fields (ARM_ARM D19.2.39). */
#define ESR_EC_DABT_LOW 0x24u
#define ESR_EC_DABT_CUR 0x25u
#define ESR_ISS_WNR (1u << 6)   /* write not read */
#define ESR_ISS_DFSC_MASK 0x3Fu /* data fault status code */

void arch_early_init(void) {
    console_backend_init();
}

void arch_cpu_init(void) {
    /* Install the EL1 exception vector table and enforce the W^X kernel
     * image mapping in the TTBR1_EL1 higher half. */
    __asm__ volatile("msr vbar_el1, %0"
                     :
                     : "r"((uint64_t)arm64_vectors)
                     : "memory");
    __asm__ volatile("isb" ::: "memory");
    vmm_init();
}

int arm64_sync_handler(const void *frame) {
    uint64_t esr;
    uint64_t far;
    uint64_t elr;
    __asm__ volatile("mrs %0, esr_el1" : "=r"(esr));
    __asm__ volatile("mrs %0, far_el1" : "=r"(far));
    __asm__ volatile("mrs %0, elr_el1" : "=r"(elr));

    uint32_t ec = (uint32_t)(esr >> 26) & 0x3Fu;
    if (ec != ESR_EC_DABT_LOW && ec != ESR_EC_DABT_CUR) {
        arm64_fatal(frame, esr, elr, far, (uint64_t)(uintptr_t)frame);
    }

    uint64_t iss = esr & 0x1FFFFFFULL;
    uint32_t dfsc = (uint32_t)(iss & ESR_ISS_DFSC_MASK);
    /* Permission faults (DFSC 0xC..0xF) on a user write are the only
     * recoverable case: copy-on-write resolution. */
    if ((iss & ESR_ISS_WNR) == 0 || dfsc < 0xC || dfsc > 0xF) {
        arm64_fatal(frame, esr, elr, far, (uint64_t)(uintptr_t)frame);
    }
    if ((far >> 48) != 0) {
        /* Kernel-space faults are never copy-on-write. */
        arm64_fatal(frame, esr, elr, far, (uint64_t)(uintptr_t)frame);
    }
    if (vmm_resolve_cow_to(vmm_get_cr3(), far) == 0) {
        return 0; /* retry the faulting store */
    }
    arm64_fatal(frame, esr, elr, far, (uint64_t)(uintptr_t)frame);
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
