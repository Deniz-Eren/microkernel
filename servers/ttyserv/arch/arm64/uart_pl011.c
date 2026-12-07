/**
 * @file     uart_pl011.c
 * @brief    arm64 (BCM2711) PL011 UART hardware backend for Ring 3 ttyserv
 *
 * @details  The backend maps the BCM2711 UART0 (PL011) MMIO window through the
 * `CAP_SYS_INTR` `VMMapMMIO` mechanism, verifies the GIC-400 SPI to IPC pulse
 * path with the PL011 loopback mode, and serves TX through the kernel console
 * lock so Ring 3 writes serialize against Ring 0 `printk` output. Register
 * offsets and bit positions target the PL011 TRM (DDI 0183G) and the BCM2711
 * UART0 window at bus address `0x7E201000` (`0xFE201000`).
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <stdint.h>
#include <stdio.h>
#include <sys/fd.h>
#include <sys/intr.h>
#include <sys/ipc.h>
#include <sys/microkernel.h>
#include "uart_backend.h"

/* need:: COMP_IPC_0010 */

/* PL011 register block (byte offsets from the MMIO window base). */
#define PL011_DR 0x00u   /* data register */
#define PL011_FR 0x18u   /* flag register */
#define PL011_IBRD 0x24u /* integer baud rate divisor */
#define PL011_FBRD 0x28u /* fractional baud rate divisor */
#define PL011_LCRH 0x2Cu /* line control */
#define PL011_CR 0x30u   /* control */
#define PL011_IMSC 0x38u /* interrupt mask */
#define PL011_ICR 0x44u  /* interrupt clear */

#define PL011_FR_BUSY 0x08u /* UART busy transmitting */
#define PL011_FR_RXFE 0x10u /* receive FIFO empty */
#define PL011_FR_TXFF 0x20u /* transmit FIFO full */
#define PL011_CR_UARTEN 0x001u
#define PL011_CR_LBE 0x080u /* loopback: TXD feeds RXD */
#define PL011_CR_TXE 0x100u
#define PL011_CR_RXE 0x200u
#define PL011_LCRH_FEN 0x10u
#define PL011_LCRH_WLEN_8 0x60u
#define PL011_IMSC_RXIM 0x010u /* receive interrupt */
#define PL011_IMSC_RTIM 0x040u /* receive timeout interrupt */
#define PL011_ICR_ALL 0x7FFu

/* 115200 baud divisors for the 48 MHz BCM2711 PL011 UART clock: 48,000,000 /
 * (16 * 115200) = 26.04167 -> IBRD=26, FBRD=3. */
#define PL011_IBRD_115200 26u
#define PL011_FBRD_115200 3u

/* BCM2711 UART0 MMIO window (bus 0x7E201000 maps to 0xFE201000). */
#define PL011_CONSOLE_BASE 0xFE201000u
#define PL011_MMIO_SIZE 0x1000u

static volatile uint32_t *g_uart_mmio;
static uint32_t g_uart_base;

static uint32_t pl011_rd(unsigned offset) {
    return g_uart_mmio[offset >> 2];
}

static void pl011_wr(unsigned offset, uint32_t value) {
    g_uart_mmio[offset >> 2] = value;
}

void tty_uart_write(const uint8_t *buf, size_t len) {
    if (!buf || len == 0u) {
        return;
    }
    /* Serialize console-UART TX against Ring 0 printk() under the kernel
     * console lock, preserving Ring 3 OPOST/ONLCR processing. */
    if (g_uart_base == PL011_CONSOLE_BASE) {
        size_t off = 0u;
        while (off < len) {
            size_t chunk = len - off;
            if (chunk > 1024u) {
                chunk = 1024u;
            }
            long r = __sys5(SYS_FD_OP, FD_OP_CONSOLE_TX,
                            (long)(uintptr_t)(buf + off), (long)chunk, 0, 0);
            if (r <= 0) {
                break;
            }
            off += (size_t)r;
        }
        return;
    }
    for (size_t i = 0; i < len; i++) {
        while ((pl011_rd(PL011_FR) & PL011_FR_TXFF) != 0u) {
        }
        pl011_wr(PL011_DR, (uint32_t)buf[i]);
    }
}

void tty_uart_putc(uint8_t c) {
    tty_uart_write(&c, 1u);
}

