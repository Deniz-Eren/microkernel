/**
 * @file     console.h
 * @brief    Compile-time kernel console backend interface (ADR_0058)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

/* need:: ICD_BOOT_0003 */

#include <stddef.h>
#include <stdint.h>

/* The active console backend is a compile-time selection. Each architecture
 * build sets MICROKERNEL_CONSOLE_BACKEND to the console_backend_t symbol that
 * cmake/arch/<arch>.cmake provides. QEMU builds select the debug UART backend.
 * Hardware builds for boards without a debug UART can select the USB CDC
 * console backend (EARLY_USB_CDC_CONSOLE, ADR_0058).
 */
struct console_backend {
    const char *name;
    void (*init)(void);
    void (*putc)(char c);
    void (*write)(const char *s, size_t n);
    void (*write_raw)(const char *s, size_t n);
};

typedef struct console_backend console_backend_t;

#ifndef MICROKERNEL_CONSOLE_BACKEND
#error "MICROKERNEL_CONSOLE_BACKEND is not set (cmake/arch/<arch>.cmake)"
#endif

extern const console_backend_t MICROKERNEL_CONSOLE_BACKEND;

const console_backend_t *console_backend(void);
void console_backend_init(void);
