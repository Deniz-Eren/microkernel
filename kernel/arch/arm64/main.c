/**
 * @file     main.c
 * @brief    arm64 (BCM2711) kernel entry point, QEMU raspi4b boot path
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0007 COMP_BOOT_0008 COMP_BOOT_0009 COMP_IPC_0022
 * need:: COMP_MEM_0006 COMP_MEM_0008 */

#include <stdint.h>
#include <kernel/arch.h>
#include <kernel/cov.h>
#include <kernel/kheap.h>
#include <kernel/pmm.h>
#include <kernel/printk.h>
#include <kernel/vmm.h>
#include "../../core/channel.h"
#include "arm64.h"

/* Verify the higher-half boot and the W^X VMSAv8-64 image permissions. */
static void arm64_wx_self_test(void) {
    extern char __text_start[];
    extern char __rodata_start[];
    extern char __data_start[];
    uint64_t root = vmm_kernel_pml4();
    uint64_t text = vmm_get_pte_to(root, (uint64_t)(uintptr_t)__text_start);
    uint64_t rodata = vmm_get_pte_to(root, (uint64_t)(uintptr_t)__rodata_start);
    uint64_t data = vmm_get_pte_to(root, (uint64_t)(uintptr_t)__data_start);
    /* The HHDM uses 2 MiB block descriptors: RW, PXN, UXN. */
    uint64_t hhdm =
        vmm_get_pte_to(root, (uint64_t)(uintptr_t)phys_to_virt(0x100000ULL));
    /* The shared device window lives in the TTBR0_EL1 boot root. */
    uint64_t dev = vmm_get_pte_to(vmm_get_cr3(), 0xFE201000ULL);

    int ok = (uint64_t)(uintptr_t)&arm64_wx_self_test >= KERNEL_VIRT_BASE;
    ok = ok && (text & ARM64_DESC_VALID) != 0 &&
         (text & ARM64_DESC_AP_MASK) == ARM64_DESC_AP_RO_EL1 &&
         (text & ARM64_DESC_PXN) == 0 && (text & ARM64_DESC_UXN) != 0;
    ok = ok && (rodata & ARM64_DESC_VALID) != 0 &&
         (rodata & ARM64_DESC_AP_MASK) == ARM64_DESC_AP_RO_EL1 &&
         (rodata & ARM64_DESC_PXN) != 0 && (rodata & ARM64_DESC_UXN) != 0;
    ok = ok && (data & ARM64_DESC_VALID) != 0 &&
         (data & ARM64_DESC_AP_MASK) == ARM64_DESC_AP_RW_EL1 &&
         (data & ARM64_DESC_PXN) != 0 && (data & ARM64_DESC_UXN) != 0;
    ok = ok && (hhdm & ARM64_DESC_VALID) != 0 &&
         (hhdm & ARM64_DESC_TABLE) == 0 &&
         (hhdm & ARM64_DESC_AP_MASK) == ARM64_DESC_AP_RW_EL1 &&
         (hhdm & ARM64_DESC_PXN) != 0 && (hhdm & ARM64_DESC_UXN) != 0;
    ok =
        ok && (dev & ARM64_DESC_VALID) != 0 && (dev & ARM64_DESC_TABLE) == 0 &&
        ((dev >> ARM64_DESC_ATTR_IDX_SHIFT) & 0x7u) == ARM64_MAIR_ATTR_DEVICE &&
        (dev & ARM64_DESC_PXN) != 0 && (dev & ARM64_DESC_UXN) != 0;
    if (!ok) {
        printk("!!! kernel exception arm64 W^X self test failed\n");
        arch_cpu_halt();
    }
    printk("[OK] arm64 higher-half kernel image verified\n");
    printk("[OK] arm64 W^X VMSAv8-64 maps verified\n");
}

