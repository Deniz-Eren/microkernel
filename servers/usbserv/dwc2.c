/**
 * @file     dwc2.c
 * @brief    DWC2 device-mode PIO core with EP0 packet input and output
 *
 * @details  The module initializes a DWC2 controller for device-mode PIO
 * operation, partitions the RX and EP0 TX FIFOs, and dispatches interrupts.
 * It moves EP0 packets through the FIFO in 32-bit words (including multi-packet
 * control IN transfers larger than 64 bytes) and forwards protocol events to
 * the USB chapter 9 and CDC-ACM engine. The module performs no hardware access
 * of its own and drives the controller through `dwc2_io`.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_IPC_0024 */

#include "usb.h"
#include "dwc2_regs.h"
#include "dwc2.h"

/* need:: ICD_IPC_0019 */

#define DWC2_RX_FIFO_WORDS 64u
#define DWC2_EP0_TX_FIFO_WORDS 32u
#define DWC2_EP0_TX_FIFO_ADDR 64u
#define DWC2_SETUP_BUDGET (DWC2_SETUP_SIZE * 3u)
#define DWC2_EP0_MAX_PACKET 64u

static void copy_bytes(uint8_t *dst, const uint8_t *src, size_t n) {
    size_t i;
    for (i = 0u; i < n; i++) {
        dst[i] = src[i];
    }
}

static uint32_t rd(const struct dwc2_dev *dev, uint32_t offset) {
    return dev->io.read(dev->io.ctx, offset);
}

static void wr(struct dwc2_dev *dev, uint32_t offset, uint32_t value) {
    dev->io.write(dev->io.ctx, offset, value);
}

static void fifo_write_word(struct dwc2_dev *dev, uint32_t word) {
    wr(dev, DWC2_DFIFO0, word);
}

static uint32_t fifo_read_word(struct dwc2_dev *dev) {
    return rd(dev, DWC2_DFIFO0);
}

static void core_soft_reset(struct dwc2_dev *dev) {
    wr(dev, DWC2_GRSTCTL, DWC2_GRSTCTL_CSFTRST);
    while ((rd(dev, DWC2_GRSTCTL) & DWC2_GRSTCTL_CSFTRST) != 0u) {
        /* Wait for core soft reset to self-clear. */
    }
    while ((rd(dev, DWC2_GRSTCTL) & DWC2_GRSTCTL_AHBIDL) == 0u) {
        /* Wait until the AHB master idles after the core reset. */
    }
    wr(dev, DWC2_GRSTCTL,
       DWC2_GRSTCTL_RXFFLSH | DWC2_GRSTCTL_TXFFLSH | DWC2_GRSTCTL_TXFNUM_ALL);
    while ((rd(dev, DWC2_GRSTCTL) &
            (DWC2_GRSTCTL_RXFFLSH | DWC2_GRSTCTL_TXFFLSH)) != 0u) {
        /* Wait for FIFO flushes to self-clear. */
    }
}

static void fifo_partition(struct dwc2_dev *dev) {
    wr(dev, DWC2_GRXFSIZ, DWC2_RX_FIFO_WORDS);
    wr(dev, DWC2_GNPTXFSIZ,
       (DWC2_EP0_TX_FIFO_WORDS << 16) | DWC2_EP0_TX_FIFO_ADDR);
}

static void program_dev_addr(struct dwc2_dev *dev, uint8_t addr) {
    if ((uint32_t)addr == dev->programmed_address) {
        return;
    }
    uint32_t dcfg = rd(dev, DWC2_DCFG);
    dcfg = (dcfg & ~DWC2_DCFG_DEVADDR_MASK) |
           ((uint32_t)addr << DWC2_DCFG_DEVADDR_SHIFT);
    wr(dev, DWC2_DCFG, dcfg);
    dev->programmed_address = addr;
}

static void ep0_out_arm_setup(struct dwc2_dev *dev) {
    wr(dev, DWC2_DOEPTSIZ0,
       DWC2_DOEPTSIZ0_SUPCNT3 | DWC2_EPTSIZ_PKTCNT | DWC2_SETUP_BUDGET);
    wr(dev, DWC2_DOEPCTL0,
       DWC2_EPCTL_USBACTEP | DWC2_EPCTL_CNAK | DWC2_EPCTL_EPENA);
}

