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

#include <stdio.h>
#include <string.h>
#include <usb.h>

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

int main(void) {
    g_failures = 0;
    test_descriptors();
    test_enumeration();
    test_cdc_line_coding();
    test_rings();
    if (g_failures != 0) {
        printf("[usbtest] %d check(s) failed\n", g_failures);
        return 1;
    }
    printf("[OK] usb descriptors, EP0 enumeration, CDC, and ring buffers "
           "verified\n");
    return 0;
}
