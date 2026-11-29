/**
 * @file     test_usb.c
 * @brief    USB 2.0 and CDC-ACM protocol state machine verification test
 *
 * @details  The test runs as a host binary (CTest usb.host) and as a Ring 3
 * QEMU test (usbtest). It verifies the descriptor tables, the EP0 enumeration
 * state changes, CDC-ACM line coding, and the TX/RX ring buffers. It links only
 * the Ring 3 USB module, which performs no hardware access.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: VER_IPC_0015 */
/* need:: VER_IPC_0016 */

#include <stdio.h>
#include <string.h>
#include <usb.h>
#include "dwc2.h"
#include "dwc2_regs.h"

static int g_failures;

#define CHECK(cond)                                                            \
    do {                                                                       \
        if (!(cond)) {                                                         \
            printf("[usbtest] FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);    \
            g_failures++;                                                      \
        }                                                                      \
    } while (0)

static void test_descriptors(void) {
    size_t len = 0u;
    const uint8_t *dev = usb_device_descriptor(&len);
    CHECK(dev != NULL);
    if (dev == NULL) {
        return;
    }
    CHECK(len == USB_DEVICE_DESCRIPTOR_SIZE);
    CHECK(dev[0] == USB_DEVICE_DESCRIPTOR_SIZE);
    CHECK(dev[1] == USB_DESC_DEVICE);
    CHECK(dev[4] == 0x02u); /* class: Communications */

    const uint8_t *cfg = usb_configuration_descriptor(&len);
    CHECK(cfg != NULL);
    if (cfg == NULL) {
        return;
    }
    CHECK(len == USB_CONFIG_TOTAL_LENGTH);
    CHECK(cfg[0] == USB_CONFIG_DESCRIPTOR_SIZE);
    CHECK(cfg[1] == USB_DESC_CONFIGURATION);
    CHECK(cfg[2] == (USB_CONFIG_TOTAL_LENGTH & 0xFFu));
    CHECK(cfg[3] == (USB_CONFIG_TOTAL_LENGTH >> 8));

    const uint8_t *lang = usb_string_descriptor(0u, &len);
    CHECK(lang != NULL);
    if (lang == NULL) {
        return;
    }
    CHECK(len == USB_STRING_LANGID_SIZE);

    const uint8_t *man = usb_string_descriptor(1u, &len);
    CHECK(man != NULL);
    if (man == NULL) {
        return;
    }
    CHECK(len == 2u + 11u * 2u); /* "Microkernel" in UTF-16LE */

    const uint8_t *none = usb_string_descriptor(9u, &len);
    CHECK(none == NULL && len == 0u);
    printf("[usbtest] descriptors verified\n");
}

static void test_enumeration(void) {
    struct usb_ep0_ctx ctx;
    const struct usb_setup_packet get_dev = {
        USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_DEVICE,
        USB_REQ_GET_DESCRIPTOR, 0x0100u, 0u, USB_DEVICE_DESCRIPTOR_SIZE};
    const struct usb_setup_packet set_addr = {USB_DIR_OUT | USB_TYPE_STANDARD |
                                                  USB_RECIP_DEVICE,
                                              USB_REQ_SET_ADDRESS, 5u, 0u, 0u};
    const struct usb_setup_packet get_cfg9 = {
        USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_DEVICE,
        USB_REQ_GET_DESCRIPTOR, 0x0200u, 0u, USB_CONFIG_DESCRIPTOR_SIZE};
    const struct usb_setup_packet get_cfg255 = {
        USB_DIR_IN | USB_TYPE_STANDARD | USB_RECIP_DEVICE,
        USB_REQ_GET_DESCRIPTOR, 0x0200u, 0u, 255u};
    const struct usb_setup_packet set_cfg = {
        USB_DIR_OUT | USB_TYPE_STANDARD | USB_RECIP_DEVICE,
        USB_REQ_SET_CONFIGURATION, 1u, 0u, 0u};
    const struct usb_setup_packet unconfigured = {
        USB_DIR_OUT | USB_TYPE_STANDARD | USB_RECIP_DEVICE,
        USB_REQ_SET_CONFIGURATION, 0u, 0u, 0u};
    const struct usb_setup_packet bogus = {
        USB_DIR_OUT | USB_TYPE_STANDARD | USB_RECIP_DEVICE, 0x99u, 0u, 0u, 0u};
    const uint8_t *data = NULL;
    size_t len = 0u;

    usb_ep0_init(&ctx);
    CHECK(ctx.state == USB_EP0_DEFAULT);

    CHECK(usb_ep0_on_setup(&ctx, &get_dev, &data, &len) == USB_EP0_TX);
    CHECK(len == USB_DEVICE_DESCRIPTOR_SIZE);
    CHECK(data != NULL && data[1] == USB_DESC_DEVICE);
    CHECK(usb_ep0_on_status(&ctx) == USB_EP0_STATUS);
    CHECK(ctx.state == USB_EP0_DEFAULT);

    CHECK(usb_ep0_on_setup(&ctx, &set_addr, &data, &len) == USB_EP0_STATUS);
    CHECK(ctx.state == USB_EP0_DEFAULT);
    CHECK(usb_ep0_on_status(&ctx) == USB_EP0_STATUS);
    CHECK(ctx.state == USB_EP0_ADDRESSED);
    CHECK(ctx.address == 5u);

    CHECK(usb_ep0_on_setup(&ctx, &get_cfg9, &data, &len) == USB_EP0_TX);
    CHECK(len == USB_CONFIG_DESCRIPTOR_SIZE);
    CHECK(usb_ep0_on_status(&ctx) == USB_EP0_STATUS);

    CHECK(usb_ep0_on_setup(&ctx, &get_cfg255, &data, &len) == USB_EP0_TX);
    CHECK(len == USB_CONFIG_TOTAL_LENGTH);

    CHECK(usb_ep0_on_setup(&ctx, &set_cfg, &data, &len) == USB_EP0_STATUS);
    CHECK(ctx.state == USB_EP0_ADDRESSED);
    CHECK(usb_ep0_on_status(&ctx) == USB_EP0_STATUS);
    CHECK(ctx.state == USB_EP0_CONFIGURED);
    CHECK(ctx.configuration == 1u);

    CHECK(usb_ep0_on_setup(&ctx, &unconfigured, &data, &len) == USB_EP0_STATUS);
    CHECK(usb_ep0_on_status(&ctx) == USB_EP0_STATUS);
    CHECK(ctx.state == USB_EP0_ADDRESSED);

    CHECK(usb_ep0_on_setup(&ctx, &set_cfg, &data, &len) == USB_EP0_STATUS);
    CHECK(usb_ep0_on_status(&ctx) == USB_EP0_STATUS);
    CHECK(ctx.state == USB_EP0_CONFIGURED);

    CHECK(usb_ep0_on_setup(&ctx, &bogus, &data, &len) == USB_EP0_STALL);
    CHECK(ctx.state == USB_EP0_CONFIGURED);

    /* Wrong bmRequestType direction must stall. */
    const struct usb_setup_packet bad_dir = {
        USB_DIR_OUT | USB_TYPE_STANDARD | USB_RECIP_DEVICE,
        USB_REQ_GET_DESCRIPTOR, 0x0100u, 0u, USB_DEVICE_DESCRIPTOR_SIZE};
    CHECK(usb_ep0_on_setup(&ctx, &bad_dir, &data, &len) == USB_EP0_STALL);
    printf("[usbtest] EP0 enumeration state changes verified\n");
}

static void test_cdc_line_coding(void) {
    struct usb_ep0_ctx ctx;
    const struct usb_setup_packet set_line = {
        USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_DEVICE,
        USB_CDC_REQ_SET_LINE_CODING, 0u, 0u, 7u};
    const struct usb_setup_packet get_line = {
        USB_DIR_IN | USB_TYPE_CLASS | USB_RECIP_DEVICE,
        USB_CDC_REQ_GET_LINE_CODING, 0u, 0u, 7u};
    const struct usb_setup_packet set_ctrl = {
        USB_DIR_OUT | USB_TYPE_CLASS | USB_RECIP_DEVICE,
        USB_CDC_REQ_SET_CONTROL_LINE_STATE, USB_CDC_CTRL_LINE_DTR, 0u, 0u};
    const uint8_t wire[7] = {0x00, 0xC2, 0x01, 0x00, 0x00, 0x00, 0x08};
    const uint8_t *data = NULL;
    size_t len = 0u;

    usb_ep0_init(&ctx);
    CHECK(ctx.line.dwDTERate == 115200u);

    CHECK(usb_ep0_on_setup(&ctx, &set_line, &data, &len) == USB_EP0_RX);
    CHECK(len == 7u);
    CHECK(usb_ep0_on_data_out(&ctx, wire, 7u) == USB_EP0_STATUS);
    CHECK(ctx.line.dwDTERate == 115200u);
    CHECK(ctx.line.bDataBits == 8u);
    CHECK(usb_ep0_on_status(&ctx) == USB_EP0_STATUS);

    CHECK(usb_ep0_on_setup(&ctx, &get_line, &data, &len) == USB_EP0_TX);
    CHECK(len == 7u);
    CHECK(data != NULL && memcmp(data, wire, 7u) == 0);
    CHECK(usb_ep0_on_status(&ctx) == USB_EP0_STATUS);

    CHECK(usb_ep0_on_setup(&ctx, &set_ctrl, &data, &len) == USB_EP0_STATUS);
    CHECK(ctx.control_line == USB_CDC_CTRL_LINE_DTR);
    CHECK(usb_ep0_on_status(&ctx) == USB_EP0_STATUS);

    CHECK(usb_ep0_on_data_out(&ctx, wire, 7u) == USB_EP0_STALL);
    printf("[usbtest] CDC-ACM line coding verified\n");
}

static void test_rings(void) {
    uint8_t storage[8];
    uint8_t out[8];
    struct usb_ring ring;

    usb_ring_init(&ring, storage, sizeof(storage));
    CHECK(usb_ring_length(&ring) == 0u);
    CHECK(usb_ring_space(&ring) == 8u);

    for (uint8_t i = 0u; i < 8u; i++) {
        CHECK(usb_ring_push(&ring, i));
    }
    CHECK(usb_ring_length(&ring) == 8u);
    CHECK(!usb_ring_push(&ring, 0xFFu));

    for (uint8_t i = 0u; i < 8u; i++) {
        uint8_t v = 0u;
        CHECK(usb_ring_pop(&ring, &v));
        CHECK(v == i);
    }
    CHECK(!usb_ring_pop(&ring, out));

    /* Wrap-around: head and tail cross the storage end. */
    for (int round = 0; round < 4; round++) {
        for (uint8_t i = 0u; i < 8u; i++) {
            CHECK(usb_ring_push(&ring, (uint8_t)(i + (uint8_t)round)));
        }
        for (uint8_t i = 0u; i < 8u; i++) {
            uint8_t v = 0u;
            CHECK(usb_ring_pop(&ring, &v));
            CHECK(v == (uint8_t)(i + (uint8_t)round));
        }
    }

    /* Bulk operations are all-or-nothing. */
    const uint8_t payload[6] = {1u, 2u, 3u, 4u, 5u, 6u};
    CHECK(usb_ring_push_bulk(&ring, payload, 6u));
    CHECK(!usb_ring_push_bulk(&ring, payload, 6u)); /* only 2 bytes of space */
    CHECK(usb_ring_length(&ring) == 6u);
    CHECK(usb_ring_pop_bulk(&ring, out, 6u));
    CHECK(out[0] == 1u && out[5] == 6u);
    CHECK(!usb_ring_pop_bulk(&ring, out, 6u));

    CHECK(usb_ring_push(&ring, 7u));
    usb_ring_clear(&ring);
    CHECK(usb_ring_length(&ring) == 0u && usb_ring_space(&ring) == 8u);
    printf("[usbtest] TX/RX ring buffers verified\n");
}

/* ---- DWC2 PIO core tests against a mock register backend ---- */

#define MOCK_REG_WORDS 1024u
#define MOCK_FIFO_WORDS 64u

struct mock_dwc2 {
    uint32_t regs[MOCK_REG_WORDS];
    uint32_t fifo_in[MOCK_FIFO_WORDS];
    size_t fifo_in_len;
    size_t fifo_in_pos;
    uint32_t fifo_out[MOCK_FIFO_WORDS];
    size_t fifo_out_len;
    uint32_t rxsts[8u];
    size_t rxsts_len;
    size_t rxsts_pos;
    int fifo_written_before_arm;
};

static uint32_t mock_read(void *ctx, uint32_t offset) {
    struct mock_dwc2 *m = (struct mock_dwc2 *)ctx;
    if (offset == DWC2_DFIFO0) {
        if (m->fifo_in_pos < m->fifo_in_len) {
            return m->fifo_in[m->fifo_in_pos++];
        }
        return 0u;
    }
    if (offset == DWC2_GRXSTSP) {
        if (m->rxsts_pos < m->rxsts_len) {
            uint32_t v = m->rxsts[m->rxsts_pos++];
            if (m->rxsts_pos >= m->rxsts_len) {
                m->regs[DWC2_GINTSTS >> 2] &= ~DWC2_GINTSTS_RXFLVL;
            }
            return v;
        }
        return 0u;
    }
    return m->regs[offset >> 2];
}

static void mock_write(void *ctx, uint32_t offset, uint32_t value) {
    struct mock_dwc2 *m = (struct mock_dwc2 *)ctx;
    if (offset == DWC2_DFIFO0) {
        if ((m->regs[DWC2_DIEPCTL0 >> 2] & DWC2_EPCTL_EPENA) == 0u) {
            m->fifo_written_before_arm++;
        }
        if (m->fifo_out_len < MOCK_FIFO_WORDS) {
            m->fifo_out[m->fifo_out_len++] = value;
        }
        return;
    }
    if (offset == DWC2_GINTSTS || offset == DWC2_DIEPINT0 ||
        offset == DWC2_DOEPINT0) {
        m->regs[offset >> 2] &= ~value; /* write-1-to-clear */
        return;
    }
    m->regs[offset >> 2] = value;
    if (offset == DWC2_GRSTCTL) {
        /* Model hardware self-clear of reset and FIFO flush bits. */
        m->regs[DWC2_GRSTCTL >> 2] &= ~(
            DWC2_GRSTCTL_CSFTRST | DWC2_GRSTCTL_RXFFLSH | DWC2_GRSTCTL_TXFFLSH);
        m->regs[DWC2_GRSTCTL >> 2] |= DWC2_GRSTCTL_AHBIDL;
    }
}

static void mock_inject_setup(struct mock_dwc2 *m,
                              const uint8_t setup[DWC2_SETUP_SIZE]) {
    uint32_t word0 = (uint32_t)setup[0] | ((uint32_t)setup[1] << 8) |
                     ((uint32_t)setup[2] << 16) | ((uint32_t)setup[3] << 24);
    uint32_t word1 = (uint32_t)setup[4] | ((uint32_t)setup[5] << 8) |
                     ((uint32_t)setup[6] << 16) | ((uint32_t)setup[7] << 24);
    m->fifo_in[0] = word0;
    m->fifo_in[1] = word1;
    m->fifo_in_len = 2u;
    m->fifo_in_pos = 0u;
    m->rxsts_len = 2u;
    m->rxsts_pos = 0u;
    m->rxsts[0] = (DWC2_PKTSTS_SETUP_DATA << DWC2_GRXSTSP_PKTSTS_SHIFT) |
                  (DWC2_SETUP_SIZE << DWC2_GRXSTSP_BCNT_SHIFT);
    m->rxsts[1] = DWC2_PKTSTS_SETUP_COMP << DWC2_GRXSTSP_PKTSTS_SHIFT;
}

static void mock_inject_out_data(struct mock_dwc2 *m, const uint8_t *data,
                                 size_t len) {
    size_t words = (len + 3u) / 4u;
    size_t i;
    for (i = 0u; i < words; i++) {
        uint32_t w = 0u;
        size_t b;
        for (b = 0u; b < 4u; b++) {
            if (i * 4u + b < len) {
                w |= (uint32_t)data[i * 4u + b] << (8u * b);
            }
        }
        m->fifo_in[i] = w;
    }
    m->fifo_in_len = words;
    m->fifo_in_pos = 0u;
    m->rxsts_len = 2u;
    m->rxsts_pos = 0u;
    m->rxsts[0] = (DWC2_PKTSTS_OUT_DATA << DWC2_GRXSTSP_PKTSTS_SHIFT) |
                  ((uint32_t)len << DWC2_GRXSTSP_BCNT_SHIFT);
    m->rxsts[1] = DWC2_PKTSTS_OUT_COMP << DWC2_GRXSTSP_PKTSTS_SHIFT;
}

static void mock_fire(struct mock_dwc2 *m, struct dwc2_dev *dev,
                      uint32_t gintsts) {
    m->regs[DWC2_GINTSTS >> 2] = gintsts;
    (void)dwc2_irq(dev);
}

static void test_dwc2_core(void) {
    struct mock_dwc2 m;
    struct dwc2_dev dev;
    struct dwc2_io io = {mock_read, mock_write, &m};
    const uint32_t setup_mask = DWC2_GINTSTS_RXFLVL | DWC2_GINTSTS_USBRST |
                                DWC2_GINTSTS_ENUMDONE | DWC2_GINTSTS_INEP |
                                DWC2_GINTSTS_OEP;

    memset(&m, 0, sizeof(m));
    memset(&dev, 0, sizeof(dev));
    dwc2_init(&dev, &io);

    /* Core init configures HS UTMI+ device mode, FIFOs, and global IRQ. */
    CHECK(m.regs[DWC2_GUSBCFG >> 2] ==
          (DWC2_GUSBCFG_TRDT_HS | DWC2_GUSBCFG_FDMOD));
    CHECK(m.regs[DWC2_GAHBCFG >> 2] == DWC2_GAHBCFG_GINTMSK);
    CHECK(m.regs[DWC2_GRXFSIZ >> 2] == 64u);
    CHECK(m.regs[DWC2_GNPTXFSIZ >> 2] == ((32u << 16) | 64u));
    CHECK(m.regs[DWC2_GINTMSK >> 2] == setup_mask);
    CHECK(m.regs[DWC2_DCFG >> 2] == 0u);
    CHECK(m.regs[DWC2_DCTL >> 2] == 0u);
    CHECK(m.regs[DWC2_DOEPTSIZ0 >> 2] ==
          (DWC2_DOEPTSIZ0_SUPCNT3 | DWC2_EPTSIZ_PKTCNT | (8u * 3u)));
    CHECK((m.regs[DWC2_DOEPCTL0 >> 2] &
           (DWC2_EPCTL_EPENA | DWC2_EPCTL_CNAK | DWC2_EPCTL_USBACTEP)) != 0u);

    /* Bus reset + ENUMDONE clear GINTSTS and arm EP0 SETUP. */
    mock_fire(&m, &dev, DWC2_GINTSTS_USBRST);
    CHECK(dev.ep0.state == USB_EP0_DEFAULT);
    CHECK(m.regs[DWC2_DCFG >> 2] == 0u);
    mock_fire(&m, &dev, DWC2_GINTSTS_ENUMDONE);
    CHECK((m.regs[DWC2_GINTSTS >> 2] & DWC2_GINTSTS_ENUMDONE) == 0u);
    CHECK((m.regs[DWC2_DIEPCTL0 >> 2] & DWC2_EPCTL_USBACTEP) != 0u);

    /* SET_ADDRESS(5): programs DCFG before STATUS IN ZLP, commits on ACK. */
    {
        const uint8_t setup[8] = {0x00u, 0x05u, 0x05u, 0x00u,
                                  0x00u, 0x00u, 0x00u, 0x00u};
        mock_inject_setup(&m, setup);
        mock_fire(&m, &dev, DWC2_GINTSTS_RXFLVL);
        CHECK(dev.stage == DWC2_STAGE_STATUS_IN);
        CHECK(m.regs[DWC2_DCFG >> 2] == (5u << DWC2_DCFG_DEVADDR_SHIFT));
        CHECK(m.regs[DWC2_DIEPTSIZ0 >> 2] == DWC2_EPTSIZ_PKTCNT);
        CHECK(m.fifo_out_len == 0u);

        m.regs[DWC2_DIEPINT0 >> 2] = DWC2_DIEPMSK_XFERCOMPL;
        mock_fire(&m, &dev, DWC2_GINTSTS_INEP);
        CHECK(dev.ep0.state == USB_EP0_ADDRESSED && dev.ep0.address == 5u);
        CHECK(m.regs[DWC2_DCFG >> 2] == (5u << DWC2_DCFG_DEVADDR_SHIFT));
        CHECK(m.regs[DWC2_DOEPTSIZ0 >> 2] ==
              (DWC2_DOEPTSIZ0_SUPCNT3 | DWC2_EPTSIZ_PKTCNT | (8u * 3u)));
    }

    /* GET_DESCRIPTOR(device): 18 data bytes move through the TX FIFO. */
    {
        const uint8_t setup[8] = {0x80u, 0x06u, 0x00u, 0x01u,
                                  0x00u, 0x00u, 0x40u, 0x00u};
        size_t len = 0u;
        const uint8_t *desc = usb_device_descriptor(&len);
        m.regs[DWC2_DIEPCTL0 >> 2] = 0u;
        mock_inject_setup(&m, setup);
        mock_fire(&m, &dev, DWC2_GINTSTS_RXFLVL);
        CHECK(m.fifo_written_before_arm == 0);
        CHECK(dev.stage == DWC2_STAGE_IN_DATA);
        CHECK(m.regs[DWC2_DIEPTSIZ0 >> 2] ==
              (DWC2_EPTSIZ_PKTCNT | USB_DEVICE_DESCRIPTOR_SIZE));
        CHECK(m.fifo_out_len == 5u); /* 18 bytes -> 5 FIFO words */
        if (desc != NULL && m.fifo_out_len == 5u) {
            CHECK((m.fifo_out[0] & 0xFFu) == desc[0]);
            CHECK(((m.fifo_out[0] >> 8) & 0xFFu) == desc[1]);
            CHECK(((m.fifo_out[4] >> 8) & 0xFFu) == desc[17]);
        }

        m.regs[DWC2_DIEPINT0 >> 2] = DWC2_DIEPMSK_XFERCOMPL;
        mock_fire(&m, &dev, DWC2_GINTSTS_INEP);
        CHECK(dev.stage == DWC2_STAGE_STATUS_OUT);
        CHECK(m.regs[DWC2_DOEPTSIZ0 >> 2] == DWC2_EPTSIZ_PKTCNT);

        m.regs[DWC2_DOEPINT0 >> 2] = DWC2_DOEPMSK_XFERCOMPL;
        mock_fire(&m, &dev, DWC2_GINTSTS_OEP);
        CHECK(dev.stage == DWC2_STAGE_IDLE);
        CHECK(dev.ep0.state == USB_EP0_ADDRESSED);
    }

    /* GET_DESCRIPTOR(configuration): 67 bytes span two EP0 IN packets. */
    {
        const uint8_t setup[8] = {0x80u, 0x06u, 0x00u, 0x02u,
                                  0x00u, 0x00u, 0xFFu, 0x00u};
        size_t cfg_len = 0u;
        const uint8_t *cfg = usb_configuration_descriptor(&cfg_len);
        m.fifo_out_len = 0u;
        m.regs[DWC2_DIEPCTL0 >> 2] = 0u;
        mock_inject_setup(&m, setup);
        mock_fire(&m, &dev, DWC2_GINTSTS_RXFLVL);
        CHECK(m.fifo_written_before_arm == 0);
        CHECK(dev.stage == DWC2_STAGE_IN_DATA);
        CHECK(m.regs[DWC2_DIEPTSIZ0 >> 2] == (DWC2_EPTSIZ_PKTCNT | 64u));
        CHECK(m.fifo_out_len == 16u); /* first 64 bytes = 16 words */

        /* Completion of packet 1 triggers packet 2 (remaining 3 bytes). */
        m.regs[DWC2_DIEPCTL0 >> 2] = 0u;
        m.regs[DWC2_DIEPINT0 >> 2] = DWC2_DIEPMSK_XFERCOMPL;
        mock_fire(&m, &dev, DWC2_GINTSTS_INEP);
        CHECK(m.fifo_written_before_arm == 0);
        CHECK(dev.stage == DWC2_STAGE_IN_DATA);
        CHECK(m.regs[DWC2_DIEPTSIZ0 >> 2] ==
              (DWC2_EPTSIZ_PKTCNT | (USB_CONFIG_TOTAL_LENGTH - 64u)));
        CHECK(m.fifo_out_len == 17u);
        if (cfg != NULL && cfg_len == USB_CONFIG_TOTAL_LENGTH &&
            m.fifo_out_len == 17u) {
            CHECK((m.fifo_out[16] & 0xFFu) == cfg[64]);
            CHECK(((m.fifo_out[16] >> 8) & 0xFFu) == cfg[65]);
            CHECK(((m.fifo_out[16] >> 16) & 0xFFu) == cfg[66]);
        }

        /* Completion of packet 2 moves to STATUS_OUT. */
        m.regs[DWC2_DIEPINT0 >> 2] = DWC2_DIEPMSK_XFERCOMPL;
        mock_fire(&m, &dev, DWC2_GINTSTS_INEP);
        CHECK(dev.stage == DWC2_STAGE_STATUS_OUT);

        m.regs[DWC2_DOEPINT0 >> 2] = DWC2_DOEPMSK_XFERCOMPL;
        mock_fire(&m, &dev, DWC2_GINTSTS_OEP);
        CHECK(dev.stage == DWC2_STAGE_IDLE);
    }

    /* SET_LINE_CODING: a 7-byte OUT data stage reaches the CDC engine. */
    {
        const uint8_t setup[8] = {0x21u, 0x20u, 0x00u, 0x00u,
                                  0x00u, 0x00u, 0x07u, 0x00u};
        const uint8_t coding[7] = {0x00u, 0xC2u, 0x01u, 0x00u,
                                   0x00u, 0x00u, 0x08u};
        mock_inject_setup(&m, setup);
        mock_fire(&m, &dev, DWC2_GINTSTS_RXFLVL);
        CHECK(dev.stage == DWC2_STAGE_OUT_DATA);
        CHECK(m.regs[DWC2_DOEPTSIZ0 >> 2] == (DWC2_EPTSIZ_PKTCNT | 7u));

        mock_inject_out_data(&m, coding, 7u);
        mock_fire(&m, &dev, DWC2_GINTSTS_RXFLVL);
        CHECK(dev.out_len == 7u);

        m.regs[DWC2_DOEPINT0 >> 2] = DWC2_DOEPMSK_XFERCOMPL;
        mock_fire(&m, &dev, DWC2_GINTSTS_OEP);
        CHECK(dev.stage == DWC2_STAGE_STATUS_IN);

        m.regs[DWC2_DIEPINT0 >> 2] = DWC2_DIEPMSK_XFERCOMPL;
        mock_fire(&m, &dev, DWC2_GINTSTS_INEP);
        CHECK(dev.ep0.line.dwDTERate == 115200u);
        CHECK(dev.ep0.line.bDataBits == 8u);
        CHECK(dev.stage == DWC2_STAGE_IDLE);
    }

    /* SET_CONFIGURATION(1) moves the engine to the CONFIGURED state. */
    {
        const uint8_t setup[8] = {0x00u, 0x09u, 0x01u, 0x00u,
                                  0x00u, 0x00u, 0x00u, 0x00u};
        mock_inject_setup(&m, setup);
        mock_fire(&m, &dev, DWC2_GINTSTS_RXFLVL);
        CHECK(dev.stage == DWC2_STAGE_STATUS_IN);

        m.regs[DWC2_DIEPINT0 >> 2] = DWC2_DIEPMSK_XFERCOMPL;
        mock_fire(&m, &dev, DWC2_GINTSTS_INEP);
        CHECK(dev.ep0.state == USB_EP0_CONFIGURED);
        CHECK(dev.ep0.configuration == 1u);
        CHECK(m.regs[DWC2_DCFG >> 2] == (5u << DWC2_DCFG_DEVADDR_SHIFT));
    }

    /* An unsupported request stalls EP0 and re-arms SETUP. */
    {
        const uint8_t setup[8] = {0x80u, 0x06u, 0x09u, 0x03u,
                                  0x04u, 0x04u, 0x02u, 0x00u};
        mock_inject_setup(&m, setup);
        mock_fire(&m, &dev, DWC2_GINTSTS_RXFLVL);
        CHECK((m.regs[DWC2_DIEPCTL0 >> 2] & DWC2_EPCTL_STALL) != 0u);
        CHECK(dev.stage == DWC2_STAGE_IDLE);
    }

    printf("[usbtest] DWC2 core init, dispatch, and PIO packets verified\n");
}

int main(void) {
    g_failures = 0;
    test_descriptors();
    test_enumeration();
    test_cdc_line_coding();
    test_rings();
    test_dwc2_core();
    if (g_failures != 0) {
        printf("[usbtest] %d check(s) failed\n", g_failures);
        return 1;
    }
    printf("[OK] usb descriptors, EP0 enumeration, CDC, ring buffers, and "
           "DWC2 core verified\n");
    return 0;
}
