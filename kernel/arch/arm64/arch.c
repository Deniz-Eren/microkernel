/**
 * @file     arch.c
 * @brief    arm64 (BCM2711) kernel hardware abstraction layer
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0007 COMP_BOOT_0008 COMP_BOOT_0009 COMP_MEM_0006
 * need:: COMP_PROC_0001 */

#include <stddef.h>
#include <stdint.h>
#include <sys/intr.h>
#include <sys/signal.h>
#include <kernel/arch.h>
#include <kernel/console.h>
#include <kernel/cov.h>
#include <kernel/kheap.h>
#include <kernel/panic.h>
#include <kernel/printk.h>
#include <kernel/sched.h>
#include <kernel/signal.h>
#include <kernel/smp.h>
#include <kernel/string.h>
#include <kernel/time.h>
#include <kernel/trapframe.h>
#include <kernel/intr.h>
#include <kernel/vmm.h>
#include "core/channel.h"
#include "arm64.h"

/* ESR_EL1 exception classes and data-abort ISS fields (ARM_ARM D19.2.39). */
#define ESR_EC_DABT_LOW 0x24u
#define ESR_EC_DABT_CUR 0x25u
#define ESR_EC_SVC64 0x15u      /* SVC from AArch64; the EL0 port dispatches */
#define ESR_ISS_WNR (1u << 6)   /* write not read */
#define ESR_ISS_DFSC_MASK 0x3Fu /* data fault status code */

/* CPACR_EL1.FPEN: full FP/SIMD access at EL0 and EL1 (ARM_ARM D1.6.28). The
 * kernel C code never executes FP instructions (-mgeneral-regs-only); the
 * enablement serves the switch.S NEON/FP save/restore and the EL0 port. */
#define CPACR_EL1_FPEN (3ULL << 20)

/* SCTLR_EL1 user cache maintenance enables (ARM_ARM D19.2.116): UCT (bit 15)
 * permits EL0 reads of CTR_EL0 and UCI (bit 26) permits EL0 dc cvau and ic ivau
 * so Ring 3 ld.so can synchronize I-cache before W^X promotion. */
#define SCTLR_EL1_UCT (1ULL << 15)
#define SCTLR_EL1_UCI (1ULL << 26)

/* The trapframe layout is shared with the vectors.S save stubs. */
_Static_assert(sizeof(trapframe_t) == 288, "vectors.S trapframe size drift");
_Static_assert(sizeof(trapframe_t) % 16 == 0,
               "trapframe must keep 16-byte stack alignment");
_Static_assert(sizeof(sig_frame_t) % 16 == 0,
               "sig_frame_t must keep 16-byte stack alignment");

/* Last acknowledged interrupt per CPU, for the portable arch_irq_eoi() hook.
 * Indexed by arch_cpu_index(); every core acknowledges its own lines. */
static uint32_t g_active_intid[SMP_MAX_CPUS];

void arch_early_init(void) {
    console_backend_init();
}

void arm64_cpu_percore_init(void) {
    /* Enable FP/SIMD access before any NEON/FP save or restore runs. */
    uint64_t cpacr;
    __asm__ volatile("mrs %0, cpacr_el1" : "=r"(cpacr));
    cpacr |= CPACR_EL1_FPEN;
    __asm__ volatile("msr cpacr_el1, %0" : : "r"(cpacr) : "memory");
    __asm__ volatile("isb" ::: "memory");

    /* Permit EL0 reads of CTR_EL0 and dc cvau / ic ivau cache maintenance so
     * the Ring 3 dynamic linker can synchronize executable segments. */
    uint64_t sctlr;
    __asm__ volatile("mrs %0, sctlr_el1" : "=r"(sctlr));
    sctlr |= SCTLR_EL1_UCT | SCTLR_EL1_UCI;
    __asm__ volatile("msr sctlr_el1, %0" : : "r"(sctlr) : "memory");
    __asm__ volatile("isb" ::: "memory");

    /* Install the EL1 exception vector table (2048-byte aligned, ARM_ARM
     * D1.10.2). VBAR_EL1 is banked, so every core points at the shared table
     * through this per-core init path. */
    __asm__ volatile("msr vbar_el1, %0"
                     :
                     : "r"((uint64_t)arm64_vectors)
                     : "memory");
    __asm__ volatile("isb" ::: "memory");
}

void arch_cpu_init(void) {
    arm64_cpu_percore_init();
    /* Enforce the W^X kernel image mapping in the TTBR1_EL1 higher half. */
    vmm_init();
}

