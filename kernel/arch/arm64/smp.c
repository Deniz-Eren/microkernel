/**
 * @file     smp.c
 * @brief    arm64 secondary Cortex-A72 startup and GIC-400 SGI IPIs
 *
 * @details  TPIDR_EL1 holds the per-CPU cpu_local address, so
 * arch_get_cpu_local() and the vectors.S ERET path read the per-CPU state
 * without a segment register. The portable kernel/core/smp.c owns the CPU
 * registry. The BSP releases the parked secondary cores through the DTB
 * spin-table cpu-release-addr hold addresses; each core enters the
 * identity-linked boot.S arm64_ap_entry trampoline, enables its own MMU on
 * the shared boot tables, and joins the scheduler through the portable
 * smp_ap_entry path. Reschedule and TLB shootdown IPIs travel as GIC-400
 * SGIs through GICD_SGIR.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_PROC_0008 COMP_PROC_0012 */

#include <stdint.h>
#include <kernel/arch.h>
#include <kernel/panic.h>
#include <kernel/printk.h>
#include <kernel/smp.h>
#include <kernel/string.h>
#include <kernel/vmm.h>
#include "arm64.h"

/* boot.S: identity-linked secondary core trampoline (MMU off at entry). */
extern const uint8_t arm64_ap_entry[];

/* Registered portable AP entry callback (kernel/core/smp.c smp_ap_entry). */
static void (*g_ap_entry_cb)(uint32_t cpu_index);

/* Aff0 to cpu_index mapping: slot value is cpu_index + 1, 0 = unreleased. The
 * BSP stores the mapping with release semantics before it writes the spin-table
 * hold address; the AP reads it after its MMU enable. */
static volatile uint8_t g_ap_hw_to_index[SMP_MAX_CPUS];

/* boot.S jumps here with the MMU on, x0 = MPIDR Aff0, sp on the per-core
 * .boot.bss boot stack, and TTBR0/TTBR1_EL1 already on the shared boot tables.
 * The TTBR1 root doubles as the kernel root: the BSP vmm_init remap applied the
 * W^X image permissions in place. */
void arm64_ap_main(uint64_t hw_id) {
    uint32_t aff0 = (uint32_t)(hw_id & 0xFFu);
    uint32_t slot = 0u;
    if (aff0 < SMP_MAX_CPUS) {
        slot = __atomic_load_n(&g_ap_hw_to_index[aff0], __ATOMIC_ACQUIRE);
    }
    if (slot == 0u || g_ap_entry_cb == NULL) {
        /* The BSP never released this core, or the release timed out and
         * withdrew the mapping: park instead of joining the registry. */
        arch_cpu_halt();
    }
    g_ap_entry_cb(slot - 1u);
    arch_cpu_halt();
}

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
    /* Aff0 alone identifies the Cortex-A72 cores this port starts; it also
     * equals the GIC-400 CPU interface number on BCM2711. */
    uint64_t mpidr;
    __asm__ volatile("mrs %0, mpidr_el1" : "=r"(mpidr));
    return (uint32_t)(mpidr & 0xFFULL);
}

void arch_ap_cpu_init(uint32_t cpu_index, cpu_local_t *cpu) {
    (void)cpu_index;
    /* Per-core EL1 state: VBAR_EL1, FP/SIMD access, EL0 cache maintenance. */
    arm64_cpu_percore_init();
    /* TPIDR_EL1 addresses this CPU's cpu_local block for the vectors.S ERET
     * path; interrupts stay masked until the AP enters the idle loop. */
    arch_set_cpu_local(cpu);
    /* Bring up the banked GIC-400 CPU interface of this core. */
    arm64_gic_init_ap();
    /* Bring up the banked Generic Timer: private CNTP and PPI 30 (ARM_ARM
     * D11). */
    arm64_timer_init();
}

uint32_t arch_smp_boot_aps(void (*ap_entry)(uint32_t cpu_index)) {
    g_ap_entry_cb = ap_entry;
    size_t cpu_count = 0u;
    const dtb_cpu_t *cpus = arm64_dtb_cpus(&cpu_count);
    if (cpu_count == 0u) {
        /* No /cpus spin-table nodes: single-core boot path. */
        return 0u;
    }

    uint32_t bsp_id = arch_cpu_hw_id();
    uint32_t started = 0u;
    uint64_t entry_phys = (uint64_t)(uintptr_t)arm64_ap_entry;

    for (size_t i = 0; i < cpu_count; i++) {
        uint32_t hw_id = cpus[i].hw_id;
        if (hw_id == bsp_id || cpus[i].release_addr == 0u ||
            hw_id >= SMP_MAX_CPUS || (1u + started) >= SMP_MAX_CPUS) {
            continue;
        }
        uint32_t cpu_idx = 1u + started;
        cpu_local_t *cpu = smp_cpu(cpu_idx);

        /* Publish the cpu_index mapping before the release store so the AP
         * reads a valid slot after its MMU enable. */
        __atomic_store_n(&g_ap_hw_to_index[hw_id], (uint8_t)(cpu_idx + 1u),
                         __ATOMIC_RELEASE);

        /* Spin-table release: write the trampoline address into the DTB
         * cpu-release-addr hold address, clean it to the point of coherency,
         * and wake the WFE polling cores with SEV. */
        *(volatile uint64_t *)phys_to_virt(cpus[i].release_addr) = entry_phys;
        __asm__ volatile(
            "dc cvac, %0"
            :
            : "r"((uint64_t)(uintptr_t)phys_to_virt(cpus[i].release_addr))
            : "memory");
        __asm__ volatile("dsb sy" ::: "memory");
        __asm__ volatile("sev" ::: "memory");

        /* Wait up to one counter second for the AP to come online. The counter
         * runs without interrupts, so the deadline works while the BSP keeps
         * its IRQs masked. */
        uint64_t freq;
        __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
        uint64_t start = arm64_counter();
        while (!__atomic_load_n(&cpu->online, __ATOMIC_ACQUIRE) &&
               arm64_counter() - start < freq) {
            arch_cpu_relax();
        }
        if (__atomic_load_n(&cpu->online, __ATOMIC_ACQUIRE)) {
            printk("[smp] AP cpu=%u hw_id=%u online\n", cpu_idx, hw_id);
            started++;
        } else {
            /* Withdraw the mapping so a late core parks in arm64_ap_main
             * instead of joining with a dead slot. */
            __atomic_store_n(&g_ap_hw_to_index[hw_id], 0u, __ATOMIC_RELEASE);
            printk("[smp] AP cpu=%u hw_id=%u timed out\n", cpu_idx, hw_id);
        }
    }
    return started;
}

void arch_smp_send_resched_ipi(uint32_t cpu_index) {
    cpu_local_t *cpu = smp_cpu(cpu_index);
    if (!cpu || !__atomic_load_n(&cpu->online, __ATOMIC_ACQUIRE)) {
        return;
    }
    /* GICD_SGIR TargetListFilter 0b00 sends the SGI to the CPU interfaces in
     * CPUTargetList (GICV2_ARCH Sec 4.3.15); the interface number equals the
     * core MPIDR Aff0 value on BCM2711. */
    arm64_gic_send_sgi(ARM64_SGI_RESCHED, 0u, 1u << (cpu->hw_id & 0x1Fu));
}

void arch_smp_send_tlb_shootdown_ipi(void) {
    /* GICD_SGIR TargetListFilter 0b01 sends the SGI to every CPU interface
     * except the requester. */
    arm64_gic_send_sgi(ARM64_SGI_TLB, 1u, 0u);
}
