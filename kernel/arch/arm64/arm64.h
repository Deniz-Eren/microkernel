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

#include <stdint.h>

/* BCM2711 MMIO window (bus 0x7E000000 maps to 0xFE000000). */
#define ARM64_MMIO_BASE 0xFE000000ULL
#define ARM64_GICD_BASE 0xFF841000ULL
#define ARM64_GICC_BASE 0xFF842000ULL
#define ARM64_PL011_BASE 0xFE201000ULL

/* GIC-400 interrupt IDs used by the arm64 port. */
#define ARM64_GIC_SPURIOUS_ID 1023u
#define ARM64_GIC_PPI_CNTP 30u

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

/* vectors.S: EL1 exception vector table and MMU enable primitive. */
extern const uint8_t arm64_vectors[];
void arm64_mmu_enable(uint64_t ttbr0, uint64_t ttbr1, uint64_t tcr,
                      uint64_t mair);

/* mmu.c */
void arm64_mmu_init(void);

/* dtb.c: flattened device tree RAM discovery. Call arm64_dtb_init before the
 * MMU is enabled so the blob stays readable at its physical address. */
void arm64_dtb_init(uint64_t dtb_phys);
int arm64_dtb_present(void);

/* gic.c */
void arm64_gic_init(void);
void arm64_gic_enable_irq(uint32_t intid);
void arm64_gic_disable_irq(uint32_t intid);
uint32_t arm64_gic_ack(void);
void arm64_gic_eoi(uint32_t intid);

/* timer.c */
void arm64_timer_init(void);
void arm64_timer_tick(void);
uint64_t arm64_timer_ticks(void);

/* arch.c */
void arm64_fatal(const void *frame, uint64_t esr, uint64_t elr, uint64_t far,
                 uint64_t isp) __attribute__((noreturn));
void arm64_irq_handler(const void *frame);
