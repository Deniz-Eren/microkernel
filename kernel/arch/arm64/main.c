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
#include <time.h>
#include <kernel/arch.h>
#include <kernel/cov.h>
#include <kernel/kheap.h>
#include <kernel/panic.h>
#include <kernel/pmm.h>
#include <kernel/printk.h>
#include <kernel/sched.h>
#include <kernel/smp.h>
#include <kernel/time.h>
#include <kernel/trapframe.h>
#include <kernel/vmm.h>
#include "../../core/channel.h"
#include "arm64.h"

/* selftest.S: EL1 kernel-thread trampoline and NEON/FP helpers. */
extern void arm64_kthread_trampoline(void);
extern void arm64_qfill(uint64_t pattern);
extern uint64_t arm64_qcheck(uint64_t pattern);
extern uint64_t arm64_fpcr_read(void);
extern void arm64_fpcr_write(uint64_t value);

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

/* ------------------------------------------------------------------ */
/* Scheduler and NEON/FP self tests (EL1 kernel threads)              */
/* ------------------------------------------------------------------ */

/* need:: COMP_PROC_0001 */

#define SCHED_TEST_ROUNDS 200u

static pcb_t *g_test_proc;
static tcb_t *g_preempt_high;
static volatile uint32_t g_yield_done;
static volatile uint32_t g_preempt_done;
static volatile uint32_t g_neon_done;
static volatile uint64_t g_yield_rounds[2];
static volatile uint64_t g_preempt_rounds[2];
static volatile uint64_t g_neon_rounds[2];
static volatile uint64_t g_neon_fail[2];

/* Kernel test threads must leave the CPU through the scheduler: a thread that
 * spins idle while still RUNNING would strand a single-CPU build because the
 * tick never preempts Ring 0. thread_exit_current() marks the thread ZOMBIE
 * and dispatches the next runnable thread. */
static void test_thread_exit(void) {
    thread_exit_current(0);
}

/* Arm an EL1 kernel test thread: the switch_to callee frame below the trapframe
 * carries the entry point (x19 slot) and argument (x20 slot) for the
 * selftest.S trampoline. */
static void arm64_arm_kthread(tcb_t *t, void (*entry)(uint64_t), uint64_t arg) {
    uint64_t kernel_rsp;
    (void)arch_thread_stack_init(
        t->kstack_top, (uint64_t)arm64_kthread_trampoline, &kernel_rsp);
    t->kernel_rsp = kernel_rsp;
    uint64_t *frame = (uint64_t *)kernel_rsp;
    frame[0] = (uint64_t)entry;
    frame[1] = arg;
    sched_ready(t);
}

/* Two threads alternate through sys_sched_yield() until each completes its
 * round count; the monitor checks both made full progress. */
static void yield_test_thread(uint64_t arg) {
    uint32_t idx = (uint32_t)arg;
    for (uint32_t i = 0; i < SCHED_TEST_ROUNDS; i++) {
        __atomic_fetch_add(&g_yield_rounds[idx], 1u, __ATOMIC_RELAXED);
        sys_sched_yield();
    }
    __atomic_fetch_add(&g_yield_done, 1u, __ATOMIC_ACQ_REL);
    test_thread_exit();
}

/* A high-priority thread blocks; the low-priority thread wakes it and the
 * scheduler forces the preemption switch on every round. */
static void preempt_high_thread(uint64_t arg) {
    (void)arg;
    for (uint32_t i = 0; i < SCHED_TEST_ROUNDS; i++) {
        /* RECEIVE_BLOCKED keeps the tick wake path out: only the low thread
         * may resume this thread, so every round is a real forced switch. */
        sched_block_current(THREAD_RECEIVE_BLOCKED);
        __atomic_fetch_add(&g_preempt_rounds[0], 1u, __ATOMIC_RELAXED);
    }
    __atomic_fetch_add(&g_preempt_done, 1u, __ATOMIC_ACQ_REL);
    test_thread_exit();
}

/* The low-priority waker shares the ready-queue priority of the other test
 * threads: pick_next_locked() serves the highest non-empty level first, so
 * a lower priority would starve behind the rotation. */
