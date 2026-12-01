/**
 * @file     smp.c
 * @brief    arm64 single-CPU bring-up registry addressed through TPIDR_EL1
 *
 * @details  The BSP cpu_local block lives in a static array and TPIDR_EL1
 * holds its address, so arch_get_cpu_local() and the vectors.S ERET path
 * read the per-CPU state without a segment register. Secondary Cortex-A72
 * cores stay parked in boot.S until the SMP port releases them and swaps
 * this stub for the portable kernel/core/smp.c with GIC-400 SGI IPIs.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_PROC_0008 COMP_PROC_0012 */

#include <stddef.h>
#include <stdint.h>
#include <kernel/panic.h>
#include <kernel/smp.h>
#include <kernel/string.h>

_Static_assert(offsetof(cpu_local_t, self) == 0, "cpu_local.self offset");
_Static_assert(offsetof(cpu_local_t, syscall_kstack) == 8,
               "cpu_local.syscall_kstack offset (vectors.S ERET path)");

static cpu_local_t g_cpus[SMP_MAX_CPUS];
static uint32_t g_cpu_count = 1u;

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

void smp_init_bsp(void) {
    memset(g_cpus, 0, sizeof(g_cpus));
    g_cpus[0].self = &g_cpus[0];
    g_cpus[0].cpu_index = 0u;
    g_cpus[0].hw_id = arch_cpu_hw_id();
    g_cpus[0].online = 1u;
    g_cpus[0].is_idle = 1u;
    arch_set_cpu_local(&g_cpus[0]);
}

cpu_local_t *smp_current_cpu(void) {
    cpu_local_t *cpu = arch_get_cpu_local();
    return cpu ? cpu : &g_cpus[0];
}

uint32_t smp_online_cpus(void) {
    return 1u;
}

uint32_t smp_cpu_count(void) {
    return g_cpu_count;
}

cpu_local_t *smp_cpu(uint32_t cpu_index) {
    if (cpu_index >= SMP_MAX_CPUS) {
        return NULL;
    }
    return &g_cpus[cpu_index];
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