void arch_user_entry_init(void) {
    /* x86-64 sets up the TSS and per-CPU GDT here; the AArch64 EL model needs
     * no extra per-thread Ring 0 tables. */
}

/* Lower-EL (EL0) synchronous entry: svc #0 dispatches the portable syscall
 * handler, permission data aborts resolve copy-on-write, all else is fatal.
 * ELR_EL1 already points past the svc instruction (ARM_ARM D1.10.4), so the
 * syscall path must not advance it. The vector stub resumes with the shared
 * arm64_eret_user path. */
void arm64_lower_sync_handler(trapframe_t *tf) {
    uint64_t esr = tf->esr;
    uint32_t ec = (uint32_t)(esr >> 26) & 0x3Fu;
    if (ec == ESR_EC_SVC64) {
        syscall_handler(tf);
        return;
    }
    if (ec == ESR_EC_DABT_LOW && (tf->far >> 48) == 0) {
        uint64_t iss = esr & 0x1FFFFFFULL;
        uint32_t dfsc = (uint32_t)(iss & ESR_ISS_DFSC_MASK);
        if ((iss & ESR_ISS_WNR) != 0 && dfsc >= 0xC && dfsc <= 0xF &&
            vmm_resolve_cow_to(vmm_get_cr3(), tf->far) == 0) {
            /* Return-to-user boundary: deliver any signal a copy-on-write
             * wakeup made deliverable by rewriting the EL0 frame. */
            signal_deliver_check(tf);
            return; /* retry the faulting store */
        }
    }
    arm64_fatal(tf, esr, tf->elr, tf->far, (uint64_t)(uintptr_t)tf);
}

int arm64_sync_handler(const trapframe_t *tf) {
    uint64_t esr = tf->esr;
    uint64_t far = tf->far;
    uint64_t elr = tf->elr;

    uint32_t ec = (uint32_t)(esr >> 26) & 0x3Fu;
    if (ec == ESR_EC_SVC64) {
        /* SVC dispatch joins the build with the EL0 syscall port. */
        printk("!!! kernel exception SVC #0 without the EL0 port\n");
        arch_cpu_halt();
    }
    if (ec != ESR_EC_DABT_LOW && ec != ESR_EC_DABT_CUR) {
        arm64_fatal(tf, esr, elr, far, (uint64_t)(uintptr_t)tf);
    }

    uint64_t iss = esr & 0x1FFFFFFULL;
    uint32_t dfsc = (uint32_t)(iss & ESR_ISS_DFSC_MASK);
    /* Permission faults (DFSC 0xC..0xF) on a user write are the only
     * recoverable case: copy-on-write resolution. */
    if ((iss & ESR_ISS_WNR) == 0 || dfsc < 0xC || dfsc > 0xF) {
        arm64_fatal(tf, esr, elr, far, (uint64_t)(uintptr_t)tf);
    }
    if ((far >> 48) != 0) {
        /* Kernel-space faults are never copy-on-write. */
        arm64_fatal(tf, esr, elr, far, (uint64_t)(uintptr_t)tf);
    }
    if (vmm_resolve_cow_to(vmm_get_cr3(), far) == 0) {
        return 0; /* retry the faulting store */
    }
    arm64_fatal(tf, esr, elr, far, (uint64_t)(uintptr_t)tf);
}

void arm64_fatal(const void *frame, uint64_t esr, uint64_t elr, uint64_t far,
                 uint64_t isp) {
    (void)frame;
    printk("!!! kernel exception ESR=%llx ELR=%llx FAR=%llx SP=%llx\n",
           (unsigned long long)esr, (unsigned long long)elr,
           (unsigned long long)far, (unsigned long long)isp);
    arch_cpu_halt();
}

