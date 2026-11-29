/**
 * @file     board_bcm2711.c
 * @brief    BCM2711 board adapter for the Ring 3 DWC2 PIO core
 *
 * @details  The adapter maps the DWC2 controller MMIO window at `0xFE980000`
 * through the `CAP_SYS_INTR` `VMMapMMIO` mechanism and supplies the register
 * access operations to the PIO core. It also names the controller interrupt
 * line. The module contains no protocol logic and no hardware knowledge
 * beyond the board constants ({need}`ADR_0061`, {need}`ADR_0024`).
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_IPC_0024 */

#include <stdint.h>
#include <sys/intr.h>
#include "board_bcm2711.h"

#define DWC2_BCM2711_BASE 0xFE980000ull
#define DWC2_BCM2711_SIZE 0x10000ull
/* BCM2711 USB DWC2 uses GIC-400 SPI 73 -> INTID 32 + 73 = 105. */
#define DWC2_BCM2711_GIC_INTID (32u + 73u)

static volatile uint32_t *g_dwc2_mmio;

static uint32_t dwc2_bcm2711_read(void *ctx, uint32_t offset) {
    (void)ctx;
    return g_dwc2_mmio[offset >> 2];
}

static void dwc2_bcm2711_write(void *ctx, uint32_t offset, uint32_t value) {
    (void)ctx;
    g_dwc2_mmio[offset >> 2] = value;
}

int dwc2_bcm2711_attach(struct dwc2_dev *dev) {
    long va = VMMapMMIO(DWC2_BCM2711_BASE, DWC2_BCM2711_SIZE, 0u);
    if (va < 0) {
        return -1;
    }
    g_dwc2_mmio = (volatile uint32_t *)(uintptr_t)va;
    struct dwc2_io io = {dwc2_bcm2711_read, dwc2_bcm2711_write, NULL};
    dwc2_init(dev, &io);
    return 0;
}

uint32_t dwc2_bcm2711_irq(void) {
    return DWC2_BCM2711_GIC_INTID;
}
