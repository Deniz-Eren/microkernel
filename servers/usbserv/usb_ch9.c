/**
 * @file     usb_ch9.c
 * @brief    USB 2.0 chapter 9 descriptor tables and EP0 SETUP state machine
 *
 * @details  The descriptor tables are little-endian byte images ready for EP0
 * IN transfers. The state machine tracks the USB 2.0 device states and applies
 * `SET_ADDRESS` and `SET_CONFIGURATION` after the status stage. It performs no
 * hardware access (ADR_0061).
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_IPC_0023 */

#include <stddef.h>
#include <stdint.h>
#include "usb.h"
#include "usb_internal.h"

/* Device descriptor: test identifiers, class 0x02 (Communications), 64-byte
 * EP0, one configuration. */
static const uint8_t usb_device_descriptor_image[USB_DEVICE_DESCRIPTOR_SIZE] = {
    0x12,            /* bLength */
    USB_DESC_DEVICE, /* bDescriptorType */
    0x00,
    0x02, /* bcdUSB 2.00 */
    0x02,
    0x00,
    0x00, /* class, subclass, protocol */
    0x40, /* bMaxPacketSize0 */
    0x34,
    0x12, /* idVendor (test identifier) */
    0x78,
    0x56, /* idProduct (test identifier) */
    0x00,
    0x01, /* bcdDevice 1.00 */
    0x01,
    0x02,
    0x03, /* iManufacturer, iProduct, iSerialNumber */
    0x01  /* bNumConfigurations */
};

/* Configuration 1: CDC-ACM with a communication interface, the CDC functional
 * descriptors, a notification endpoint, and a bulk data interface. */
static const uint8_t
    usb_configuration_descriptor_image[USB_CONFIG_TOTAL_LENGTH] = {
        /* Configuration descriptor. */
        0x09, USB_DESC_CONFIGURATION,
        (uint8_t)(USB_CONFIG_TOTAL_LENGTH & 0xFFu),
        (uint8_t)(USB_CONFIG_TOTAL_LENGTH >> 8), 0x02, /* bNumInterfaces */
        0x01,                                          /* bConfigurationValue */
        0x00,                                          /* iConfiguration */
        0x80, /* bmAttributes: bus powered */
        0x32, /* bMaxPower 100 mA */
        /* Interface 0: communication class, ACM subclass. */
        0x09, USB_DESC_INTERFACE, 0x00, /* bInterfaceNumber */
        0x00,                           /* bAlternateSetting */
        0x01,                           /* bNumEndpoints */
        0x02, 0x02, 0x01,               /* class, subclass (ACM), protocol */
        0x00,                           /* iInterface */
        /* CDC header functional descriptor. */
        0x05, USB_DESC_CDC_CS_INTERFACE, 0x00, 0x10, 0x01,
        /* CDC call management functional descriptor. */
        0x05, USB_DESC_CDC_CS_INTERFACE, 0x01, 0x00, 0x01,
        /* CDC ACM functional descriptor. */
        0x04, USB_DESC_CDC_CS_INTERFACE, 0x02, 0x06,
        /* CDC union functional descriptor. */
        0x05, USB_DESC_CDC_CS_INTERFACE, 0x06, 0x00, 0x01,
        /* Endpoint 1 IN: interrupt notification. */
        0x07, USB_DESC_ENDPOINT, 0x81, 0x03, 0x08, 0x00, 0x0A,
        /* Interface 1: data class. */
        0x09, USB_DESC_INTERFACE, 0x01, /* bInterfaceNumber */
        0x00,                           /* bAlternateSetting */
        0x02,                           /* bNumEndpoints */
        0x0A, 0x00, 0x00,               /* class, subclass, protocol */
        0x00,                           /* iInterface */
        /* Endpoint 2 IN: bulk. */
        0x07, USB_DESC_ENDPOINT, 0x82, 0x02, 0x40, 0x00, 0x00,
        /* Endpoint 2 OUT: bulk. */
        0x07, USB_DESC_ENDPOINT, 0x02, 0x02, 0x40, 0x00, 0x00};

/* String 0: LANGID 0x0409 (US English). */
static const uint8_t usb_string_langid_image[USB_STRING_LANGID_SIZE] = {
    0x04, USB_DESC_STRING, 0x09, 0x04};

static const char usb_string_manufacturer_text[] = "Microkernel";
static const char usb_string_product_text[] = "USB CDC Console";
static const char usb_string_serial_text[] = "mk-0001";

/* Fallback buffer for standalone usb_string_descriptor() calls. */
static uint8_t usb_string_fallback[64];

static const uint8_t *usb_encode_string(uint8_t index, uint8_t *buf,
                                        size_t buf_cap, size_t *len) {
    const char *text = NULL;
    if (index == 0u) {
        *len = USB_STRING_LANGID_SIZE;
        return usb_string_langid_image;
    }
    if (index == 1u) {
        text = usb_string_manufacturer_text;
    } else if (index == 2u) {
        text = usb_string_product_text;
    } else if (index == 3u) {
        text = usb_string_serial_text;
    }
    if (text == NULL) {
        *len = 0u;
        return NULL;
    }
    size_t n = 0u;
    while (text[n] != '\0') {
        n++;
    }
    size_t total = 2u + (n * 2u);
    if (total > buf_cap) {
        *len = 0u;
        return NULL;
    }
    buf[0] = (uint8_t)total;
    buf[1] = USB_DESC_STRING;
    for (size_t i = 0u; i < n; i++) {
        buf[2u + (i * 2u)] = (uint8_t)text[i];
        buf[3u + (i * 2u)] = 0u;
    }
    *len = total;
    return buf;
}