void arm64_irq_handler(trapframe_t *tf) {
    /* GICC_IAR carries the INTID in bits [9:0] and the SGI source CPU ID in
     * bits [12:10]; dispatch on the INTID and keep the raw value for the EOI
     * write (GICV2_ARCH Sec 4.4.4 and Sec 4.4.5). */
    uint32_t iar = arm64_gic_ack();
    uint32_t intid = iar & 0x3FFu;
    uint32_t cpu_idx = arch_cpu_index();
    if (cpu_idx < SMP_MAX_CPUS) {
        g_active_intid[cpu_idx] = iar;
    }
    if (intid == ARM64_GIC_PPI_CNTP) {
        arm64_timer_tick();
        arm64_gic_eoi(iar);
        /* Mirror the x86-64 timer dispatch: per-CPU tick account, wall clocks
         * on the BSP only, and the preemption check for the interrupted
         * thread. */
        cpu_local_t *cpu = smp_current_cpu();
        cpu->ticks++;
        if (cpu->cpu_index == 0u) {
            time_tick();
        }
        sched_tick(arch_tf_is_user(tf));
    } else if (intid == ARM64_SGI_RESCHED) {
        /* GIC-400 SGI reschedule IPI (GICV2_ARCH Sec 4.3.15): EOI first, then
         * force a reschedule of a preempted Ring 3 thread. */
        arm64_gic_eoi(iar);
        sched_resched_ipi(arch_tf_is_user(tf));
    } else if (intid == ARM64_SGI_TLB) {
        /* GIC-400 SGI TLB shootdown IPI: acknowledge the synchronous cross-CPU
         * flush protocol, then drop the SGI. */
        vmm_tlb_shootdown_handler();
        arm64_gic_eoi(iar);
    } else if (intid < ARM64_GIC_SPURIOUS_MIN) {
        /* GIC-400 SPIs dispatch through the portable IRQ-to-IPC pulse path. The
         * pulse delivery masks the line (arch_irq_mask_line) and issues the EOI
         * (arch_irq_eoi); the owning Ring 3 server re-enables the line through
         * SYS_INTR_UNMASK after it drains the device. */
        if (!intr_dispatch_irq(intid)) {
            /* No Ring 3 slot is attached to this enabled source. Park the line
             * so an unexpected source cannot storm the CPU. */
            arm64_gic_disable_irq(intid);
            arm64_gic_eoi(iar);
        }
    }
    /* Return-to-user boundary for interrupt frames: deliver any pending signal
     * by rewriting the parked EL0 frame. If the tick's schedule() switched
     * away, this check runs when the thread finally resumes. The check ignores
     * kernel frames, and spurious IDs skip the EOI path. */
    signal_deliver_check(tf);
}

void arch_timer_init(void) {
    arm64_timer_init();
}

uint64_t arch_irq_save_disable(void) {
    uint64_t daif;
    __asm__ volatile("mrs %0, daif\n\t"
                     "msr daifset, #0xF"
                     : "=r"(daif)
                     :
                     : "memory");
    return daif;
}

void arch_irq_restore(uint64_t flags) {
    __asm__ volatile("msr daif, %0" : : "r"(flags) : "memory");
}

void arch_irq_eoi(void) {
    uint32_t cpu_idx = arch_cpu_index();
    if (cpu_idx >= SMP_MAX_CPUS) {
        return;
    }
    uint32_t iar = g_active_intid[cpu_idx];
    if ((iar & 0x3FFu) < ARM64_GIC_SPURIOUS_MIN && iar != 0u) {
        arm64_gic_eoi(iar);
    }
}

/* GIC-400 interrupt line limits (GICV2_ARCH IHI 0048B.b Sec 2.2.1): INTID 0 to
 * 31 are SGIs and PPIs the kernel owns, and SPIs start at INTID 32. The
 * portable IRQ slots index by raw GIC INTID, so Ring 3 servers attach the
 * BCM2711 SPI INTIDs (for example UART0 SPI 121 -> INTID 153). */
#define ARM64_IRQ_MAX 256u
#define ARM64_IRQ_PPI_MAX 32u

uint32_t arch_irq_max(void) {
    return ARM64_IRQ_MAX;
}

int arch_irq_vector_to_line(uint64_t vec, uint32_t *irq_out) {
    if (vec >= ARM64_IRQ_MAX || vec < ARM64_IRQ_PPI_MAX) {
        return 0;
    }
    *irq_out = (uint32_t)vec;
    return 1;
}

void arch_irq_attach_line(uint32_t irq) {
    if (irq >= ARM64_IRQ_PPI_MAX && irq < ARM64_IRQ_MAX) {
        arm64_gic_enable_irq(irq);
    }
}

void arch_irq_mask_line(uint32_t irq) {
    if (irq >= ARM64_IRQ_PPI_MAX && irq < ARM64_IRQ_MAX) {
        arm64_gic_disable_irq(irq);
    }
}

void arch_irq_unmask_line(uint32_t irq) {
    if (irq >= ARM64_IRQ_PPI_MAX && irq < ARM64_IRQ_MAX) {
        arm64_gic_enable_irq(irq);
    }
}

