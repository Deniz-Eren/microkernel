/**
 * @file     main.c
 * @brief    arm64 (BCM2711) kernel entry point, QEMU raspi4b boot path
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0007 COMP_BOOT_0008 COMP_BOOT_0009 COMP_IPC_0022 */

#include <stdint.h>
#include <kernel/arch.h>
#include <kernel/cov.h>
#include <kernel/printk.h>
#include "../../core/channel.h"
#include "arm64.h"

void kmain_arm64(uint64_t dtb_phys) {
    arch_early_init();
    printk("\n[microkernel] Microkernel (%s, ARM64) booting\n",
           MICROKERNEL_ARCH);
    printk("[microkernel] DTB at phys %p\n", (void *)(uintptr_t)dtb_phys);

    arch_cpu_init();
    arm64_gic_init();
    printk("[OK] arm64 GIC-400 interrupt controller initialized\n");

    /* Portable IPC channel transport round trip on the arm64 build. A pulse
     * needs no sender thread, so it exercises the queue path without the
     * scheduler. */
    chan_msg_t msg;
    int chanid = channel_create(1u);
    channel_t *ch = channel_get(chanid);
    msg.next = NULL;
    msg.sender = NULL;
    msg.msgid = 7u;
    msg.len = 0u;
    channel_pulse_enqueue(ch, &msg);
    chan_msg_t *got = channel_pulse_dequeue(ch);
    chan_msg_t *empty = channel_pulse_dequeue(ch);
    if (chanid > 0 && ch != NULL && got == &msg && got->msgid == 7u &&
        empty == NULL && channel_destroy(1u, chanid) == 0) {
        printk("[OK] arm64 IPC channel round trip verified\n");
    } else {
        printk("!!! kernel exception IPC channel self test failed\n");
        arch_cpu_halt();
    }

    /* The generic timer drives the scheduler heartbeat through the GIC-400.
     * Wait for three delivered ticks with interrupts enabled. */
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
    printk("[OK] arm64 raspi4b GIC timer MMU IPC verified\n");
#ifdef MICROKERNEL_COVERAGE
    cov_dump_kernel();
    cov_emit_complete();
#endif
    arch_cpu_halt();
}