static void ep0_out_arm_status(struct dwc2_dev *dev) {
    wr(dev, DWC2_DOEPTSIZ0, DWC2_EPTSIZ_PKTCNT);
    wr(dev, DWC2_DOEPCTL0,
       DWC2_EPCTL_USBACTEP | DWC2_EPCTL_CNAK | DWC2_EPCTL_EPENA);
}

static void ep0_out_arm_data(struct dwc2_dev *dev, size_t len) {
    wr(dev, DWC2_DOEPTSIZ0, DWC2_EPTSIZ_PKTCNT | (uint32_t)len);
    wr(dev, DWC2_DOEPCTL0,
       DWC2_EPCTL_USBACTEP | DWC2_EPCTL_CNAK | DWC2_EPCTL_EPENA);
}

static void ep0_in_arm(struct dwc2_dev *dev, size_t len) {
    wr(dev, DWC2_DIEPTSIZ0, DWC2_EPTSIZ_PKTCNT | (uint32_t)len);
    wr(dev, DWC2_DIEPCTL0,
       DWC2_EPCTL_USBACTEP | DWC2_EPCTL_CNAK | DWC2_EPCTL_EPENA);
}

static void ep0_in_send(struct dwc2_dev *dev, const uint8_t *data, size_t len) {
    uint32_t word = 0u;
    size_t i;
    /* Synopsys DWC2 PIO requires DIEPTSIZ0 and DIEPCTL0.EPENA before pushing
     * payload words into the TX FIFO. */
    ep0_in_arm(dev, len);
    for (i = 0u; i < len; i++) {
        word |= (uint32_t)data[i] << (8u * (i & 3u));
        if ((i & 3u) == 3u || i + 1u == len) {
            fifo_write_word(dev, word);
            word = 0u;
        }
    }
}

static void ep0_in_send_next(struct dwc2_dev *dev) {
    size_t remain = dev->tx_len - dev->tx_sent;
    size_t chunk =
        (remain > DWC2_EP0_MAX_PACKET) ? DWC2_EP0_MAX_PACKET : remain;
    ep0_in_send(dev, dev->tx_data + dev->tx_sent, chunk);
    dev->tx_sent += chunk;
}

static void ep0_stall(struct dwc2_dev *dev) {
    wr(dev, DWC2_DIEPCTL0, DWC2_EPCTL_USBACTEP | DWC2_EPCTL_STALL);
    wr(dev, DWC2_DOEPCTL0, DWC2_EPCTL_USBACTEP | DWC2_EPCTL_STALL);
}

static void handle_setup(struct dwc2_dev *dev) {
    struct usb_setup_packet req;
    const uint8_t *data = NULL;
    size_t len = 0u;
    enum usb_ep0_action action;

    copy_bytes((uint8_t *)&req, dev->setup, sizeof(req));
    action = usb_ep0_on_setup(&dev->ep0, &req, &data, &len);
    switch (action) {
    case USB_EP0_TX:
        if (len > sizeof(dev->tx_data)) {
            len = sizeof(dev->tx_data);
        }
        copy_bytes(dev->tx_data, data, len);
        dev->tx_len = len;
        dev->tx_sent = 0u;
        dev->tx_req_len = req.wLength;
        ep0_in_send_next(dev);
        dev->stage = DWC2_STAGE_IN_DATA;
        break;
    case USB_EP0_RX:
        dev->out_len =
            (len <= sizeof(dev->out_data)) ? len : sizeof(dev->out_data);
        ep0_out_arm_data(dev, dev->out_len);
        dev->stage = DWC2_STAGE_OUT_DATA;
        break;
    case USB_EP0_STATUS:
        if (dev->ep0.pending_address != 0u &&
            dev->ep0.state == USB_EP0_DEFAULT) {
            /* DWC2 hardware uses address 0 for the pending STATUS IN ZLP and
             * activates the new DCFG.DevAddr upon handshake completion. */
            program_dev_addr(dev, dev->ep0.pending_address);
        }
        ep0_in_arm(dev, 0u);
        dev->stage = DWC2_STAGE_STATUS_IN;
        break;
    case USB_EP0_STALL:
    default:
        ep0_stall(dev);
        ep0_out_arm_setup(dev);
        dev->stage = DWC2_STAGE_IDLE;
        break;
    }
}