void arch_trapframe_set_iopl(trapframe_t *tf, uint64_t level) {
    /* AArch64 has no x86 IOPL: the EL model separates privileges, so the
     * portable hook only records the level in the thread control block. */
    (void)tf;
    (void)level;
}

uint32_t arch_bsp_cpu_id(void) {
    return 0u;
}

uint32_t arch_pci_cfg_read32(uint8_t bus, uint8_t slot, uint8_t func,
                             uint8_t offset) {
    /* BCM2711 exposes no Ring 0 PCI configuration space in this port. */
    (void)bus;
    (void)slot;
    (void)func;
    (void)offset;
    return 0u;
}

void arch_pci_cfg_write32(uint8_t bus, uint8_t slot, uint8_t func,
                          uint8_t offset, uint32_t val) {
    (void)bus;
    (void)slot;
    (void)func;
    (void)offset;
    (void)val;
}

void arch_set_kernel_stack(uint64_t kstack_top) {
    /* The lower-EL ERET path in vectors.S loads this value into SP_EL1 so the
     * next Ring 3 exception builds its frame on the active kernel stack. */
    cpu_local_t *cpu = arch_get_cpu_local();
    if (cpu != NULL) {
        cpu->syscall_kstack = kstack_top;
    }
}

void arch_set_tls_base(uint64_t base) {
    __asm__ volatile("msr tpidr_el0, %0" : : "r"(base) : "memory");
}

uint64_t arch_entropy_hw_sample(void) {
    /* Cortex-A72 has no RNDR register: the Generic Timer counter is the
     * hardware entropy source for the kernel mixer (ARM_ARM D11). */
    return arm64_counter();
}

uint32_t arch_cpu_features(void) {
    return 0u;
}

size_t arch_fpu_state_size(void) {
    return ARM64_FPU_STATE_SIZE;
}

size_t arch_fpu_state_align(void) {
    return ARM64_FPU_STATE_ALIGN;
}

void arch_fpu_init_template(uint8_t *fpu_area) {
    /* A zeroed image matches the ARM reset default: q registers clear,
     * FPCR/FPSR with no trap or rounding overrides. */
    memset(fpu_area, 0, ARM64_FPU_STATE_SIZE);
}

void arch_fpu_save_current(uint8_t *fpu_area) {
    arm64_fpu_save(fpu_area);
}

void arch_fpu_restore_current(const uint8_t *fpu_area) {
    arm64_fpu_restore(fpu_area);
}

void arch_fpu_sanitize_user(uint8_t *fpu_area) {
    (void)fpu_area;
}

void arch_cpu_idle_wait(void) {
    /* Unmask IRQs around the wait so a pending reschedule IPI or timer tick can
     * deliver while the idle thread parks; the AP idle loop enters with DAIF
     * masked from the boot privilege drop (mirror of x86-64 sti/hlt/cli).
     */
    __asm__ volatile("msr daifclr, #2\n"
                     "wfi\n"
                     "msr daifset, #2"
                     :
                     :
                     : "memory");
}

void arch_cpu_halt(void) {
    __asm__ volatile("msr daifset, #0xf" ::: "memory");
    for (;;) {
        __asm__ volatile("wfi");
    }
}

static pcb_t *arm64_spawn_server(const char *name) {
    pcb_t *p = proc_spawn_bootfs(name, 100);
    if (!p) {
        printk("!!! system halted arm64 %s spawn failed\n", name);
        arch_cpu_halt();
    }
    return p;
}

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

