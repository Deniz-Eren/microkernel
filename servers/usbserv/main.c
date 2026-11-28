/**
 * @file     main.c
 * @brief    Ring 3 DWC2 USB device server entry point
 *
 * @details  The server attaches the board DWC2 controller, binds the core
 * interrupt to an IPC channel, and dispatches IRQ pulses to the PIO core. The
 * process uses the `CAP_SYS_INTR` MMIO and IRQ mechanisms and carries no
 * service registration until the hardware bring-up phase starts
 * ({need}`ADR_0061`, {need}`WDR_0011`).
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_IPC_0024 */

#include <stdint.h>
#include <stdio.h>
#include <sys/intr.h>
#include <sys/ipc.h>
#include "board_bcm2711.h"

static struct dwc2_dev g_dev;

int main(void) {
    if (dwc2_bcm2711_attach(&g_dev) != 0) {
        printf("[FAIL] usbserv cannot map the DWC2 MMIO window\n");
        return 1;
    }

    int chan = (int)CreateChannel();
    if (chan < 0) {
        printf("[FAIL] usbserv CreateChannel failed\n");
        return 1;
    }
    uint32_t irq = dwc2_bcm2711_irq();
    if (AttachIntrEvent(irq, chan, PULSE_CODE_IRQ, irq) != 0) {
        printf("[FAIL] usbserv AttachIntrEvent(%u) failed\n", (unsigned)irq);
        return 1;
    }
    if (IntrUnmask(irq) != 0) {
        printf("[FAIL] usbserv IntrUnmask(%u) failed\n", (unsigned)irq);
        return 1;
    }

    for (;;) {
        ipc_pulse_t pulse = {0};
        ipc_recv_info_t info = {0};
        long msgid = ReceiveMsg(chan, &pulse, sizeof(pulse), &info);
        if (msgid == 0 && pulse.code == PULSE_CODE_IRQ && pulse.value == irq) {
            (void)dwc2_irq(&g_dev);
            if (IntrUnmask(irq) != 0) {
                printf("[FAIL] usbserv IntrUnmask(%u) failed\n", (unsigned)irq);
                return 1;
            }
        }
    }
}
