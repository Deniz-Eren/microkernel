/**
 * @file     pl011.c
 * @brief    BCM2711 PL011 UART console backend (0xFE201000, QEMU -serial stdio)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_BOOT_0007 */

#include <stddef.h>
#include <stdint.h>
#include <kernel/console.h>

/* BCM2711 PL011 register block (bus address 0x7E201000 maps to 0xFE201000).
 */
#define PL011_BASE 0xFE201000UL
#define PL011_DR 0x00u   /* data register */
#define PL011_FR 0x18u   /* flag register */
#define PL011_IBRD 0x24u /* integer baud rate divisor */
#define PL011_FBRD 0x28u /* fractional baud rate divisor */
#define PL011_LCRH 0x2Cu /* line control */
#define PL011_CR 0x30u   /* control */
#define PL011_IMSC 0x38u /* interrupt mask */

#define PL011_FR_BUSY 0x08u /* UART busy transmitting */
#define PL011_FR_TXFF 0x20u /* transmit FIFO full */
#define PL011_CR_UARTEN 0x001u
#define PL011_CR_TXE 0x100u
#define PL011_CR_RXE 0x200u
#define PL011_LCRH_FEN 0x10u
#define PL011_LCRH_WLEN_8 0x60u

/* 115200 baud divisors for the 48 MHz BCM2711 PL011 UART clock: 48,000,000 /
 * (16 * 115200) = 26.04167 -> IBRD=26, FBRD=3. */
#define PL011_IBRD_115200 26u
#define PL011_FBRD_115200 3u

static volatile uint32_t *pl011_reg(unsigned offset) {
    return (volatile uint32_t *)(PL011_BASE + offset);
}

static void pl011_init(void) {
    /* Wait for any in-flight transmit, disable the UART, program 115200 8N1
     * with FIFOs enabled, and re-enable TX and RX. */
    while ((*pl011_reg(PL011_FR) & PL011_FR_BUSY) != 0u) {
    }
    *pl011_reg(PL011_CR) = 0u;
    *pl011_reg(PL011_IMSC) = 0u;
    *pl011_reg(PL011_IBRD) = PL011_IBRD_115200;
    *pl011_reg(PL011_FBRD) = PL011_FBRD_115200;
    *pl011_reg(PL011_LCRH) = PL011_LCRH_FEN | PL011_LCRH_WLEN_8;
    *pl011_reg(PL011_CR) = PL011_CR_UARTEN | PL011_CR_TXE | PL011_CR_RXE;
}

static void pl011_putc(char c) {
    while ((*pl011_reg(PL011_FR) & PL011_FR_TXFF) != 0u) {
    }
    *pl011_reg(PL011_DR) = (uint32_t)(uint8_t)c;
}

static void pl011_write(const char *s, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (s[i] == '\n') {
            pl011_putc('\r');
        }
        pl011_putc(s[i]);
    }
}

static void pl011_write_raw(const char *s, size_t n) {
    for (size_t i = 0; i < n; i++) {
        pl011_putc(s[i]);
    }
}

/* Compile-time console backend for arm64 QEMU raspi4b builds
 * (cmake/arch/arm64.cmake, ADR_0061).
 */
const console_backend_t console_backend_pl011 = {
    .name = "pl011",
    .init = pl011_init,
    .putc = pl011_putc,
    .write = pl011_write,
    .write_raw = pl011_write_raw,
};
