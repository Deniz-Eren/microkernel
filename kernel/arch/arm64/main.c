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
#include <kernel/string.h>
#include <kernel/time.h>
#include <kernel/trapframe.h>
#include <kernel/uaccess.h>
#include <kernel/vmm.h>
#include <sys/errno.h>
#include <sys/intr.h>
#include <sys/microkernel.h>
#include <sys/signal.h>
#include "../../core/channel.h"
#include "arm64.h"
#include <kernel/arch/arm64/watchdog_vectors.h>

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
static volatile uint32_t g_sched_verdicts_done;

/* Kernel test threads must leave the CPU through the scheduler: a thread that
 * spins idle while still RUNNING would strand a single-CPU build because the
 * tick never preempts Ring 0. thread_exit_current() marks the thread ZOMBIE and
 * dispatches the next runnable thread. */
static void test_thread_exit(void) {
    thread_exit_current(0);
}

/* Arm an EL1 kernel test thread: the switch_to callee frame below the trapframe
 * carries the entry point (x19 slot) and argument (x20 slot) for the selftest.S
 * trampoline. */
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
        /* RECEIVE_BLOCKED keeps the tick wake path out: only the low thread may
         * resume this thread, so every round is a real forced switch. */
        sched_block_current(THREAD_RECEIVE_BLOCKED);
        __atomic_fetch_add(&g_preempt_rounds[0], 1u, __ATOMIC_RELEASE);
    }
    __atomic_fetch_add(&g_preempt_done, 1u, __ATOMIC_ACQ_REL);
    test_thread_exit();
}

/* The low-priority waker shares the ready-queue priority of the other test
 * threads: pick_next_locked() serves the highest non-empty level first, so a
 * lower priority would starve behind the rotation. Under SMP the waker must
 * wait until the high-priority thread consumed the previous wakeup before it
 * issues the next one: sched_unblock() of a thread that still runs on another
 * CPU is a no-op by design, so an unguarded burst of unblocks loses wakeups. */
