/**
 * @file     usb_ring.c
 * @brief    Platform-agnostic USB TX/RX ring buffers over caller storage
 *
 * @details  The ring buffers wrap around their storage and reject overflow.
 * Bulk * operations are all-or-nothing so a partial transfer never leaves a
 * torn * payload in the ring (ADR_0061).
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

void usb_ring_init(struct usb_ring *ring, uint8_t *storage, size_t capacity) {
    ring->data = storage;
    ring->capacity = capacity;
    ring->head = 0u;
    ring->tail = 0u;
    ring->length = 0u;
}

size_t usb_ring_length(const struct usb_ring *ring) {
    return ring->length;
}

size_t usb_ring_space(const struct usb_ring *ring) {
    return ring->capacity - ring->length;
}

void usb_ring_clear(struct usb_ring *ring) {
    ring->head = 0u;
    ring->tail = 0u;
    ring->length = 0u;
}

bool usb_ring_push(struct usb_ring *ring, uint8_t byte) {
    if (ring->length == ring->capacity) {
        return false;
    }
    ring->data[ring->tail] = byte;
    ring->tail = (ring->tail + 1u) % ring->capacity;
    ring->length++;
    return true;
}

bool usb_ring_pop(struct usb_ring *ring, uint8_t *byte) {
    if (ring->length == 0u) {
        return false;
    }
    *byte = ring->data[ring->head];
    ring->head = (ring->head + 1u) % ring->capacity;
    ring->length--;
    return true;
}

bool usb_ring_push_bulk(struct usb_ring *ring, const uint8_t *src, size_t n) {
    if (n > usb_ring_space(ring)) {
        return false;
    }
    for (size_t i = 0u; i < n; i++) {
        ring->data[ring->tail] = src[i];
        ring->tail = (ring->tail + 1u) % ring->capacity;
    }
    ring->length += n;
    return true;
}

bool usb_ring_pop_bulk(struct usb_ring *ring, uint8_t *dst, size_t n) {
    if (n > ring->length) {
        return false;
    }
    for (size_t i = 0u; i < n; i++) {
        dst[i] = ring->data[ring->head];
        ring->head = (ring->head + 1u) % ring->capacity;
    }
    ring->length -= n;
    return true;
}