static void arm64_userland_init_thread(uint64_t arg) {
    (void)arg;
    for (;;) {
        channel_t *name_svc = channel_get(1);
        if (name_svc != NULL && name_svc->owner_pid == 1u) {
            break;
        }
        sys_sched_yield();
    }
    printk("[OK] arm64 sysproc owns PID 1 and channel 1\n");

    /* BCM2711 UART0 (PL011) at 0xFE201000: GIC-400 SPI 121 -> INTID 153. */
    const char *tty_argv[] = {"ttyserv", "-p", "0xFE201000", "-i", "153"};
    pcb_t *tty =
        proc_spawn_bootfs_ex("ttyserv", tty_argv, 5, 105, CAP_SYS_INTR, 0);
    if (!tty) {
        printk("!!! system halted arm64 ttyserv spawn failed\n");
        arch_cpu_halt();
    }

    arm64_spawn_server("pipeserv");
    arm64_spawn_server("sockserv");
    if (!proc_spawn_bootfs_ex("vfsserv", NULL, 0, 100, 0, 1)) {
        printk("!!! system halted arm64 vfsserv spawn failed\n");
        arch_cpu_halt();
    }
    arm64_spawn_server("ipcserv");

    /* BCM2711 System Timer match 3 at 0xFE003000: SPI 67 -> INTID 99. */
    const char *rtc_argv[] = {"rtcdrv", "-i", "99"};
    pcb_t *drv =
        proc_spawn_bootfs_ex("rtcdrv", rtc_argv, 3, 100, CAP_SYS_INTR, 0);
    if (!drv) {
        printk("!!! system halted arm64 rtcdrv spawn failed\n");
        arch_cpu_halt();
    }

    /* BCM2711 EMMC2/SDHCI at 0xFE340000: GIC-400 SPI 126 -> INTID 158. */
    pcb_t *blk = proc_spawn_bootfs_ex("blkdrv", NULL, 0, 102, CAP_SYS_INTR, 0);
    if (!blk) {
        printk("!!! system halted arm64 blkdrv spawn failed\n");
        arch_cpu_halt();
    }

    /* BCM2711 DWC2 at 0xFE980000: GIC-400 SPI 73 -> INTID 105. */
    pcb_t *net = proc_spawn_bootfs_ex("netserv", NULL, 0, 101, CAP_SYS_INTR, 0);
    if (!net) {
        printk("!!! system halted arm64 netserv spawn failed\n");
        arch_cpu_halt();
    }

    if (kstrstr(arch_boot_cmdline(), "init=sh") != NULL) {
        printk("[OK] interactive boot mode (init=sh): spawning /boot/sh\n");
        arm64_spawn_server("sh");
        thread_exit_current(0);
    }

#ifndef MICROKERNEL_COVERAGE
    arm64_spawn_and_wait("el0test");
#endif
    arm64_spawn_and_wait("heaptest");
    arm64_spawn_and_wait("mathtest");
    arm64_spawn_and_wait("simdtest");
    arm64_spawn_and_wait("ipccli");
    arm64_spawn_and_wait("drvtest");
    arm64_spawn_and_wait("vfstest");
    arm64_spawn_and_wait("socktest");
    arm64_spawn_and_wait("usbtest");
    arm64_spawn_and_wait("smptest");
    arm64_spawn_and_wait("blktest");
    arm64_spawn_and_wait("ext2test");
    arm64_spawn_and_wait("nettest");
    arm64_spawn_and_wait("sshtest");
    arm64_spawn_and_wait("zlibtest");
    arm64_spawn_and_wait("openssltest");
    arm64_spawn_and_wait("tztest");
    arm64_spawn_and_wait("tartest");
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
    arm64_spawn_and_wait("dlsoctest");
    arm64_spawn_and_wait("dynlibctest");
    arm64_spawn_and_wait("lddtest");
    arm64_spawn_and_wait("shtest");
    arm64_spawn_and_wait("utilstest");
    arm64_spawn_and_wait("jobtest");
    arm64_spawn_and_wait("stresstest");
#ifdef MICROKERNEL_COVERAGE
    cov_dump_kernel();
    cov_emit_complete();
#endif
    thread_exit_current(0);
}

void arm64_boot_userland(void) {
    pcb_t *sysproc = proc_spawn_bootfs("sysproc", 110);
    if (!sysproc) {
        panic("arm64 boot: sysproc spawn failed");
    }
    sysproc->caps |= CAP_SYS_INTR;
    sched_activate();

    pcb_t *init_proc = kzalloc(sizeof(pcb_t));
    if (!init_proc) {
        panic("arm64 boot: out of kernel memory for init thread");
    }
    init_proc->pid = proc_alloc_pid();
    init_proc->pml4_phys = vmm_get_cr3();
    tcb_t *t = thread_create_embryo(init_proc, 80);
    if (!t) {
        panic("arm64 boot: init thread_create_embryo failed");
    }
    uint64_t kernel_rsp;
    (void)arch_thread_stack_init(
        t->kstack_top, (uint64_t)arm64_kthread_trampoline, &kernel_rsp);
    t->kernel_rsp = kernel_rsp;
    uint64_t *frame = (uint64_t *)kernel_rsp;
    frame[0] = (uint64_t)arm64_userland_init_thread;
    frame[1] = 0;
    sched_ready(t);
}