static void preempt_low_thread(uint64_t arg) {
    (void)arg;
    for (uint32_t i = 0; i < SCHED_TEST_ROUNDS; i++) {
        while (__atomic_load_n(&g_preempt_rounds[0], __ATOMIC_ACQUIRE) <= i) {
            /* sched_unblock() of a thread that still runs on another CPU is a
             * no-op by design, so only unblock the high-priority thread once it
             * really sits in THREAD_RECEIVE_BLOCKED. */
            if (__atomic_load_n(&g_preempt_high->state, __ATOMIC_ACQUIRE) ==
                THREAD_RECEIVE_BLOCKED) {
                sched_unblock(g_preempt_high);
            }
            sys_sched_yield();
        }
        __atomic_fetch_add(&g_preempt_rounds[1], 1u, __ATOMIC_RELAXED);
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
    __atomic_store_n(&g_sched_verdicts_done, 1u, __ATOMIC_RELEASE);
    printk("[OK] arm64 sched_yield alternation verified\n");
    printk("[OK] arm64 priority preemption verified\n");
    printk("[OK] arm64 NEON/FP isolation verified\n");
    /* Kernel-only coverage builds have no Ring 3 stresstest driver, so the boot
     * self-test emits the kernel profile and the completion marker. Full
     * userland coverage builds dump every profile through COV_OP_DUMP_ALL. */
#if defined(MICROKERNEL_COVERAGE) && defined(MICROKERNEL_COV_KERNEL_ONLY)
    cov_dump_kernel();
    cov_emit_complete();
#endif
    test_thread_exit();
}

/* The Generic Timer tick must drive the portable 1 ms accounting clock forward
 * without ever moving it backwards. */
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
    /* EL1 self tests never claim PID 1: the Ring 3 sysproc name server owns PID
     * 1 and channel 1, and this fake PCB only labels kernel threads. */
    g_test_proc->pid = proc_alloc_pid();
    /* EL1 test threads touch only higher-half VAs, but TTBR0_EL1 must keep the
     * device window for GIC and PL011 MMIO: use the boot root. */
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

/* ------------------------------------------------------------------ */
/* Synchronous IPC, scatter-gather IOV, and futex self tests          */
/* ------------------------------------------------------------------ */

/* need:: COMP_IPC_0001 */

#define IPC_TEST_SEND_UVA 0x40000000ULL  /* client: 1 KiB send buffer */
#define IPC_TEST_REPLY_UVA 0x40002000ULL /* client: writable reply buffer */
#define IPC_TEST_RO_UVA 0x40003000ULL    /* client: read-only reply target */
#define IPC_TEST_RECV_UVA 0x40000000ULL  /* server: receive buffer */
#define IPC_TEST_IOV_UVA 0x40001000ULL   /* server: ipc_iov_t array */
#define IPC_TEST_DATA_UVA 0x40004000ULL  /* server: 1 KiB ReadMsgV target */
#define IPC_TEST_RSRC_UVA 0x40002000ULL  /* server: reply source bytes */
#define IPC_TEST_FUTEX_UVA 0x40000000ULL /* futex word */

static pcb_t *g_ipc_srv_proc;
static pcb_t *g_ipc_cli_proc;
static pcb_t *g_futex_proc;
static volatile int g_ipc_chanid;
static volatile uint32_t g_ipc_srv_done;
static volatile uint32_t g_ipc_cli_done;
static volatile uint32_t g_futex_waiter_done;
static volatile uint32_t g_futex_waker_done;
static volatile uint32_t g_futex_waiter_armed;
static tcb_t *g_futex_waiter_tcb;
static volatile uint32_t g_ipc_fail;
static volatile uint32_t g_futex_fail;
static volatile uint32_t g_ipc_pi_boost;
static volatile uint32_t g_ipc_pi_restore;

static void ipc_fail(const char *what, long got, long want) {
    printk("!!! arm64 IPC %s got=%ld want=%ld\n", what, got, want);
    __atomic_fetch_add(&g_ipc_fail, 1u, __ATOMIC_ACQ_REL);
}

static void futex_fail(const char *what, long got, long want) {
    printk("!!! arm64 futex %s got=%ld want=%ld\n", what, got, want);
    __atomic_fetch_add(&g_futex_fail, 1u, __ATOMIC_ACQ_REL);
}

static int ipc_map_user_buf(uint64_t root, uint64_t uva, uint32_t npages,
                            int writable) {
    uint64_t flags = VMM_PRESENT | VMM_USER | VMM_NX;
    if (writable) {
        flags |= VMM_WRITE;
    }
    for (uint32_t i = 0; i < npages; i++) {
        uint64_t frame = pmm_alloc_frame();
        if (!frame || frame > 0x7FFFFFFFULL ||
            vmm_map_page_to(root, uva + i * 4096ULL, frame, flags) != 0) {
            return -1;
        }
    }
    return 0;
}

/* Server: staged receive, PI boost, readv/writev, reply, RO-reply EFAULT, and a
 * pulse wakeup. Prints actual vs expected values on any failure. */
static void ipc_server_thread(uint64_t arg) {
    (void)arg;
    uint8_t kbuf[1024];

    long msgid = ipc_msg_receive(g_ipc_chanid, IPC_TEST_RECV_UVA, 512, 0);
    if (msgid <= 0) {
        ipc_fail("receive msgid", msgid, 1);
        goto exit;
    }
    g_ipc_pi_boost = sched_current()->effective_priority;
    if (copy_from_user_pml4(g_ipc_srv_proc->pml4_phys, kbuf, IPC_TEST_RECV_UVA,
                            512) == 512) {
        for (int i = 0; i < 512; i++) {
            if (kbuf[i] != (uint8_t)(i * 7u + 3u)) {
                ipc_fail("staged byte", kbuf[i], (long)((i * 7u + 3u) & 0xFF));
                break;
            }
        }
    } else {
        ipc_fail("staged copy", 0, 512);
    }

    ipc_iov_t iov[2] = {
        {.base = (void *)(uintptr_t)IPC_TEST_DATA_UVA, .len = 512},
        {.base = (void *)(uintptr_t)(IPC_TEST_DATA_UVA + 512), .len = 512},
    };
    if (copy_to_user(IPC_TEST_IOV_UVA, iov, sizeof(iov)) != (long)sizeof(iov)) {
        ipc_fail("iov stage", 0, (long)sizeof(iov));
    }
    long rv = ipc_msg_readv(msgid, 0, IPC_TEST_IOV_UVA, 2);
    if (rv != 1024) {
        ipc_fail("readv total", rv, 1024);
    } else if (copy_from_user_pml4(g_ipc_srv_proc->pml4_phys, kbuf,
                                   IPC_TEST_DATA_UVA, 1024) == 1024) {
        for (int i = 0; i < 1024; i++) {
            if (kbuf[i] != (uint8_t)(i * 7u + 3u)) {
                ipc_fail("readv byte", kbuf[i], (long)((i * 7u + 3u) & 0xFF));
                break;
            }
        }
    } else {
        ipc_fail("readv verify copy", 0, 1024);
    }

    uint8_t rpat[128];
    for (int i = 0; i < 128; i++) {
        rpat[i] = (uint8_t)(i * 5u + 11u);
    }
    if (copy_to_user(IPC_TEST_RSRC_UVA, rpat, sizeof(rpat)) != 128) {
        ipc_fail("reply source stage", 0, 128);
    }
    ipc_iov_t wiov[2] = {
        {.base = (void *)(uintptr_t)IPC_TEST_RSRC_UVA, .len = 64},
        {.base = (void *)(uintptr_t)(IPC_TEST_RSRC_UVA + 64), .len = 64},
    };
    if (copy_to_user(IPC_TEST_IOV_UVA, wiov, sizeof(wiov)) !=
        (long)sizeof(wiov)) {
        ipc_fail("writev iov stage", 0, (long)sizeof(wiov));
    }
    rv = ipc_msg_writev(msgid, 0, IPC_TEST_IOV_UVA, 2);
    if (rv != 128) {
        ipc_fail("writev total", rv, 128);
    }
    if (ipc_msg_reply(msgid, IPC_TEST_RSRC_UVA, 128) != 0) {
        ipc_fail("reply", -1, 0);
    }
    g_ipc_pi_restore = sched_current()->effective_priority;

    /* Round 2: a reply into a read-only client page fails the client with
     * -EFAULT through copy_to_user_pml4. */
    msgid = ipc_msg_receive(g_ipc_chanid, IPC_TEST_RECV_UVA, 64, 0);
    if (msgid <= 0) {
        ipc_fail("receive 2 msgid", msgid, 1);
        goto exit;
    }
    if (ipc_msg_reply(msgid, IPC_TEST_RSRC_UVA, 64) != 0) {
        ipc_fail("reply 2", -1, 0);
    }

    /* Round 3: a pulse wakes the receive with msgid 0 and its payload. */
    msgid = ipc_msg_receive(g_ipc_chanid, IPC_TEST_RECV_UVA, 512, 0);
    if (msgid != 0) {
        ipc_fail("pulse msgid", msgid, 0);
        goto exit;
    }
    ipc_pulse_t pulse = {0};
    if (copy_from_user_pml4(g_ipc_srv_proc->pml4_phys, &pulse,
                            IPC_TEST_RECV_UVA,
                            sizeof(pulse)) == (long)sizeof(pulse)) {
        if (pulse.code != 0x42u || pulse.value != 7u) {
            ipc_fail("pulse code", (long)pulse.code, 0x42);
        }
    } else {
        ipc_fail("pulse copy", 0, (long)sizeof(pulse));
    }

exit:
    __atomic_fetch_add(&g_ipc_srv_done, 1u, __ATOMIC_ACQ_REL);
    test_thread_exit();
}

/* Client: send/reply round trip, read-only and invalid pointer EFAULT, and the
 * pulse send. Prints actual vs expected values on any failure. */
static void ipc_client_thread(uint64_t arg) {
    (void)arg;
    uint8_t pat[1024];
    for (int i = 0; i < 1024; i++) {
        pat[i] = (uint8_t)(i * 7u + 3u);
    }
    if (copy_to_user(IPC_TEST_SEND_UVA, pat, sizeof(pat)) != 1024) {
        ipc_fail("send stage", 0, 1024);
        goto exit;
    }

    long connid = ipc_conn_attach(g_ipc_srv_proc->pid, g_ipc_chanid);
    if (connid < 0) {
        ipc_fail("conn attach", connid, 0);
        goto exit;
    }

    long r = ipc_msg_send((int)connid, IPC_TEST_SEND_UVA, 1024,
                          IPC_TEST_REPLY_UVA, 256);
    if (r != 128) {
        ipc_fail("send round trip", r, 128);
        goto exit;
    }
    uint8_t rbuf[128];
    if (copy_from_user_pml4(g_ipc_cli_proc->pml4_phys, rbuf, IPC_TEST_REPLY_UVA,
                            sizeof(rbuf)) == 128) {
        for (int i = 0; i < 128; i++) {
            if (rbuf[i] != (uint8_t)(i * 5u + 11u)) {
                ipc_fail("reply byte", rbuf[i], (long)((i * 5u + 11u) & 0xFF));
                break;
            }
        }
    } else {
        ipc_fail("reply verify copy", 0, 128);
    }

    r = ipc_msg_send((int)connid, IPC_TEST_SEND_UVA, 16, IPC_TEST_RO_UVA, 64);
    if (r != -EFAULT) {
        ipc_fail("read-only reply", r, -EFAULT);
    }

    r = ipc_msg_send_pulse((int)connid, 0x42u, 7u);
    if (r != 0) {
        ipc_fail("pulse send", r, 0);
    }

    r = ipc_msg_send((int)connid, 0x8, 32, IPC_TEST_REPLY_UVA, 64);
    if (r != -EFAULT) {
        ipc_fail("bad send pointer", r, -EFAULT);
    }

exit:
    __atomic_fetch_add(&g_ipc_cli_done, 1u, __ATOMIC_ACQ_REL);
    test_thread_exit();
}

/* Waiter: value mismatch gives -EAGAIN, unmapped word gives -EFAULT, and a
 * matched FUTEX_WAIT blocks until the waker stores and wakes it. */
static void futex_waiter_thread(uint64_t arg) {
    (void)arg;
    long r = sys_futex(IPC_TEST_FUTEX_UVA, FUTEX_WAIT, 0xDEADBEEFu, 0, 0);
    if (r != -EAGAIN) {
        futex_fail("value mismatch", r, -EAGAIN);
    }
    r = sys_futex(0x8, FUTEX_WAIT, 1, 0, 0);
    if (r != -EFAULT) {
        futex_fail("bad pointer", r, -EFAULT);
    }
    __atomic_store_n(&g_futex_waiter_armed, 1u, __ATOMIC_RELEASE);
    r = sys_futex(IPC_TEST_FUTEX_UVA, FUTEX_WAIT, 1, 0, 0);
    if (r != 0) {
        futex_fail("wait", r, 0);
    }
    __atomic_fetch_add(&g_futex_waiter_done, 1u, __ATOMIC_ACQ_REL);
    test_thread_exit();
}

static void futex_waker_thread(uint64_t arg) {
    (void)arg;
    while (!__atomic_load_n(&g_futex_waiter_armed, __ATOMIC_ACQUIRE)) {
        sys_sched_yield();
    }
    /* The armed flag only means the waiter is about to call FUTEX_WAIT: under
     * SMP the waker must wait until the waiter really sits in
     * THREAD_FUTEX_BLOCKED, or the store and wake race the block entry and the
     * waiter wakes with -EAGAIN. */
    while (__atomic_load_n(&g_futex_waiter_tcb->state, __ATOMIC_ACQUIRE) !=
           THREAD_FUTEX_BLOCKED) {
        sys_sched_yield();
    }
    uint32_t nv = 2u;
    if (copy_to_user(IPC_TEST_FUTEX_UVA, &nv, sizeof(nv)) != 4) {
        futex_fail("word store", 0, 4);
    }
    long woken = 0;
    for (int i = 0; i < 10000 && woken != 1; i++) {
        woken = sys_futex(IPC_TEST_FUTEX_UVA, FUTEX_WAKE, 1, 0, 0);
        if (woken != 1) {
            sys_sched_yield();
        }
    }
    if (woken != 1) {
        futex_fail("wake", woken, 1);
    }
    __atomic_fetch_add(&g_futex_waker_done, 1u, __ATOMIC_ACQ_REL);
    test_thread_exit();
}

static void arm64_spawn_and_wait_exit(const char *name, int expect_exit);
static void arm64_spawn_and_wait(const char *name);

/* Spawn one long-lived Ring 3 server image; a failed spawn halts the boot. */
static pcb_t *spawn_server(const char *name) {
    pcb_t *p = proc_spawn_bootfs(name, 100);
    if (!p) {
        printk("!!! system halted arm64 %s spawn failed\n", name);
        arch_cpu_halt();
    }
    return p;
}

static void ipc_monitor_thread(uint64_t arg) {
    (void)arg;
    /* Keep the serial verdict order stable: wait for the scheduler monitor. */
    while (!__atomic_load_n(&g_sched_verdicts_done, __ATOMIC_ACQUIRE)) {
        sys_sched_yield();
    }
    while (__atomic_load_n(&g_ipc_srv_done, __ATOMIC_ACQUIRE) == 0u ||
           __atomic_load_n(&g_ipc_cli_done, __ATOMIC_ACQUIRE) == 0u) {
        sys_sched_yield();
    }
    while (__atomic_load_n(&g_futex_waiter_done, __ATOMIC_ACQUIRE) == 0u ||
           __atomic_load_n(&g_futex_waker_done, __ATOMIC_ACQUIRE) == 0u) {
        sys_sched_yield();
    }

    int ok = g_ipc_fail == 0u && g_futex_fail == 0u;
    if (g_ipc_pi_boost != 200u) {
        printk("!!! arm64 IPC priority boost got=%u want=200\n",
               g_ipc_pi_boost);
        ok = 0;
    }
    if (g_ipc_pi_restore != 100u) {
        printk("!!! arm64 IPC priority restore got=%u want=100\n",
               g_ipc_pi_restore);
        ok = 0;
    }
    if (!ok) {
        arch_cpu_halt();
    }
    printk("[OK] arm64 cross-address-space IPC round trip verified\n");
    printk("[OK] arm64 scatter-gather IOV IPC copy verified\n");
    printk("[OK] arm64 IPC priority inheritance verified\n");
    printk("[OK] arm64 IPC pulse wakeup verified\n");
    printk("[OK] arm64 futex wait and wake verified\n");

    /* EL0 port: spawn the svc #0 test binary from the DTB initrd bootfs, then
     * the static libc Ring 3 tests (heaptest, mathtest, simdtest). Spawning and
     * waiting here keeps the [elf] and [proc] load lines after every EL1
     * scheduler and IPC verdict and serializes the Ring 3 verdict order on the
     * serial log. */
    arm64_spawn_and_wait("el0test");
    arm64_spawn_and_wait("heaptest");
    arm64_spawn_and_wait("mathtest");
    arm64_spawn_and_wait("simdtest");

    /* Ring 3 server stack: sysproc already owns (PID 1, channel 1) from the
     * kmain boot path. Wait for the name service channel before the servers
     * ATTACH their paths, then start the hardware servers and the Ring 3
     * verification tests. Spawning and waiting keeps every verdict anchored to
     * a deterministic serial order. */
    for (;;) {
        channel_t *name_svc = channel_get(1);
        if (name_svc != NULL && name_svc->owner_pid == 1u) {
            break;
        }
        sys_sched_yield();
    }
    printk("[OK] arm64 sysproc owns PID 1 and channel 1\n");

    /* BCM2711 UART0 (PL011) at 0xFE201000: GIC-400 SPI 121 -> INTID 153. The
     * spawn-time caps and bootfs window land before the main thread joins the
     * SMP ready queue: an idle AP could otherwise start the server while the
     * boot CPU is still setting it up. */
    const char *tty_argv[] = {"ttyserv", "-p", "0xFE201000", "-i", "153"};
    pcb_t *tty =
        proc_spawn_bootfs_ex("ttyserv", tty_argv, 5, 105, CAP_SYS_INTR, 0);
    if (!tty) {
        printk("!!! system halted arm64 ttyserv spawn failed\n");
        arch_cpu_halt();
    }

    spawn_server("pipeserv");
    spawn_server("sockserv");
    /* The VFS server reads the boot.tar window, so its read-only bootfs map
     * must exist before its first instruction runs. */
    if (!proc_spawn_bootfs_ex("vfsserv", NULL, 0, 100, 0, 1)) {
        printk("!!! system halted arm64 vfsserv spawn failed\n");
        arch_cpu_halt();
    }
    spawn_server("ipcserv");

    /* BCM2711 System Timer match 3 at 0xFE003000: SPI 67 -> INTID 99. */
    const char *rtc_argv[] = {"rtcdrv", "-i", "99"};
    pcb_t *drv =
        proc_spawn_bootfs_ex("rtcdrv", rtc_argv, 2, 100, CAP_SYS_INTR, 0);
    if (!drv) {
        printk("!!! system halted arm64 rtcdrv spawn failed\n");
        arch_cpu_halt();
    }

    /* BCM2711 EMMC2/SDHCI window at 0xFE340000: GIC-400 SPI 126 -> INTID
     * 158. The Ring 3 storage driver registers /dev/blk for the ext2 /mnt
     * mount in vfsserv. */
    pcb_t *blk = proc_spawn_bootfs_ex("blkdrv", NULL, 0, 102, CAP_SYS_INTR, 0);
    if (!blk) {
        printk("!!! system halted arm64 blkdrv spawn failed\n");
        arch_cpu_halt();
    }

    /* BCM2711 DWC2 window at 0xFE980000: GIC-400 SPI 73 -> INTID 105. The Ring
     * 3 CDC-ECM usb-net driver and TCP/IP server registers /dev/net. */
    pcb_t *net = proc_spawn_bootfs_ex("netserv", NULL, 0, 101, CAP_SYS_INTR, 0);
    if (!net) {
        printk("!!! system halted arm64 netserv spawn failed\n");
        arch_cpu_halt();
    }

    /* Interactive boot mode (init=sh): spawn the command shell on the serial
     * console instead of the Ring 3 verification test sequence. */
    if (kstrstr(arch_boot_cmdline(), "init=sh") != NULL) {
        printk("[OK] interactive boot mode (init=sh): spawning /boot/sh\n");
        spawn_server("sh");
        test_thread_exit();
    }

    arm64_spawn_and_wait("ipccli");
    arm64_spawn_and_wait("drvtest");
    arm64_spawn_and_wait("vfstest");
    arm64_spawn_and_wait("socktest");
    arm64_spawn_and_wait("usbtest");
    /* Multi-core SMP, EMMC2/ext2 persistence, and CDC-ECM usb-net tests run
     * before the large dynamic shell/utility suites so single-subsystem CTests
     * (proc.smp_cores, ipc.blk_persist, ipc.vfs_persist) complete quickly. */
    arm64_spawn_and_wait("smptest");
    arm64_spawn_and_wait("blktest");
    arm64_spawn_and_wait("ext2test");
    arm64_spawn_and_wait("nettest");
    /* Ring 3 OpenSSH ssh-keygen key generation and fingerprint test. */
    arm64_spawn_and_wait("sshtest");

    /* Shared sysroot zlib and OpenSSL port libraries (libz.so.1,
     * libcrypto.so.3, and libssl.so.3) through the dynamic loader stage. */
    arm64_spawn_and_wait("zlibtest");
    arm64_spawn_and_wait("openssltest");

    /* Shared sysroot tzcode and libarchive bsdtar port binaries (zic, zdump,
     * tzselect, and tar) through the dynamic loader stage. */
    arm64_spawn_and_wait("tztest");
    arm64_spawn_and_wait("tartest");

    /* Portable core port tests: signals, fork/execve/COW, timers, pthreads,
     * AIO, cancellation, libc Issue 8, SHM, TTY, and buffered stdio. The sh,
     * true, and false bootfs helpers back the proctest system(), popen, and
     * execl probes; exechelper backs the forkpipetest and stdiotest exec
     * probes. */
    /* sigtest terminates itself with an unhandled SIGUSR2 after its verdicts:
     * the kernel logs the termination and exits with 128 + SIGUSR2. */
    arm64_spawn_and_wait_exit("sigtest", 128 + SIGUSR2);
    arm64_spawn_and_wait("proctest");
    arm64_spawn_and_wait("timetest");
    arm64_spawn_and_wait("pthreadtest");
    arm64_spawn_and_wait("forkpipetest");
    arm64_spawn_and_wait("aiotest");
    arm64_spawn_and_wait("canceltest");
    arm64_spawn_and_wait("libctest");
    arm64_spawn_and_wait("shmtest");
    arm64_spawn_and_wait("ttytest");
    arm64_spawn_and_wait("stdiotest");

    /* Dynamic loader stage: PT_INTERP /boot/ld.so loads the freestanding
     * dlsoctest_dyn image, the shared libc.so backs dynlibctest_dyn (dlopen,
     * pthreads, TLS errno, signals, fork/execve), and lddtrace plus ldconfig
     * run through the ld.so image itself. */
    arm64_spawn_and_wait("dlsoctest");
    arm64_spawn_and_wait("dynlibctest");
    arm64_spawn_and_wait("lddtest");

    /* Command shell (sh) and core utilities test (POSIX.1-2024 XCU target) plus
     * the additional Base headers, TTY job control, and cross-subsystem stress
     * tests. The dynamic bin/ utilities join the bootfs through the shared
     * libc.so loader stage. */
    arm64_spawn_and_wait("shtest");
    arm64_spawn_and_wait("utilstest");
    arm64_spawn_and_wait("jobtest");
    arm64_spawn_and_wait("stresstest");
    test_thread_exit();
}

/* Spawn one bootfs Ring 3 image and yield until it turns zombie. An exit code
 * other than the expected value halts the machine with a fatal marker so the
 * QEMU boot test fails on [FAIL] verdicts even when every [OK] line already
 * matched. */
static void arm64_spawn_and_wait_exit(const char *name, int expect_exit) {
    pcb_t *p = proc_spawn_bootfs(name, 100);
    if (!p) {
        printk("!!! system halted arm64 spawn failed: %s\n", name);
        arch_cpu_halt();
    }
    while (p->state == PROC_ALIVE) {
        sys_sched_yield();
    }
    if (p->state != PROC_ZOMBIE || p->exit_code != expect_exit) {
        printk("!!! system halted arm64 %s exited %d\n", name, p->exit_code);
        arch_cpu_halt();
    }
}

static void arm64_spawn_and_wait(const char *name) {
    arm64_spawn_and_wait_exit(name, 0);
}

/* Create the IPC and futex test processes, map their user buffers in private
 * VMM_USER roots, and arm the EL1 kernel test threads. */
static void arm64_ipc_self_test_start(void) {
    g_ipc_srv_proc = proc_create(NULL);
    g_ipc_cli_proc = proc_create(NULL);
    g_futex_proc = proc_create(NULL);
    if (!g_ipc_srv_proc || !g_ipc_cli_proc || !g_futex_proc) {
        panic("arm64 IPC self test: proc_create failed");
    }
    int ok =
        ipc_map_user_buf(g_ipc_cli_proc->pml4_phys, IPC_TEST_SEND_UVA, 1, 1) ==
            0 &&
        ipc_map_user_buf(g_ipc_cli_proc->pml4_phys, IPC_TEST_REPLY_UVA, 1, 1) ==
            0 &&
        ipc_map_user_buf(g_ipc_cli_proc->pml4_phys, IPC_TEST_RO_UVA, 1, 0) ==
            0 &&
        ipc_map_user_buf(g_ipc_srv_proc->pml4_phys, IPC_TEST_RECV_UVA, 1, 1) ==
            0 &&
        ipc_map_user_buf(g_ipc_srv_proc->pml4_phys, IPC_TEST_IOV_UVA, 1, 1) ==
            0 &&
        ipc_map_user_buf(g_ipc_srv_proc->pml4_phys, IPC_TEST_DATA_UVA, 1, 1) ==
            0 &&
        ipc_map_user_buf(g_ipc_srv_proc->pml4_phys, IPC_TEST_RSRC_UVA, 1, 1) ==
            0 &&
        ipc_map_user_buf(g_futex_proc->pml4_phys, IPC_TEST_FUTEX_UVA, 1, 1) ==
            0;
    if (!ok) {
        panic("arm64 IPC self test: user buffer mapping failed");
    }
    uint64_t fframe =
        vmm_get_phys_to(g_futex_proc->pml4_phys, IPC_TEST_FUTEX_UVA);
    *(uint32_t *)phys_to_virt(fframe) = 1u;

    g_ipc_chanid = channel_create(g_ipc_srv_proc->pid);
    if (g_ipc_chanid <= 0) {
        panic("arm64 IPC self test: channel_create failed");
    }

    /* The monitor thread owns the whole Ring 3 spawn-and-wait sequence and
     * waits through sys_sched_yield() spins, so it must stay below every Ring 3
     * priority (servers at 100 to 110, pipeserv ticker at 90): sched_yield
     * keeps the CPU when only lower-priority threads are ready, and a spinning
     * monitor at 100 would starve them for the whole boot. */
    const struct {
        void (*entry)(uint64_t);
        pcb_t *proc;
        uint8_t prio;
    } spec[] = {
        {ipc_monitor_thread, g_ipc_srv_proc, 80},
        {ipc_server_thread, g_ipc_srv_proc, 100},
        {ipc_client_thread, g_ipc_cli_proc, 200},
        {futex_waiter_thread, g_futex_proc, 100},
        {futex_waker_thread, g_futex_proc, 100},
    };
    for (size_t i = 0; i < sizeof(spec) / sizeof(spec[0]); i++) {
        tcb_t *t = thread_create_embryo(spec[i].proc, spec[i].prio);
        if (!t) {
            panic("arm64 IPC self test: thread_create_embryo failed");
        }
        if (spec[i].entry == futex_waiter_thread) {
            g_futex_waiter_tcb = t;
        }
        arm64_arm_kthread(t, spec[i].entry, 0);
    }
}

/* Verify unmodified arm64_watchdog_kick() against Lean-generated differential
 * vectors directly on BCM2711 PM MMIO registers (0xFE10001C / 0xFE100024). */
static void arm64_watchdog_self_test(void) {
    const uint64_t pm_rstc = 0xFE10001CUL;
    const uint64_t pm_wdog = 0xFE100024UL;
    for (uint32_t i = 0; i < ARM64_WATCHDOG_VECTOR_COUNT; i++) {
        const arm64_watchdog_vector_t *v = &g_arm64_watchdog_vectors[i];
        uint32_t rstc_before = arm64_mmio_r32(pm_rstc);
        arm64_watchdog_kick(v->seconds);
        uint32_t wdog_after = arm64_mmio_r32(pm_wdog);
        uint32_t rstc_after = arm64_mmio_r32(pm_rstc);
        if ((rstc_after & 0x30u) != v->expected_rstc_wrcfg ||
            (rstc_after & 0x00FFFFCFu) != (rstc_before & 0x00FFFFCFu) ||
            wdog_after == 0u || wdog_after > v->expected_wdog_max ||
            wdog_after + 0x1000u < v->expected_wdog_max) {
            printk("!!! kernel exception watchdog vector %u failed "
                   "(sec=%u wdog=0x%x exp=0x%x rstc=0x%x)\n",
                   i, v->seconds, wdog_after, v->expected_wdog_max, rstc_after);
            arch_cpu_halt();
        }
    }
    printk("[OK] arm64 PM watchdog Lean differential vectors verified "
           "(%u cases)\n",
           ARM64_WATCHDOG_VECTOR_COUNT);
}

void kmain_arm64(uint64_t dtb_phys) {
    arch_early_init();
    printk("\n[microkernel] Microkernel (%s, ARM64) booting\n",
           MICROKERNEL_ARCH);

    /* boot.S armed the PM watchdog in the first _start instructions; run the
     * Lean-generated differential vectors against unmodified watchdog.c and
     * then restore the steady 15 s window. */
    arm64_watchdog_self_test();
    arm64_watchdog_kick(15);
    printk("[OK] arm64 PM watchdog armed\n");

    /* boot.S enabled the MMU with the higher-half kernel window; enforce the
     * W^X image permissions and install the fault path first. arch_cpu_init
     * also sets CPACR_EL1.FPEN so the NEON/FP state helpers operate. */
    arch_cpu_init();
    arm64_wx_self_test();
    /* Address the BSP cpu_local block through TPIDR_EL1 before any timer IRQ,
     * scheduler, or ERET path touches per-CPU state. */
    smp_init_bsp();

    /* Parse the DTB through the higher-half direct map, then bring up the PMM
     * and the kernel heap from the discovered RAM map. */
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
     * verdicts; kmain becomes the idle thread. The heap-backed scheduler and
     * self tests need the DTB RAM map: a no-DTB boot halts here instead of
     * panicking in kzalloc. */
    if (arm64_dtb_present()) {
        sched_init();
        /* Release the secondary Cortex-A72 cores once the scheduler FPU
         * template exists: each AP builds its idle TCB through
         * sched_init_cpu_idle and parks in sched_ap_enter_idle until
         * sched_activate() opens the ready queues. */
        smp_boot_secondary_cpus();
        /* PID 1: the Ring 3 sysproc name server. Spawn it before every other
         * process so it owns (PID 1, channel 1); the priority 110 boot thread
         * creates channel 1 before the priority 100 servers and tests run, and
         * the Ring 3 libc tty probes resolve /dev/tty through that identity. */
        pcb_t *sysproc = proc_spawn_bootfs("sysproc", 110);
        if (!sysproc) {
            panic("arm64 boot: sysproc spawn failed");
        }
        sysproc->caps |= CAP_SYS_INTR;
        sched_activate();
        arm64_sched_self_test_start();
        arm64_ipc_self_test_start();
        printk("[microkernel] arm64 scheduler self tests dispatched\n");
        arm64_irq_enable();
        sched_idle_loop();
    }
    printk("[microkernel] arm64 no-DTB boot: halting\n");
    arch_cpu_halt();
}
