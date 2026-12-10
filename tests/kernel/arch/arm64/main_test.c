/**
 * @file     main_test.c
 * @brief    arm64 kernel-test.elf entry running Ring 0 checks before Ring 3
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: VER_BOOT_0014 VER_MEM_0005 */

#include <stdint.h>
#include "arm64.h"
#include "arm64_test.h"
#include "kernel_test.h"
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

    /* Run Lean differential vectors against unmodified watchdog.c and direct
     * Lean MemEvent trace replay on BCM2711 PM MMIO, then restore the 15 s
     * steady window. */
    arm64_watchdog_self_test();
    arm64_watchdog_lean_replay_test();
    arm64_watchdog_kick(15);
    printk("[OK] arm64 PM watchdog armed\n");

    arch_cpu_init();
    smp_init_bsp();

    arm64_dtb_init(dtb_phys);
    if (arm64_dtb_present()) {
        pmm_init();
        kheap_init();
        arch_wx_self_test();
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
    printk("[OK] arm64 raspi4b GIC timer MMU verified\n");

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
