/**
 * @file     smp.c
 * @brief    arm64 per-CPU state access hooks addressed through TPIDR_EL1
 *
 * @details  TPIDR_EL1 holds the BSP cpu_local address, so arch_get_cpu_local()
 * and the vectors.S ERET path read the per-CPU state without a segment
 * register. The portable kernel/core/smp.c owns the CPU registry. Secondary
 * Cortex-A72 cores stay parked in boot.S until the SMP port releases them
 * with GIC-400 SGI IPIs.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_PROC_0008 COMP_PROC_0012 */

#include <stdint.h>
#include <kernel/panic.h>
#include <kernel/smp.h>

void arch_set_cpu_local(cpu_local_t *cpu) {
    __asm__ volatile("msr tpidr_el1, %0" : : "r"(cpu) : "memory");
}

cpu_local_t *arch_get_cpu_local(void) {
    uint64_t cpu;
    __asm__ volatile("mrs %0, tpidr_el1" : "=r"(cpu));
    return (cpu_local_t *)cpu;
}

uint32_t arch_cpu_index(void) {
    cpu_local_t *cpu = arch_get_cpu_local();
    return cpu ? cpu->cpu_index : 0u;
}

uint32_t arch_cpu_hw_id(void) {
    /* Aff0 alone identifies the Cortex-A72 cores this port starts. */
    uint64_t mpidr;
    __asm__ volatile("mrs %0, mpidr_el1" : "=r"(mpidr));
    return (uint32_t)(mpidr & 0xFFULL);
}

void arch_ap_cpu_init(uint32_t cpu_index, cpu_local_t *cpu) {
    (void)cpu_index;
    (void)cpu;
    panic("arm64: secondary cores start with the SMP task");
}

uint32_t arch_smp_boot_aps(void (*ap_entry)(uint32_t cpu_index)) {
    (void)ap_entry;
    return 0u; /* single-CPU bring-up: no secondary core is released */
}

void arch_smp_send_resched_ipi(uint32_t cpu_index) {
    (void)cpu_index; /* no peer CPU exists in the bring-up build */
}

void arch_smp_send_tlb_shootdown_ipi(void) {
    /* no peer CPU exists in the bring-up build */
}
