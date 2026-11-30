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
#include <kernel/kheap.h>
#include <kernel/pmm.h>
#include <kernel/printk.h>
#include "../../core/channel.h"
#include "arm64.h"

/* Exercise 4 KiB frame allocation, COW refcounts, and contiguous runs. */
static void arm64_pmm_self_test(void) {
    uint64_t before = pmm_free_bytes();
    uint64_t a = pmm_alloc_frame();
    uint64_t b = pmm_alloc_frame();
    uint64_t run = 0;
    if (!a || !b || a == b || (a & 0xFFFULL) || (b & 0xFFFULL) ||
        pmm_free_bytes() + 2u * 4096u != before) {
        goto fail;
    }
    pmm_frame_inc(a);
    if (pmm_frame_refcount(a) != 2u) {
        goto fail;
    }
    pmm_free_frame(a);
    if (pmm_frame_refcount(a) != 1u ||
        pmm_free_bytes() + 2u * 4096u != before) {
        goto fail;
    }
    pmm_free_frame(a);
    if (pmm_free_bytes() + 4096u != before) {
        goto fail;
    }
    pmm_free_frame(b);
    if (pmm_free_bytes() != before || pmm_alloc_contiguous(4u, &run) != 0 ||
        !run || (run & 0xFFFULL)) {
        goto fail;
    }
    for (uint64_t i = 0; i < 4u; i++) {
        pmm_free_frame(run + i * 4096u);
    }
    if (pmm_free_bytes() != before) {
        goto fail;
    }
    printk("[OK] arm64 PMM 4 KiB frame allocator verified\n");
    return;
fail:
    printk("!!! kernel exception arm64 PMM self test failed\n");
    arch_cpu_halt();
}

/* Exercise kernel heap allocation, zeroing, and free-list reuse. */
static void arm64_kheap_self_test(void) {
    uint8_t *a = kmalloc(1000);
    uint8_t *b = kzalloc(5000);
    int ok = a && b && ((uintptr_t)a & 0xFu) == 0;
    for (size_t i = 0; ok && i < 1000; i++) {
        a[i] = (uint8_t)(i * 31u + 7u);
    }
    for (size_t i = 0; ok && i < 1000; i++) {
        ok = a[i] == (uint8_t)(i * 31u + 7u);
    }
    for (size_t i = 0; ok && i < 5000; i++) {
        ok = b[i] == 0;
    }
    kfree(b);
    uint8_t *c = ok ? kmalloc(5000) : NULL;
    ok = ok && c;
    for (size_t i = 0; ok && i < 5000; i++) {
        c[i] = 0xAAu;
        ok = c[i] == 0xAAu;
    }
    kfree(a);
    kfree(c);
    if (!ok) {
        printk("!!! kernel exception arm64 kheap self test failed\n");
        arch_cpu_halt();
    }
    printk("[OK] arm64 kheap alloc and free verified\n");
}

void kmain_arm64(uint64_t dtb_phys) {
    arch_early_init();
    printk("\n[microkernel] Microkernel (%s, ARM64) booting\n",
           MICROKERNEL_ARCH);

    /* Parse the DTB before the MMU is enabled so the blob stays readable at
     * its physical address, then bring up the PMM and the kernel heap. */
    arm64_dtb_init(dtb_phys);
    if (arm64_dtb_present()) {
        pmm_init();
        arm64_pmm_self_test();
        kheap_init();
        arm64_kheap_self_test();
    }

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
