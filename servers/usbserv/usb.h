/**
 * @file     usb.h
 * @brief    Platform-agnostic USB 2.0 and CDC-ACM protocol interface
 *
 * @details  This header gives the platform-agnostic USB 2.0 chapter 9 and
 * CDC-ACM protocol interface: descriptor tables, the `EP0` `SETUP` state
 * machine, and TX/RX ring buffers. The module runs in Ring 3 and performs no
 * hardware access. A Ring 3 USB driver process performs the bus transfers and
 * feeds the events to this interface (ADR_0061).
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_IPC_0019 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* USB 2.0 chapter 9 standard request numbers (bRequest). */
#define USB_REQ_GET_STATUS 0x00u
#define USB_REQ_CLEAR_FEATURE 0x01u
#define USB_REQ_SET_FEATURE 0x03u
#define USB_REQ_SET_ADDRESS 0x05u
#define USB_REQ_GET_DESCRIPTOR 0x06u
#define USB_REQ_GET_CONFIGURATION 0x08u
#define USB_REQ_SET_CONFIGURATION 0x09u

/* Setup packet bmRequestType fields. */
#define USB_DIR_OUT 0x00u
#define USB_DIR_IN 0x80u
#define USB_TYPE_STANDARD 0x00u
#define USB_TYPE_CLASS 0x20u
#define USB_RECIP_DEVICE 0x00u

/* Descriptor types (bDescriptorType). */
#define USB_DESC_DEVICE 0x01u
#define USB_DESC_CONFIGURATION 0x02u
#define USB_DESC_STRING 0x03u
#define USB_DESC_INTERFACE 0x04u
#define USB_DESC_ENDPOINT 0x05u
#define USB_DESC_CDC_CS_INTERFACE 0x24u

/* CDC-ACM class requests (bRequest with USB_TYPE_CLASS). */
#define USB_CDC_REQ_SET_LINE_CODING 0x20u
#define USB_CDC_REQ_GET_LINE_CODING 0x21u
#define USB_CDC_REQ_SET_CONTROL_LINE_STATE 0x22u

/* CDC-ACM line coding fields and control line state bits. */
#define USB_CDC_CHAR_FORMAT_1_STOP 0x00u
#define USB_CDC_PARITY_NONE 0x00u
#define USB_CDC_CTRL_LINE_DTR 0x01u
#define USB_CDC_CTRL_LINE_RTS 0x02u

/* Device descriptor sizes and the fixed configuration total length. */
#define USB_DEVICE_DESCRIPTOR_SIZE 18u
#define USB_CONFIG_DESCRIPTOR_SIZE 9u
#define USB_CONFIG_TOTAL_LENGTH 67u
#define USB_STRING_LANGID_SIZE 4u

/**
 * @brief USB 2.0 setup packet (8 bytes, little-endian fields on the wire).
 */
struct usb_setup_packet {
    uint8_t bmRequestType;
    uint8_t bRequest;
    uint16_t wValue;
    uint16_t wIndex;
    uint16_t wLength;
} __attribute__((packed));

/**
 * @brief CDC-ACM line coding structure (7 bytes, little-endian on the wire).
 */
struct usb_cdc_line_coding {
    uint32_t dwDTERate;
    uint8_t bCharFormat;
    uint8_t bParityType;
    uint8_t bDataBits;
} __attribute__((packed));

/**
 * @brief EP0 state machine device states (USB 2.0 figure 9-1).
 */
enum usb_ep0_state {
    USB_EP0_DEFAULT = 0,
    USB_EP0_ADDRESSED = 1,
    USB_EP0_CONFIGURED = 2
};

/**
 * @brief Actions the platform layer must take after an EP0 event.
 */
enum usb_ep0_action {
    USB_EP0_TX = 0,     /**< Send `data`/`len` on EP0 IN, then run status. */
    USB_EP0_RX = 1,     /**< Receive `len` bytes on EP0 OUT, then run status. */
    USB_EP0_STATUS = 2, /**< Run the status stage with no data stage. */
    USB_EP0_STALL = 3   /**< Stall EP0 and keep the current device state. */
};

/**
 * @brief EP0 control transfer state for one USB device.
 */
struct usb_ep0_ctx {
    enum usb_ep0_state state;
    uint8_t address;
    uint8_t configuration;
    uint8_t pending_address;
    uint8_t pending_configuration;
    uint8_t pending_configuration_valid;
    uint8_t rx_request;
    uint8_t control_line;
    struct usb_cdc_line_coding line;
    uint8_t status_stage[2];
    uint8_t cdc_line_stage[7];
    uint8_t string_stage[64];
};

/**
 * @brief TX/RX ring buffer over caller-owned storage.
 */
struct usb_ring {
    uint8_t *data;
    size_t capacity;
    size_t head;
    size_t tail;
    size_t length;
};

/* Descriptor table access: gives the descriptor image and its length. */
const uint8_t *usb_device_descriptor(size_t *len);
const uint8_t *usb_configuration_descriptor(size_t *len);
const uint8_t *usb_string_descriptor(uint8_t index, size_t *len);

/* CDC-ACM helpers. */
void usb_cdc_line_coding_default(struct usb_cdc_line_coding *line);

/* EP0 SETUP state machine events. */
void usb_ep0_init(struct usb_ep0_ctx *ctx);
enum usb_ep0_action usb_ep0_on_setup(struct usb_ep0_ctx *ctx,
                                     const struct usb_setup_packet *req,
                                     const uint8_t **data, size_t *len);
enum usb_ep0_action usb_ep0_on_data_out(struct usb_ep0_ctx *ctx,
                                        const uint8_t *data, size_t len);
enum usb_ep0_action usb_ep0_on_status(struct usb_ep0_ctx *ctx);

/* TX/RX ring buffer operations. */
void usb_ring_init(struct usb_ring *ring, uint8_t *storage, size_t capacity);
bool usb_ring_push(struct usb_ring *ring, uint8_t byte);
bool usb_ring_pop(struct usb_ring *ring, uint8_t *byte);
bool usb_ring_push_bulk(struct usb_ring *ring, const uint8_t *src, size_t n);
bool usb_ring_pop_bulk(struct usb_ring *ring, uint8_t *dst, size_t n);
size_t usb_ring_length(const struct usb_ring *ring);
size_t usb_ring_space(const struct usb_ring *ring);
void usb_ring_clear(struct usb_ring *ring);