static void preempt_low_thread(uint64_t arg) {
    (void)arg;
    for (uint32_t i = 0; i < SCHED_TEST_ROUNDS; i++) {
        __atomic_fetch_add(&g_preempt_rounds[1], 1u, __ATOMIC_RELAXED);
        sched_unblock(g_preempt_high);
    }
    __atomic_fetch_add(&g_preempt_done, 1u, __ATOMIC_ACQ_REL);
    test_thread_exit();
}

/* Two threads keep distinct q0..q31 patterns and FPCR policies across
 * sys_sched_yield() context switches and verify them every round. */
static void neon_test_thread(uint64_t arg) {
    uint32_t idx = (uint32_t)arg;
    uint8_t pattern = idx ? 0x5Cu : 0x2Au;
    arm64_qfill(pattern);
    if (idx == 0u) {
        arm64_fpcr_write(arm64_fpcr_read() | ARM64_FPCR_FZ);
    } else {
        arm64_fpcr_write(arm64_fpcr_read() & ~ARM64_FPCR_FZ);
    }
    for (uint32_t i = 0; i < SCHED_TEST_ROUNDS; i++) {
        uint64_t bad = arm64_qcheck(pattern);
        uint64_t fpcr = arm64_fpcr_read();
        int fpcr_ok = (idx == 0u) ? ((fpcr & ARM64_FPCR_FZ) != 0u)
                                  : ((fpcr & ARM64_FPCR_FZ) == 0u);
        if (bad != 0u || !fpcr_ok) {
            g_neon_fail[idx] = bad != 0u ? bad : 1000u;
            __atomic_fetch_add(&g_neon_done, 1u, __ATOMIC_ACQ_REL);
            test_thread_exit();
        }
        __atomic_fetch_add(&g_neon_rounds[idx], 1u, __ATOMIC_RELAXED);
        sys_sched_yield();
    }
    __atomic_fetch_add(&g_neon_done, 1u, __ATOMIC_ACQ_REL);
    test_thread_exit();
}

static void monitor_thread(uint64_t arg) {
    (void)arg;
    while (__atomic_load_n(&g_yield_done, __ATOMIC_ACQUIRE) < 2u) {
        sys_sched_yield();
    }
    while (__atomic_load_n(&g_preempt_done, __ATOMIC_ACQUIRE) < 2u) {
        sys_sched_yield();
    }
    while (__atomic_load_n(&g_neon_done, __ATOMIC_ACQUIRE) < 2u) {
        sys_sched_yield();
    }

    int ok = 1;
    if (g_yield_rounds[0] != SCHED_TEST_ROUNDS ||
        g_yield_rounds[1] != SCHED_TEST_ROUNDS) {
        printk("!!! arm64 sched_yield rounds a=%llu b=%llu expected %u\n",
               (unsigned long long)g_yield_rounds[0],
               (unsigned long long)g_yield_rounds[1], SCHED_TEST_ROUNDS);
        ok = 0;
    }
    if (g_preempt_rounds[0] != SCHED_TEST_ROUNDS ||
        g_preempt_rounds[1] != SCHED_TEST_ROUNDS) {
        printk("!!! arm64 preemption rounds high=%llu low=%llu expected %u\n",
               (unsigned long long)g_preempt_rounds[0],
               (unsigned long long)g_preempt_rounds[1], SCHED_TEST_ROUNDS);
        ok = 0;
    }
    if (g_neon_fail[0] != 0u || g_neon_fail[1] != 0u) {
        printk("!!! arm64 NEON isolation fail a=%llu b=%llu expected 0\n",
               (unsigned long long)g_neon_fail[0],
               (unsigned long long)g_neon_fail[1]);
        ok = 0;
    }
    if (g_neon_rounds[0] != SCHED_TEST_ROUNDS ||
        g_neon_rounds[1] != SCHED_TEST_ROUNDS) {
        printk("!!! arm64 NEON rounds a=%llu b=%llu expected %u\n",
               (unsigned long long)g_neon_rounds[0],
               (unsigned long long)g_neon_rounds[1], SCHED_TEST_ROUNDS);
        ok = 0;
    }
    if (!ok) {
        arch_cpu_halt();
    }
    printk("[OK] arm64 sched_yield alternation verified\n");
    printk("[OK] arm64 priority preemption verified\n");
    printk("[OK] arm64 NEON/FP isolation verified\n");
#ifdef MICROKERNEL_COVERAGE
    cov_dump_kernel();
    cov_emit_complete();
#endif
    test_thread_exit();
}

