/**
 * @file     dwc2_host.h
 * @brief    Ring 3 DWC2 host-mode PIO/DMA core interface for BCM2711
 *
 * @details  This header defines the host-mode core that drives the BCM2711
 * DWC2 OTG controller (`BCM2711_PERIPH` Ch. 13, base `0xFE980000`) as a USB
 * host. The core programs host channels for control and bulk transfers and
 * moves packet data through one DMA buffer per channel. It verifies every
 * register offset and bit position against the Synopsys DWC_otg host register
 * map cited by `BCM2711_PERIPH` ({need}`COMP_IPC_0018`, {need}`ADR_0024`).
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: COMP_IPC_0018 */

#include <stddef.h>
#include <stdint.h>

#define DWC2_CONTROL_EP 0u
#define DWC2_EPTYPE_CONTROL 0u
#define DWC2_EPTYPE_BULK 2u

#define DWC2_PID_DATA0 0u
#define DWC2_PID_DATA1 2u
#define DWC2_PID_SETUP 3u

#define DWC2_XFER_OK 0
#define DWC2_XFER_STALL (-1)
#define DWC2_XFER_NAK (-2)
#define DWC2_XFER_ERROR (-3)
#define DWC2_XFER_TIMEOUT (-4)
#define DWC2_XFER_NO_DEVICE (-5)

/**
 * @brief One host channel with its DMA buffer.
 */
typedef struct {
    volatile uint32_t *regs;
    uint8_t *buf_va;
    uint64_t buf_phys;
    uint32_t buf_len;
    uint32_t next_pid;
    uint32_t programmed_len;
} dwc2_chan_t;

/**
 * @brief DWC2 host controller state.
 */
typedef struct {
    volatile uint32_t *regs;
    uint64_t mmio_phys;
    uintptr_t mmio_map_va;
    uint32_t intid;
    int port_enabled;
    uint32_t port_speed;
    uint32_t ep0_mps;
    uint32_t bulk_mps;
    dwc2_chan_t chan[3];
} dwc2_host_t;

/**
 * @brief Ensure posted DWC2 MMIO writes reach the peripheral before unmasking
 *        GIC-400 SPI 73 (`BCM2711_PERIPH` Sec. 1.3).
 */
void dwc2_sync_irq(dwc2_host_t *h, uint8_t chan);

/**
 * @brief Disable controller interrupts and unmap the MMIO window.
 */
void dwc2_host_deinit(dwc2_host_t *h);

/**
 * @brief Map the controller window, reset the core, and enable the port.
 *
 * @details The caller receives a controller with a connected and enabled
 * full- or high-speed device on the root port. The function returns 0 on
 * success and -1 when the MMIO map, the DMA buffers, or the port bring-up fail.
 */
int dwc2_host_init(dwc2_host_t *h, uint64_t mmio_phys, uint32_t intid,
                   uint64_t dma_phys, uint8_t *dma_va, uint32_t dma_len);

/**
 * @brief Run one control transfer (setup, optional data, status stage).
 *
 * @param h Host controller state.
 * @param addr Device address.
 * @param setup Eight-byte setup packet.
 * @param data Data buffer for IN data stages; ignored for zero-length stages.
 * @param len Setup wLength (buffer capacity for IN stages).
 * @param act_len Received byte count for IN stages; may be NULL.
 */
int dwc2_ctrl_xfer(dwc2_host_t *h, uint8_t addr, const uint8_t setup[8],
                   uint8_t *data, uint16_t len, uint16_t *act_len);

/**
 * @brief Run one bulk OUT transfer and return DWC2_XFER_* status.
 */
int dwc2_bulk_out(dwc2_host_t *h, uint8_t addr, uint8_t ep, const uint8_t *data,
                  uint32_t len);

/**
 * @brief Run one bulk IN transfer and return DWC2_XFER_* status.
 *
 * @param act_len Receives the transferred byte count; never NULL.
 */
int dwc2_bulk_in(dwc2_host_t *h, uint8_t addr, uint8_t ep, uint8_t *data,
                 uint32_t len, uint32_t *act_len);

/**
 * @brief Arm one bulk IN channel without waiting for completion.
 *
 * @details The channel stays enabled and raises a channel halt interrupt on
 * completion, error, or stall. The interrupt handler drains the buffer and
 * calls dwc2_arm_bulk_in again.
 */
void dwc2_arm_bulk_in(dwc2_host_t *h, uint8_t chan, uint8_t addr, uint8_t ep);

/**
 * @brief Poll one armed channel and drain it on completion.
 *
 * @details Returns 1 when the channel completed and @p act_len holds the
 * received byte count, 0 when the channel is still busy, and a negative
 * DWC2_XFER_* status on stall or error.
 */
int dwc2_poll_bulk_in(dwc2_host_t *h, uint8_t chan, uint32_t *act_len);