const uint8_t *usb_device_descriptor(size_t *len) {
    *len = USB_DEVICE_DESCRIPTOR_SIZE;
    return usb_device_descriptor_image;
}

const uint8_t *usb_configuration_descriptor(size_t *len) {
    *len = USB_CONFIG_TOTAL_LENGTH;
    return usb_configuration_descriptor_image;
}

const uint8_t *usb_string_descriptor(uint8_t index, size_t *len) {
    return usb_encode_string(index, usb_string_fallback,
                             sizeof(usb_string_fallback), len);
}

static const uint8_t *usb_descriptor_lookup(struct usb_ep0_ctx *ctx,
                                            uint8_t type, uint8_t index,
                                            size_t *len) {
    if (type == USB_DESC_DEVICE && index == 0u) {
        return usb_device_descriptor(len);
    }
    if (type == USB_DESC_CONFIGURATION && index == 0u) {
        return usb_configuration_descriptor(len);
    }
    if (type == USB_DESC_STRING) {
        return usb_encode_string(index, ctx->string_stage,
                                 sizeof(ctx->string_stage), len);
    }
    *len = 0u;
    return NULL;
}

void usb_cdc_line_coding_default(struct usb_cdc_line_coding *line) {
    line->dwDTERate = 115200u;
    line->bCharFormat = USB_CDC_CHAR_FORMAT_1_STOP;
    line->bParityType = USB_CDC_PARITY_NONE;
    line->bDataBits = 8u;
}

void usb_ep0_init(struct usb_ep0_ctx *ctx) {
    ctx->state = USB_EP0_DEFAULT;
    ctx->address = 0u;
    ctx->configuration = 0u;
    ctx->pending_address = 0u;
    ctx->pending_configuration = 0u;
    ctx->pending_configuration_valid = 0u;
    ctx->rx_request = 0u;
    ctx->control_line = 0u;
    usb_cdc_line_coding_default(&ctx->line);
}

enum usb_ep0_action usb_ep0_on_setup(struct usb_ep0_ctx *ctx,
                                     const struct usb_setup_packet *req,
                                     const uint8_t **data, size_t *len) {
    ctx->rx_request = 0u;
    if ((req->bmRequestType & 0x60u) == USB_TYPE_CLASS) {
        return usb_cdc_on_setup(ctx, req, data, len);
    }
    if ((req->bmRequestType & 0x60u) != USB_TYPE_STANDARD) {
        return USB_EP0_STALL;
    }
    if ((req->bmRequestType & 0x1Fu) != USB_RECIP_DEVICE) {
        return USB_EP0_STALL;
    }
    uint8_t dir = (uint8_t)(req->bmRequestType & USB_DIR_IN);
    switch (req->bRequest) {
    case USB_REQ_GET_STATUS:
        if (dir != USB_DIR_IN || req->wLength < 2u) {
            return USB_EP0_STALL;
        }
        ctx->status_stage[0] = 0u;
        ctx->status_stage[1] = 0u;
        *data = ctx->status_stage;
        *len = 2u;
        return USB_EP0_TX;
    case USB_REQ_GET_DESCRIPTOR:
        if (dir != USB_DIR_IN) {
            return USB_EP0_STALL;
        }
        *data = usb_descriptor_lookup(ctx, (uint8_t)(req->wValue >> 8),
                                      (uint8_t)(req->wValue & 0xFFu), len);
        if (*data == NULL) {
            return USB_EP0_STALL;
        }
        if (*len > (size_t)req->wLength) {
            *len = (size_t)req->wLength;
        }
        return USB_EP0_TX;
    case USB_REQ_SET_ADDRESS:
        if (dir != USB_DIR_OUT || req->wValue > 127u) {
            return USB_EP0_STALL;
        }
        ctx->pending_address = (uint8_t)req->wValue;
        return USB_EP0_STATUS;
    case USB_REQ_GET_CONFIGURATION:
        if (dir != USB_DIR_IN || req->wLength < 1u) {
            return USB_EP0_STALL;
        }
        ctx->status_stage[0] = ctx->configuration;
        *data = ctx->status_stage;
        *len = 1u;
        return USB_EP0_TX;
    case USB_REQ_SET_CONFIGURATION:
        if (dir != USB_DIR_OUT || req->wValue > 1u) {
            return USB_EP0_STALL;
        }
        ctx->pending_configuration = (uint8_t)req->wValue;
        ctx->pending_configuration_valid = 1u;
        return USB_EP0_STATUS;
    default:
        return USB_EP0_STALL;
    }
}

enum usb_ep0_action usb_ep0_on_data_out(struct usb_ep0_ctx *ctx,
                                        const uint8_t *data, size_t len) {
    if (ctx->rx_request == USB_CDC_REQ_SET_LINE_CODING) {
        return usb_cdc_on_line_coding(ctx, data, len);
    }
    return USB_EP0_STALL;
}

enum usb_ep0_action usb_ep0_on_status(struct usb_ep0_ctx *ctx) {
    if (ctx->pending_address != 0u && ctx->state == USB_EP0_DEFAULT) {
        ctx->address = ctx->pending_address;
        ctx->pending_address = 0u;
        ctx->state = USB_EP0_ADDRESSED;
    }
    if (ctx->pending_configuration_valid != 0u) {
        if (ctx->pending_configuration != ctx->configuration) {
            ctx->configuration = ctx->pending_configuration;
            ctx->state = (ctx->configuration == 0u) ? USB_EP0_ADDRESSED
                                                    : USB_EP0_CONFIGURED;
        }
        ctx->pending_configuration = 0u;
        ctx->pending_configuration_valid = 0u;
    }
    return USB_EP0_STATUS;
}
