/**
 * @file     usb_cdc.c
 * @brief    CDC-ACM class request handling for the USB EP0 state machine
 *
 * @details  The module handles `SET_LINE_CODING`, `GET_LINE_CODING`, and
 * `SET_CONTROL_LINE_STATE`. It serializes the line coding to the little-endian
 * wire format and performs no hardware access (ADR_0061).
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

#define USB_CDC_LINE_CODING_SIZE 7u

static void usb_cdc_store_line(const struct usb_cdc_line_coding *line,
                               uint8_t *out) {
    out[0] = (uint8_t)(line->dwDTERate & 0xFFu);
    out[1] = (uint8_t)((line->dwDTERate >> 8) & 0xFFu);
    out[2] = (uint8_t)((line->dwDTERate >> 16) & 0xFFu);
    out[3] = (uint8_t)((line->dwDTERate >> 24) & 0xFFu);
    out[4] = line->bCharFormat;
    out[5] = line->bParityType;
    out[6] = line->bDataBits;
}

enum usb_ep0_action usb_cdc_on_setup(struct usb_ep0_ctx *ctx,
                                     const struct usb_setup_packet *req,
                                     const uint8_t **data, size_t *len) {
    uint8_t dir = (uint8_t)(req->bmRequestType & USB_DIR_IN);
    if (req->bRequest == USB_CDC_REQ_SET_LINE_CODING) {
        if (dir != USB_DIR_OUT || req->wLength != USB_CDC_LINE_CODING_SIZE) {
            return USB_EP0_STALL;
        }
        ctx->rx_request = USB_CDC_REQ_SET_LINE_CODING;
        *data = NULL;
        *len = USB_CDC_LINE_CODING_SIZE;
        return USB_EP0_RX;
    }
    if (req->bRequest == USB_CDC_REQ_GET_LINE_CODING) {
        if (dir != USB_DIR_IN || req->wLength < USB_CDC_LINE_CODING_SIZE) {
            return USB_EP0_STALL;
        }
        usb_cdc_store_line(&ctx->line, ctx->cdc_line_stage);
        *data = ctx->cdc_line_stage;
        *len = USB_CDC_LINE_CODING_SIZE;
        return USB_EP0_TX;
    }
    if (req->bRequest == USB_CDC_REQ_SET_CONTROL_LINE_STATE) {
        if (dir != USB_DIR_OUT) {
            return USB_EP0_STALL;
        }
        ctx->control_line = (uint8_t)(req->wValue & 0x03u);
        return USB_EP0_STATUS;
    }
    return USB_EP0_STALL;
}

enum usb_ep0_action usb_cdc_on_line_coding(struct usb_ep0_ctx *ctx,
                                           const uint8_t *data, size_t len) {
    if (len != USB_CDC_LINE_CODING_SIZE) {
        return USB_EP0_STALL;
    }
    ctx->line.dwDTERate = (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
                          ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
    ctx->line.bCharFormat = data[4];
    ctx->line.bParityType = data[5];
    ctx->line.bDataBits = data[6];
    return USB_EP0_STATUS;
}