static void handle_rx_level(struct dwc2_dev *dev) {
    while ((rd(dev, DWC2_GINTSTS) & DWC2_GINTSTS_RXFLVL) != 0u) {
        uint32_t status = rd(dev, DWC2_GRXSTSP);
        uint32_t pktsts =
            (status & DWC2_GRXSTSP_PKTSTS_MASK) >> DWC2_GRXSTSP_PKTSTS_SHIFT;
        uint32_t bcnt =
            (status & DWC2_GRXSTSP_BCNT_MASK) >> DWC2_GRXSTSP_BCNT_SHIFT;
        if (pktsts == 0u) {
            break;
        }
        if (pktsts == DWC2_PKTSTS_SETUP_DATA && bcnt == DWC2_SETUP_SIZE) {
            uint32_t *words = (uint32_t *)(void *)dev->setup;
            words[0] = fifo_read_word(dev);
            words[1] = fifo_read_word(dev);
            dev->stage = DWC2_STAGE_SETUP;
        } else if (pktsts == DWC2_PKTSTS_OUT_DATA && bcnt > 0u &&
                   bcnt <= sizeof(dev->out_data) &&
                   dev->stage == DWC2_STAGE_OUT_DATA) {
            size_t i;
            uint32_t word = 0u;
            for (i = 0u; i < bcnt; i++) {
                if ((i & 3u) == 0u) {
                    word = fifo_read_word(dev);
                }
                dev->out_data[i] = (uint8_t)(word >> (8u * (i & 3u)));
            }
            dev->out_len = bcnt;
        } else if (pktsts == DWC2_PKTSTS_SETUP_COMP ||
                   pktsts == DWC2_PKTSTS_OUT_COMP) {
            if (pktsts == DWC2_PKTSTS_SETUP_COMP &&
                dev->stage == DWC2_STAGE_SETUP) {
                dev->stage = DWC2_STAGE_IDLE;
                handle_setup(dev);
            }
        }
    }
}

static void handle_in_ep(struct dwc2_dev *dev) {
    uint32_t flags = rd(dev, DWC2_DIEPINT0);
    wr(dev, DWC2_DIEPINT0, flags);
    if ((flags & DWC2_DIEPMSK_XFERCOMPL) == 0u) {
        return;
    }
    if (dev->stage == DWC2_STAGE_IN_DATA) {
        if (dev->tx_sent < dev->tx_len) {
            ep0_in_send_next(dev);
            return;
        }
        if (dev->tx_len > 0u && (dev->tx_len % DWC2_EP0_MAX_PACKET) == 0u &&
            dev->tx_len < dev->tx_req_len) {
            dev->tx_req_len = dev->tx_len;
            ep0_in_arm(dev, 0u);
            return;
        }
        (void)usb_ep0_on_status(&dev->ep0);
        /* The status stage of a control read runs in the OUT direction. */
        ep0_out_arm_status(dev);
        dev->stage = DWC2_STAGE_STATUS_OUT;
    } else if (dev->stage == DWC2_STAGE_STATUS_IN) {
        /* Commit the pending address and configuration state transition. */
        (void)usb_ep0_on_status(&dev->ep0);
        program_dev_addr(dev, dev->ep0.address);
        ep0_out_arm_setup(dev);
        dev->stage = DWC2_STAGE_IDLE;
    }
}

static void handle_out_ep(struct dwc2_dev *dev) {
    uint32_t flags = rd(dev, DWC2_DOEPINT0);
    wr(dev, DWC2_DOEPINT0, flags);
    if ((flags & DWC2_DOEPMSK_SETUP) != 0u) {
        ep0_out_arm_setup(dev);
        dev->stage = DWC2_STAGE_IDLE;
        return;
    }
    if ((flags & DWC2_DOEPMSK_XFERCOMPL) == 0u) {
        return;
    }
    if (dev->stage == DWC2_STAGE_OUT_DATA) {
        enum usb_ep0_action action =
            usb_ep0_on_data_out(&dev->ep0, dev->out_data, dev->out_len);
        if (action == USB_EP0_STATUS) {
            ep0_in_arm(dev, 0u);
            dev->stage = DWC2_STAGE_STATUS_IN;
        } else {
            ep0_stall(dev);
            ep0_out_arm_setup(dev);
            dev->stage = DWC2_STAGE_IDLE;
        }
    } else if (dev->stage == DWC2_STAGE_STATUS_OUT) {
        ep0_out_arm_setup(dev);
        dev->stage = DWC2_STAGE_IDLE;
    }
}

