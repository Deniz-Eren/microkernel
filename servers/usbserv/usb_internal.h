/**
 * @file     usb_internal.h
 * @brief    Internal interface between the USB chapter 9 and CDC modules
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: COMP_IPC_0023 */

#include <stddef.h>
#include <stdint.h>
#include "usb.h"

enum usb_ep0_action usb_cdc_on_setup(struct usb_ep0_ctx *ctx,
                                     const struct usb_setup_packet *req,
                                     const uint8_t **data, size_t *len);
enum usb_ep0_action usb_cdc_on_line_coding(struct usb_ep0_ctx *ctx,
                                           const uint8_t *data, size_t len);
