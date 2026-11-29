/**
 * @file     gic.c
 * @brief    arm64 (BCM2711) GIC-400 interrupt controller bring-up
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0009 */

#include <stdint.h>
#include "arm64.h"

/* GIC-400 distributor registers (byte offsets from ARM64_GICD_BASE). */
#define GICD_CTLR 0x000u
#define GICD_TYPER 0x004u
#define GICD_ISENABLER 0x100u
#define GICD_ICENABLER 0x180u
#define GICD_ICPENDR 0x280u
#define GICD_IPRIORITYR 0x400u
#define GICD_ITARGETSR 0x800u
#define GICD_ICFGR 0xC00u

/* GIC-400 CPU interface registers (byte offsets from ARM64_GICC_BASE). */
#define GICC_CTLR 0x000u
#define GICC_PMR 0x004u
#define GICC_IAR 0x00Cu
#define GICC_EOIR 0x010u

void arm64_gic_init(void) {
    arm64_mmio_w32(ARM64_GICD_BASE + GICD_CTLR, 0u);

    /* Query GICD_TYPER.ITLinesNumber (32 lines per bank, max 32 banks). */
    uint32_t banks =
        (arm64_mmio_r32(ARM64_GICD_BASE + GICD_TYPER) & 0x1Fu) + 1u;
    if (banks > 32u) {
        banks = 32u;
    }
    uint32_t num_irqs = banks * 32u;

    /* Disable and clear pending for every implemented interrupt bank. */
    for (uint32_t i = 0; i < banks; i++) {
        arm64_mmio_w32(ARM64_GICD_BASE + GICD_ICENABLER + 4u * i, ~0u);
        arm64_mmio_w32(ARM64_GICD_BASE + GICD_ICPENDR + 4u * i, ~0u);
    }

    /* Route every shareable SPI (INTID 32..num_irqs-1) to core 0. */
    for (uint32_t i = 8; i < num_irqs / 4u; i++) {
        arm64_mmio_w32(ARM64_GICD_BASE + GICD_ITARGETSR + 4u * i, 0x01010101u);
        arm64_mmio_w32(ARM64_GICD_BASE + GICD_IPRIORITYR + 4u * i, 0xA0A0A0A0u);
    }
    arm64_mmio_w32(ARM64_GICD_BASE + GICD_IPRIORITYR + 4u * 7u,
                   0xA0A0A0A0u); /* PPI bank includes the CNTP line 30 */

    arm64_mmio_w32(ARM64_GICD_BASE + GICD_CTLR, 1u);

    arm64_mmio_w32(ARM64_GICC_BASE + GICC_PMR, 0xFFu);
    arm64_mmio_w32(ARM64_GICC_BASE + GICC_CTLR, 1u);
}

void arm64_gic_enable_irq(uint32_t intid) {
    arm64_mmio_w32(ARM64_GICD_BASE + GICD_ISENABLER + 4u * (intid / 32u),
                   1u << (intid % 32u));
}

void arm64_gic_disable_irq(uint32_t intid) {
    arm64_mmio_w32(ARM64_GICD_BASE + GICD_ICENABLER + 4u * (intid / 32u),
                   1u << (intid % 32u));
}

uint32_t arm64_gic_ack(void) {
    return arm64_mmio_r32(ARM64_GICC_BASE + GICC_IAR) & 0x3FFu;
}

void arm64_gic_eoi(uint32_t intid) {
    arm64_mmio_w32(ARM64_GICC_BASE + GICC_EOIR, intid & 0x3FFu);
}
