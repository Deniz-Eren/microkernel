/**
 * @file     arm64.h
 * @brief    arm64 (BCM2711) kernel-internal architecture interface
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: COMP_BOOT_0008 COMP_BOOT_0009 COMP_MEM_0006 */

#include <stddef.h>
#include <stdint.h>
#include <kernel/trapframe.h>

/* BCM2711 MMIO window (bus 0x7E000000 maps to 0xFE000000). */
#define ARM64_MMIO_BASE 0xFE000000ULL
#define ARM64_GICD_BASE 0xFF841000ULL
#define ARM64_GICC_BASE 0xFF842000ULL
#define ARM64_PL011_BASE 0xFE201000ULL

/* GIC-400 interrupt IDs used by the arm64 port. */
#define ARM64_GIC_SPURIOUS_MIN 1020u
#define ARM64_GIC_SPURIOUS_ID 1023u
#define ARM64_GIC_PPI_CNTP 30u

/* GIC-400 SGI INTIDs for the kernel IPIs (GICV2_ARCH Sec 4.3.15). SGIs 0 to 15
 * live in GICD bank 0 and stay permanently enabled. */
#define ARM64_SGI_RESCHED 1u
#define ARM64_SGI_TLB 2u

/* MAIR_EL1 attribute indices (ARM_ARM D19.2.88). */
#define ARM64_MAIR_ATTR_DEVICE 0u /* Attr0: Device-nGnRnE (0x00) */
#define ARM64_MAIR_ATTR_NORMAL 1u /* Attr1: Normal WB-RWA (0xFF) */

/* VMSAv8-64 stage 1 descriptor bits (ARM_ARM D5.3.3). */
#define ARM64_DESC_VALID (1ULL << 0)
#define ARM64_DESC_TABLE (1ULL << 1) /* table L0-L2, page L3 */
#define ARM64_DESC_ATTR_IDX_SHIFT 2
#define ARM64_DESC_AP_SHIFT 6
#define ARM64_DESC_AP_MASK (3ULL << 6)
#define ARM64_DESC_AP_RW_EL1 (0ULL << 6)
#define ARM64_DESC_AP_RW_ALL (1ULL << 6)
#define ARM64_DESC_AP_RO_EL1 (2ULL << 6)
#define ARM64_DESC_AP_RO_ALL (3ULL << 6)
#define ARM64_DESC_SH_SHIFT 8
#define ARM64_DESC_SH_INNER (3ULL << 8)
#define ARM64_DESC_AF (1ULL << 10)
#define ARM64_DESC_PXN (1ULL << 53)
#define ARM64_DESC_UXN (1ULL << 54)
/* Stage 1 descriptors reserve bits [58:55] for software use. */
#define ARM64_DESC_SW_COW (1ULL << 55)
#define ARM64_DESC_SW_SHARED (1ULL << 56)
#define ARM64_DESC_SW_LOCKED (1ULL << 57)
#define ARM64_DESC_ADDR_MASK 0x0000FFFFFFFFF000ULL /* OA bits [47:12] */

static inline uint32_t arm64_mmio_r32(uint64_t addr) {
    return *(volatile uint32_t *)(uintptr_t)addr;
}

static inline void arm64_mmio_w32(uint64_t addr, uint32_t value) {
    *(volatile uint32_t *)(uintptr_t)addr = value;
}

static inline uint64_t arm64_counter(void) {
    uint64_t value;
    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(value));
    return value;
}

static inline void arm64_irq_enable(void) {
    __asm__ volatile("msr daifclr, #2" ::: "memory");
}

/* vectors.S: EL1 exception vector table. */
extern const uint8_t arm64_vectors[];

/* vectors.S: shared Ring 3 resume path; sp points at the trapframe. */
void arm64_eret_user(void);

/* switch.S: NEON/FP image save/restore (q0..q31 + fpcr/fpsr, 528 bytes) and EL1
 * kernel-thread trampoline. */
void arm64_fpu_save(uint8_t *area);
void arm64_fpu_restore(const uint8_t *area);
void arm64_kthread_trampoline(void);

/* arch.c: spawn PID 1 sysproc, Ring 3 servers, and either /boot/sh (init=sh) or
 * the Ring 3 verification suite. */
void arm64_boot_userland(void);

/* boot.S: boot page-table builder and MMU enable primitive (identity-linked
 * boot code; not called from C). */

/* dtb.c: flattened device tree RAM discovery. Call arm64_dtb_init once the MMU
 * is up; the blob is read through the higher-half direct map. */
void arm64_dtb_init(uint64_t dtb_phys);
int arm64_dtb_present(void);

/* dtb.c: one entry per /cpus device_type "cpu" node with a cpu-release-addr
 * hold address (spin-table release method). hw_id is the MPIDR Aff0 value. */
typedef struct {
    uint32_t hw_id;
    uint64_t release_addr;
} dtb_cpu_t;
const dtb_cpu_t *arm64_dtb_cpus(size_t *count);

/* boot.S: secondary core entry; the BSP writes this identity-linked address
 * into the DTB cpu-release-addr hold address to release a parked core. */
extern const uint8_t arm64_ap_entry[];

/* smp.c: per-core C entry; boot.S jumps here with the MMU on and x0 = Aff0. */
void arm64_ap_main(uint64_t hw_id) __attribute__((noreturn));

/* arch.c: per-core EL1 state (VBAR_EL1, FP/SIMD access, EL0 cache maintenance).
 * arch_cpu_init() and every AP bring-up path call it. */
void arm64_cpu_percore_init(void);

/* arch.c: recoverable synchronous exception dispatcher. Returns 0 to retry the
 * faulting instruction and 1 to skip it; fatal faults never return. */
int arm64_sync_handler(const trapframe_t *tf);
void arm64_lower_sync_handler(trapframe_t *tf);

/* gic.c */
void arm64_gic_init(void);
void arm64_gic_init_ap(void);
void arm64_gic_send_sgi(uint32_t sgi_id, uint32_t filter, uint32_t target_mask);
void arm64_gic_enable_irq(uint32_t intid);
void arm64_gic_disable_irq(uint32_t intid);
uint32_t arm64_gic_ack(void);
void arm64_gic_eoi(uint32_t intid);

/* timer.c */
void arm64_timer_init(void);
void arm64_timer_tick(void);
uint64_t arm64_timer_ticks(void);

/* watchdog.c: BCM2711 PM hardware watchdog (0xFE100000, Device-nGnRnE). boot.S
 * arms the watchdog in the first _start instructions; kick() refreshes the
 * full-reset window (a zero or oversized seconds value takes the maximum 15 s
 * window). reboot_now() programs a two-tick window and never returns. */
void arm64_watchdog_kick(uint32_t seconds);
void arm64_watchdog_reboot_now(void) __attribute__((noreturn));

/* arch.c */
void arm64_fatal(const void *frame, uint64_t esr, uint64_t elr, uint64_t far,
                 uint64_t isp) __attribute__((noreturn));
void arm64_irq_handler(trapframe_t *tf);