int tty_uart_getc(uint8_t *out) {
    if (!g_uart_mmio || (pl011_rd(PL011_FR) & PL011_FR_RXFE) != 0u) {
        return 0;
    }
    *out = (uint8_t)(pl011_rd(PL011_DR) & 0xFFu);
    return 1;
}

int tty_uart_init(uint32_t base, uint32_t irq, int chan) {
    long va = VMMapMMIO(base, PL011_MMIO_SIZE, 0u);
    if (va < 0) {
        printf("[FAIL] ttyserv VMMapMMIO(0x%x) failed\n", base);
        return -1;
    }
    g_uart_base = base;
    g_uart_mmio = (volatile uint32_t *)(uintptr_t)va;

    /* Program 115200 8N1 with FIFOs: wait for the busy flag to clear, disable
     * the UART, set the divisors, then re-enable TX and RX. */
    while ((pl011_rd(PL011_FR) & PL011_FR_BUSY) != 0u) {
    }
    pl011_wr(PL011_CR, 0u);
    pl011_wr(PL011_IMSC, 0u);
    pl011_wr(PL011_ICR, PL011_ICR_ALL);
    pl011_wr(PL011_IBRD, PL011_IBRD_115200);
    pl011_wr(PL011_FBRD, PL011_FBRD_115200);
    pl011_wr(PL011_LCRH, PL011_LCRH_FEN | PL011_LCRH_WLEN_8);
    pl011_wr(PL011_CR, PL011_CR_UARTEN | PL011_CR_TXE | PL011_CR_RXE);

    if (AttachIntrEvent(irq, chan, PULSE_CODE_IRQ, irq) != 0) {
        printf("[FAIL] ttyserv AttachIntrEvent(%u) failed\n", irq);
        return -1;
    }

    /* Enable the RX and receive-timeout interrupts, then verify the GIC-400 SPI
     * -> IPC pulse path with a 1-byte PL011 loopback (LBE routes TXD to RXD
     * inside the UART). Under SMP the other CPUs keep writing console printk
     * bytes onto the same TX line, so loopback bytes and the marker share the
     * 16-byte RX FIFO: drain stale bytes first, and after every delivered pulse
     * re-arm the masked line and send a fresh marker for the next wait.
     */
    pl011_wr(PL011_IMSC, PL011_IMSC_RXIM | PL011_IMSC_RTIM);
    pl011_wr(PL011_CR,
             PL011_CR_UARTEN | PL011_CR_TXE | PL011_CR_RXE | PL011_CR_LBE);
    uint8_t discard = 0;
    while (tty_uart_getc(&discard)) {
    }
    pl011_wr(PL011_DR, 0x5Au);

    int ok = 0;
    for (int tries = 0; tries < 8 && !ok; tries++) {
        ipc_pulse_t pulse = {0};
        ipc_recv_info_t info = {0};
        long msgid = ReceiveMsg(chan, &pulse, sizeof(pulse), &info);
        if (msgid == 0 && pulse.code == PULSE_CODE_IRQ && pulse.value == irq) {
            uint8_t b = 0;
            while (tty_uart_getc(&b)) {
                if (b == 0x5Au) {
                    ok = 1;
                }
            }
        }
        if (!ok) {
            /* The kernel masked the line after the pulse; re-arm it so the next
             * loopback byte can raise a fresh RX interrupt, drain any
             * concurrent printk loopback bytes, and send a new marker. */
            (void)IntrUnmask(irq);
            while (tty_uart_getc(&discard)) {
            }
            pl011_wr(PL011_DR, 0x5Au);
        }
    }

    /* Leave normal operation: no loopback, keep the RX interrupts armed, and
     * drain any loopback or boot printk bytes that landed in the RX FIFO. */
    pl011_wr(PL011_CR, PL011_CR_UARTEN | PL011_CR_TXE | PL011_CR_RXE);
    while (tty_uart_getc(&discard)) {
    }
    (void)IntrUnmask(irq);
    if (!ok) {
        printf("[FAIL] ttyserv UART IRQ %u loopback self-test failed\n", irq);
        return -1;
    }
    printf("[OK] ttyserv handled UART0 IRQ %u pulse via GIC-400\n", irq);
    printf("[OK] ttyserv configured UART base=0x%x intid=%u (OPOST/ECHO "
           "active)\n",
           base, irq);
    return 0;
}
