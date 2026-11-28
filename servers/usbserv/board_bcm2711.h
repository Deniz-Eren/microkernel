/**
 * @file     board_bcm2711.h
 * @brief    BCM2711 board adapter interface for the DWC2 PIO core
 *
 * @details  This header declares the board adapter that attaches the DWC2
 * controller of the BCM2711 to the PIO core. The adapter maps the controller
 * MMIO window and names the controller interrupt line.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_IPC_0024 */

#pragma once

#include <stdint.h>
#include "dwc2.h"

/**
 * @brief Map the controller MMIO window and initialize the PIO core.
 * @return 0 on success, or -1 when the MMIO map fails.
 */
int dwc2_bcm2711_attach(struct dwc2_dev *dev);

/**
 * @brief Return the controller interrupt line number for the board.
 */
uint32_t dwc2_bcm2711_irq(void);