static void handle_bus_reset(struct dwc2_dev *dev) {
    usb_ep0_init(&dev->ep0);
    dev->programmed_address = 0u;
    dev->stage = DWC2_STAGE_IDLE;
    dev->tx_len = 0u;
    dev->tx_sent = 0u;
    dev->tx_req_len = 0u;
    wr(dev, DWC2_DCFG, 0u);
    ep0_out_arm_setup(dev);
}

static void handle_enum_done(struct dwc2_dev *dev) {
    (void)rd(dev, DWC2_DSTS);
    /* EP0 MPS bits [1:0] = 0 selects 64-byte max packet size. */
    wr(dev, DWC2_DIEPCTL0, DWC2_EPCTL_USBACTEP);
    ep0_out_arm_setup(dev);
}

void dwc2_enable_interrupts(struct dwc2_dev *dev) {
    fifo_partition(dev);
    wr(dev, DWC2_DIEPMSK, DWC2_DIEPMSK_XFERCOMPL);
    wr(dev, DWC2_DOEPMSK, DWC2_DOEPMSK_XFERCOMPL | DWC2_DOEPMSK_SETUP);
    wr(dev, DWC2_DAINTMSK, (1u << 0) | (1u << 16));
    wr(dev, DWC2_GINTMSK,
       DWC2_GINTSTS_RXFLVL | DWC2_GINTSTS_USBRST | DWC2_GINTSTS_ENUMDONE |
           DWC2_GINTSTS_INEP | DWC2_GINTSTS_OEP);
    wr(dev, DWC2_GAHBCFG, DWC2_GAHBCFG_GINTMSK);
    wr(dev, DWC2_DCFG, 0u);
    wr(dev, DWC2_DCTL, 0u);
    ep0_out_arm_setup(dev);
    dev->stage = DWC2_STAGE_IDLE;
}

void dwc2_init(struct dwc2_dev *dev, const struct dwc2_io *io) {
    dev->io = *io;
    usb_ep0_init(&dev->ep0);
    dev->stage = DWC2_STAGE_IDLE;
    dev->programmed_address = 0u;
    dev->out_len = 0u;
    dev->tx_len = 0u;
    dev->tx_sent = 0u;
    dev->tx_req_len = 0u;
    wr(dev, DWC2_GUSBCFG, DWC2_GUSBCFG_TRDT_HS | DWC2_GUSBCFG_FDMOD);
    core_soft_reset(dev);
    wr(dev, DWC2_GUSBCFG, DWC2_GUSBCFG_TRDT_HS | DWC2_GUSBCFG_FDMOD);
    dwc2_enable_interrupts(dev);
}

uint32_t dwc2_irq(struct dwc2_dev *dev) {
    uint32_t flags = rd(dev, DWC2_GINTSTS) & rd(dev, DWC2_GINTMSK);
    if (flags == 0u) {
        return 0u;
    }
    if ((flags & DWC2_GINTSTS_USBRST) != 0u) {
        wr(dev, DWC2_GINTSTS, DWC2_GINTSTS_USBRST);
        handle_bus_reset(dev);
    }
    if ((flags & DWC2_GINTSTS_ENUMDONE) != 0u) {
        wr(dev, DWC2_GINTSTS, DWC2_GINTSTS_ENUMDONE);
        handle_enum_done(dev);
    }
    if ((flags & DWC2_GINTSTS_RXFLVL) != 0u) {
        handle_rx_level(dev);
    }
    if ((flags & DWC2_GINTSTS_INEP) != 0u) {
        handle_in_ep(dev);
    }
    if ((flags & DWC2_GINTSTS_OEP) != 0u) {
        handle_out_ep(dev);
    }
    return flags;
}