/* Exercise the TTBR0_EL1 address-space lifecycle with a private mapping. */
static void arm64_ttbr0_self_test(void) {
    uint64_t prev = vmm_get_cr3();
    uint64_t root = vmm_create_user_pml4();
    uint64_t frame = pmm_alloc_frame();
    int ok = root != 0 && frame != 0 && frame <= 0x7FFFFFFFULL;
    uint8_t *hv = phys_to_virt(frame);
    for (int i = 0; ok && i < 4096; i++) {
        hv[i] = (uint8_t)i;
    }
    uint64_t uva = 0x40000000ULL;
    ok =
        ok && vmm_map_page_to(root, uva, frame,
                              VMM_PRESENT | VMM_WRITE | VMM_USER | VMM_NX) == 0;
    ok = ok && vmm_get_phys_to(root, uva) == frame;
    ok = ok && vmm_get_phys_to(prev, uva) == 0;
    vmm_set_cr3(root);
    volatile uint8_t *p = (volatile uint8_t *)(uintptr_t)uva;
    if (ok) {
        p[0] = 0x5A;
        p[4095] = 0x3C;
    }
    ok = ok && p[0] == 0x5A && p[4095] == 0x3C && p[100] == (uint8_t)100;
    vmm_set_cr3(prev);
    ok = ok && vmm_get_cr3() == prev;
    ok = ok && vmm_unmap_page_to(root, uva) == frame;
    pmm_free_frame(frame);
    vmm_destroy_user_pml4(root);
    if (!ok) {
        printk("!!! kernel exception arm64 TTBR0 self test failed\n");
        arch_cpu_halt();
    }
    printk("[OK] arm64 TTBR0_EL1 address space lifecycle verified\n");
}

/* Trigger a real copy-on-write data abort through an EL1 user write. */
static void arm64_cow_self_test(void) {
    uint64_t prev = vmm_get_cr3();
    uint64_t root = vmm_create_user_pml4();
    uint64_t frame = pmm_alloc_frame();
    int ok = root != 0 && frame != 0 && frame <= 0x7FFFFFFFULL;
    uint8_t *hv = phys_to_virt(frame);
    hv[0] = 0x11;
    hv[1] = 0x22;
    hv[2] = 0x33;
    pmm_frame_inc(frame); /* refcount 2: parent and child share the page */
    uint64_t uva = 0x40001000ULL;
    ok = ok && vmm_map_page_to(root, uva, frame,
                               VMM_PRESENT | VMM_WRITE | VMM_USER | VMM_COW |
                                   VMM_NX) == 0;
    ok = ok && pmm_frame_refcount(frame) == 2u;
    vmm_set_cr3(root);
    volatile uint8_t *p = (volatile uint8_t *)(uintptr_t)uva;
    ok = ok && p[0] == 0x11; /* read through the COW mapping */
    p[1] = 0xEE;             /* data abort: COW resolve, then retry */
    ok = ok && p[1] == 0xEE && p[0] == 0x11;
    uint64_t newf = vmm_get_phys_to(root, uva);
    ok = ok && newf != 0 && newf != frame;
    ok = ok && pmm_frame_refcount(frame) == 1u;
    ok = ok && hv[0] == 0x11 && hv[1] == 0x22; /* original stays intact */
    vmm_set_cr3(prev);
    vmm_unmap_page_to(root, uva);
    pmm_free_frame(newf);
    pmm_free_frame(frame);
    vmm_destroy_user_pml4(root);
    if (!ok) {
        printk("!!! kernel exception arm64 COW self test failed\n");
        arch_cpu_halt();
    }
    printk("[OK] arm64 COW data abort and copy verified\n");
}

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
    /* Heap pages are writable and non-executable in the higher half. */
    if (ok) {
        uint64_t heap = vmm_get_pte_to(vmm_kernel_pml4(), (uint64_t)a);
        ok = (heap & ARM64_DESC_VALID) != 0 &&
             (heap & ARM64_DESC_AP_MASK) == ARM64_DESC_AP_RW_EL1 &&
             (heap & ARM64_DESC_PXN) != 0 && (heap & ARM64_DESC_UXN) != 0;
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

    /* boot.S enabled the MMU with the higher-half kernel window; enforce the
     * W^X image permissions and install the fault path first. */
    arch_cpu_init();
    arm64_wx_self_test();

    /* Parse the DTB through the higher-half direct map, then bring up the
     * PMM and the kernel heap from the discovered RAM map. */
    arm64_dtb_init(dtb_phys);
    if (arm64_dtb_present()) {
        pmm_init();
        arm64_pmm_self_test();
        kheap_init();
        arm64_kheap_self_test();
    }

    /* The address-space tests need the PMM, which needs the DTB RAM map. */
    if (arm64_dtb_present()) {
        arm64_ttbr0_self_test();
        arm64_cow_self_test();
    }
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
