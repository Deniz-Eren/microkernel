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
#define GICD_SGIR 0xF00u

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
    }
    /* Every kernel-owned INTID (SGIs 0..15, PPIs 16..31, SPIs) runs at the same
     * mid priority; the SGI and PPI registers are banked per core. */
    for (uint32_t i = 0; i < num_irqs / 4u; i++) {
        arm64_mmio_w32(ARM64_GICD_BASE + GICD_IPRIORITYR + 4u * i, 0xA0A0A0A0u);
    }

    arm64_mmio_w32(ARM64_GICD_BASE + GICD_CTLR, 1u);

    arm64_gic_init_ap();
}

void arm64_gic_init_ap(void) {
    /* Clear banked PPI enables and pending state on this core (GICV2_ARCH Sec
     * 4.3.6 and 4.3.8) so firmware-armed lines do not fire before drivers
     * unmask them; SGIs 0..15 stay permanently enabled on GIC-400. */
    arm64_mmio_w32(ARM64_GICD_BASE + GICD_ICENABLER, 0xFFFF0000u);
    arm64_mmio_w32(ARM64_GICD_BASE + GICD_ICPENDR, ~0u);
    /* Banked SGI and PPI priority registers of this core (GICV2_ARCH Sec
     * 4.3.11): reset defaults are 0, so program the kernel priority before the
     * interface enables. */
    for (uint32_t i = 0; i < 8u; i++) {
        arm64_mmio_w32(ARM64_GICD_BASE + GICD_IPRIORITYR + 4u * i, 0xA0A0A0A0u);
    }
    arm64_mmio_w32(ARM64_GICC_BASE + GICC_PMR, 0xFFu);
    arm64_mmio_w32(ARM64_GICC_BASE + GICC_CTLR, 1u);
}

void arm64_gic_send_sgi(uint32_t sgi_id, uint32_t filter,
                        uint32_t target_mask) {
    /* GICD_SGIR (GICV2_ARCH Sec 4.3.15): TargetListFilter bits [25:24],
     * CPUTargetList bits [23:16], SGIINTID bits [3:0]. Filter 0b00 sends to the
     * interfaces in CPUTargetList, 0b01 to every interface except the
     * requester. On BCM2711 the interface number equals the core MPIDR Aff0
     * value, which arch_cpu_hw_id() returns. Ensure prior Normal-memory writes
     * are observable across the Inner Shareable domain before raising the SGI.
     */
    uint32_t val = ((filter & 0x3u) << 24) | ((target_mask & 0xFFu) << 16) |
                   (sgi_id & 0xFu);
    __asm__ volatile("dsb ishst" ::: "memory");
    arm64_mmio_w32(ARM64_GICD_BASE + GICD_SGIR, val);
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
    /* GICC_IAR (GICV2_ARCH Sec 4.4.4): INTID in bits [9:0] and, for SGIs, the
     * source processor ID in bits [12:10]. GICC_EOIR needs the value unchanged,
     * so the raw 13-bit field is returned. */
    return arm64_mmio_r32(ARM64_GICC_BASE + GICC_IAR) & 0x1FFFu;
}

void arm64_gic_eoi(uint32_t iar) {
    /* GICC_EOIR (GICV2_ARCH Sec 4.4.5) drops the running priority and
     * deactivates the interrupt. SGI writes must keep the source CPU ID bits
     * [12:10] from the matching GICC_IAR read, or the priority drop never
     * completes and the interface stops delivering lower-priority interrupts.
     */
    arm64_mmio_w32(ARM64_GICC_BASE + GICC_EOIR, iar & 0x1FFFu);
}
