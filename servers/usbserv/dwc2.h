/**
 * @file     dwc2.h
 * @brief    Hardware-agnostic DWC2 device-mode PIO core interface
 *
 * @details  This header defines the PIO core that drives a DWC2 controller in
 * device mode without DMA. The core performs register access through the
 * `dwc2_io` operations so a board adapter supplies the real MMIO window and a
 * test supplies a mock register file. The core dispatches interrupts and
 * moves EP0 packets through the FIFO. It forwards protocol events to the USB
 * chapter 9 and CDC-ACM engine ({need}`COMP_IPC_0024`, {need}`ADR_0061`).
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_IPC_0024 */

#pragma once

#include <stddef.h>
#include <stdint.h>
#include "usb.h"

/**
 * @brief Register access operations for one controller instance.
 */
struct dwc2_io {
    uint32_t (*read)(void *ctx, uint32_t offset);
    void (*write)(void *ctx, uint32_t offset, uint32_t value);
    void *ctx;
};

/**
 * @brief EP0 transfer stages the PIO core tracks between interrupts.
 */
enum dwc2_stage {
    DWC2_STAGE_IDLE = 0,
    DWC2_STAGE_SETUP = 1,
    DWC2_STAGE_IN_DATA = 2,
    DWC2_STAGE_OUT_DATA = 3,
    DWC2_STAGE_STATUS_IN = 4,
    DWC2_STAGE_STATUS_OUT = 5
};

/**
 * @brief PIO core state for one DWC2 controller in device mode.
 */
struct dwc2_dev {
    struct dwc2_io io;
    struct usb_ep0_ctx ep0;
    enum dwc2_stage stage;
    uint32_t programmed_address;
    uint8_t setup[8];
    uint8_t out_data[8];
    size_t out_len;
    uint8_t tx_data[128];
    size_t tx_len;
    size_t tx_sent;
    size_t tx_req_len;
};

/**
 * @brief Reset and configure the core for device-mode PIO operation.
 */
void dwc2_init(struct dwc2_dev *dev, const struct dwc2_io *io);

/**
 * @brief Dispatch one interrupt and return the handled `GINTSTS` bits.
 */
uint32_t dwc2_irq(struct dwc2_dev *dev);

/**
 * @brief Program the RX and EP0 TX FIFO partitions and enable interrupts.
 */
void dwc2_enable_interrupts(struct dwc2_dev *dev);