/* The Generic Timer tick must drive the portable 1 ms accounting clock
 * forward without ever moving it backwards. */
static void arm64_monotonic_self_test(void) {
    uint64_t prev = time_monotonic_ns();
    int ok = 1;
    for (int i = 0; ok && i < 1000; i++) {
        uint64_t now = time_monotonic_ns();
        ok = now >= prev;
        prev = now;
    }
    ok = ok && time_clock_now_ns(CLOCK_MONOTONIC) == time_monotonic_ns();

    /* Four more CNTP pulses advance the clock by about four 1 ms periods. */
    uint64_t flags = arch_irq_save_disable();
    arm64_irq_enable();
    uint64_t start_ticks = arm64_timer_ticks();
    uint64_t t0 = time_monotonic_ns();
    while (arm64_timer_ticks() < start_ticks + 4u) {
        __asm__ volatile("wfi");
    }
    uint64_t t1 = time_monotonic_ns();
    arch_irq_restore(flags);
    uint64_t delta = t1 - t0;
    if (!ok || delta < 3000000u || delta > 6000000u) {
        printk("!!! arm64 monotonic delta=%llu ns expected 4000000\n",
               (unsigned long long)delta);
        arch_cpu_halt();
    }
    printk("[OK] arm64 monotonic clock tracks CNTP ticks\n");
}

/* Create the test process and arm every EL1 kernel test thread. */
static void arm64_sched_self_test_start(void) {
    static const struct {
        void (*entry)(uint64_t);
        uint64_t arg;
        uint8_t prio;
    } spec[] = {
        {monitor_thread, 0, 100},     {yield_test_thread, 0, 100},
        {yield_test_thread, 1, 100},  {preempt_high_thread, 0, 200},
        {preempt_low_thread, 0, 100}, {neon_test_thread, 0, 100},
        {neon_test_thread, 1, 100},
    };
    g_test_proc = kzalloc(sizeof(pcb_t));
    if (!g_test_proc) {
        panic("arm64 sched self test: out of kernel memory");
    }
    g_test_proc->pid = 1u;
    /* EL1 test threads touch only higher-half VAs, but TTBR0_EL1 must keep
     * the device window for GIC and PL011 MMIO: use the boot root. */
    g_test_proc->pml4_phys = vmm_get_cr3();
    for (size_t i = 0; i < sizeof(spec) / sizeof(spec[0]); i++) {
        tcb_t *t = thread_create_embryo(g_test_proc, spec[i].prio);
        if (!t) {
            panic("arm64 sched self test: thread_create_embryo failed");
        }
        if (spec[i].entry == preempt_high_thread) {
            g_preempt_high = t;
        }
        arm64_arm_kthread(t, spec[i].entry, spec[i].arg);
    }
}

void kmain_arm64(uint64_t dtb_phys) {
    arch_early_init();
    printk("\n[microkernel] Microkernel (%s, ARM64) booting\n",
           MICROKERNEL_ARCH);

    /* boot.S enabled the MMU with the higher-half kernel window; enforce the
     * W^X image permissions and install the fault path first. arch_cpu_init
     * also sets CPACR_EL1.FPEN so the NEON/FP state helpers operate. */
    arch_cpu_init();
    arm64_wx_self_test();
    /* Address the BSP cpu_local block through TPIDR_EL1 before any timer
     * IRQ, scheduler, or ERET path touches per-CPU state. */
    smp_init_bsp();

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

    /* The Generic Timer ticks feed the portable 1 ms accounting clocks. */
    arm64_monotonic_self_test();

    /* Start the 256-level scheduler and hand the CPU to the EL1 kernel test
     * threads: sched_yield alternation, forced priority preemption, and NEON/FP
     * state isolation across context switches. The monitor thread prints the
     * verdicts; kmain becomes the idle thread. */
    sched_init();
    sched_activate();
    arm64_sched_self_test_start();
    printk("[microkernel] arm64 scheduler self tests dispatched\n");
    arm64_irq_enable();
    sched_idle_loop();
}
