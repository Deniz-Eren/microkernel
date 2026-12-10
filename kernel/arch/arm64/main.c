/**
 * @file     main.c
 * @brief    arm64 (BCM2711) production kernel entry point and boot bring-up
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0007 COMP_BOOT_0008 COMP_BOOT_0009 COMP_MEM_0006
 * need:: COMP_PROC_0001 COMP_IPC_0001 */

#include <stdint.h>
#include "arm64.h"
#include <kernel/arch.h>
#include <kernel/kheap.h>
#include <kernel/pmm.h>
#include <kernel/printk.h>
#include <kernel/sched.h>
#include <kernel/smp.h>

void kmain_arm64(uint64_t dtb_phys) {
    arch_early_init();
    printk("\n[microkernel] Microkernel (%s, ARM64) booting\n",
           MICROKERNEL_ARCH);

    /* boot.S armed the PM watchdog in the first _start instructions; refresh
     * the steady 15 s window. */
    arm64_watchdog_kick(15);
    printk("[OK] arm64 PM watchdog armed\n");

    arch_cpu_init();
    smp_init_bsp();

    arm64_dtb_init(dtb_phys);
    if (arm64_dtb_present()) {
        pmm_init();
        kheap_init();
    }

    arm64_gic_init();
    printk("[OK] arm64 GIC-400 interrupt controller initialized\n");

    arch_timer_init();
    printk("[microkernel] arm64 generic timer started\n");
    uint64_t flags = arch_irq_save_disable();
    arm64_irq_enable();
    while (arm64_timer_ticks() < 3) {
        __asm__ volatile("wfi");
    }
    arch_irq_restore(flags);
    printk("[microkernel] arm64 timer tick %llu delivered\n",
           (unsigned long long)arm64_timer_ticks());

    if (arm64_dtb_present()) {
        sched_init();
        smp_boot_secondary_cpus();
        arm64_boot_userland();
        arm64_irq_enable();
        sched_idle_loop();
    }
    printk("[microkernel] arm64 no-DTB boot: halting\n");
    arch_cpu_halt();
}
