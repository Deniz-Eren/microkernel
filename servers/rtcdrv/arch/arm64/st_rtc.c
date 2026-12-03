/**
 * @file     st_rtc.c
 * @brief    Ring 3 BCM2711 System Timer driver with VMMapMMIO and IRQ pulses
 *
 * @details  The driver maps the BCM2711 System Timer MMIO window through the
 * `CAP_SYS_INTR` `VMMapMMIO` mechanism, arms compare channel 3, and services
 * the GIC-400 match interrupts (SPI 67 -> INTID 99) through IPC pulses.
 * Register offsets and bit positions target the BCM2711 ARM Peripherals
 * document; the timer counter runs at 1 MHz. The service protocol matches the
 * x86-64 CMOS driver so `/dev/rtc` clients stay portable.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/intr.h>
#include <sys/ipc.h>

/* need:: COMP_IPC_0004 */

/* BCM2711 System Timer register block (byte offsets from 0xFE003000). */
#define ST_BASE 0xFE003000ull
#define ST_SIZE 0x1000ull
#define ST_CS 0x00u  /* status: write 1 to clear a match flag */
#define ST_CLO 0x04u /* counter low (1 MHz) */
#define ST_CHI 0x08u /* counter high */
#define ST_C3 0x18u  /* compare channel 3 */

#define ST_CS_M3 (1u << 3)   /* match channel 3 flag */
#define ST_DEFAULT_INTID 99u /* GIC-400 SPI 67 + 32 */

#define RTC_MAGIC 0x52544331u  /* "RTC1" */
#define ST_IRQ_INTERVAL 50000u /* 50 ms between match pulses */

static volatile uint32_t *g_st_mmio;
static uint32_t g_st_intid = ST_DEFAULT_INTID;

typedef struct {
    uint32_t irq_count;
    uint8_t hour;
    uint8_t min;
    uint8_t sec;
    uint8_t pad;
} rtc_reply_hdr_t;

static uint32_t st_rd(unsigned offset) {
    return g_st_mmio[offset >> 2];
}

static void st_wr(unsigned offset, uint32_t value) {
    g_st_mmio[offset >> 2] = value;
}

static void st_arm_compare(uint32_t interval) {
    st_wr(ST_C3, st_rd(ST_CLO) + interval);
}

static int register_rtc_service(int chanid) {
    int nconn = (int)OpenConnection(1, 1);
    if (nconn < 0) {
        return -1;
    }
    name_msg_t nm = {0};
    nm.type = NAME_MSG_ATTACH;
    nm.chanid = (uint32_t)chanid;
    memcpy(nm.path, "/dev/rtc", sizeof("/dev/rtc"));
    name_reply_t nr = {0};
    long s = SendMsg(nconn, &nm, sizeof(nm), &nr, sizeof(nr));
    CloseConnection(nconn);
    return (s < 0 || nr.err != 0) ? -1 : 0;
}

int main(int argc, char **argv) {
    for (int i = 1; i + 1 < argc; i++) {
        if (strcmp(argv[i], "-i") == 0) {
            unsigned long irq = strtoul(argv[++i], NULL, 0);
            if (irq >= 32UL && irq < 256UL) {
                g_st_intid = (uint32_t)irq;
            }
        }
    }

    long va = VMMapMMIO(ST_BASE, ST_SIZE, 0u);
    if (va < 0) {
        printf("[FAIL] rtcdrv VMMapMMIO(0x%llx) failed\n",
               (unsigned long long)ST_BASE);
        return 1;
    }
    g_st_mmio = (volatile uint32_t *)(uintptr_t)va;
    printf("[OK] rtcdrv mapped System Timer MMIO at 0x%llx\n",
           (unsigned long long)ST_BASE);

    int chan = (int)CreateChannel();
    if (chan < 0) {
        printf("[FAIL] rtcdrv CreateChannel failed\n");
        return 1;
    }
    if (AttachIntrEvent(g_st_intid, chan, PULSE_CODE_IRQ, g_st_intid) != 0) {
        printf("[FAIL] rtcdrv AttachIntrEvent(%u) failed\n", g_st_intid);
        return 1;
    }

    /* Arm compare channel 3 and wait for 3 hardware IRQ pulses delivered via
     * IPC. Each pulse clears the CS match flag, re-arms the compare, and
     * re-enables the GIC line through IntrUnmask. */
    st_arm_compare(ST_IRQ_INTERVAL);
    uint32_t irq_count = 0;
    while (irq_count < 3u) {
        ipc_pulse_t pulse = {0};
        ipc_recv_info_t info = {0};
        long msgid = ReceiveMsg(chan, &pulse, sizeof(pulse), &info);
        if (msgid == 0 && pulse.code == PULSE_CODE_IRQ &&
            pulse.value == g_st_intid) {
            st_wr(ST_CS, ST_CS_M3); /* acknowledge the match interrupt */
            st_arm_compare(ST_IRQ_INTERVAL);
            irq_count++;
            if (irq_count < 3u) {
                if (IntrUnmask(g_st_intid) != 0) {
                    printf("[FAIL] rtcdrv IntrUnmask(%u) failed\n", g_st_intid);
                    return 1;
                }
            }
        }
    }
    printf("[OK] rtcdrv handled %u hardware IRQ %u events via IPC\n", irq_count,
           g_st_intid);

    /* Disarm the compare so the quiet service loop stops the pulse stream. */
    st_wr(ST_CS, ST_CS_M3);

    if (register_rtc_service(chan) != 0) {
        printf("[FAIL] rtcdrv failed to register /dev/rtc\n");
        return 1;
    }
    printf("[OK] rtcdrv registered /dev/rtc (chanid=%d)\n", chan);

    /* Serve client requests using ReadMsgV and WriteMsgV scatter-gather IPC.
     * The 1 MHz counter stands in for the wall clock fields. */
    for (;;) {
        ipc_recv_info_t info = {0};
        long msgid = ReceiveMsg(chan, (void *)0, 0, &info);
        if (msgid <= 0) {
            continue;
        }
        uint32_t magic = 0;
        char tag[16];
        memset(tag, 0, sizeof(tag));
        ipc_iov_t riov[2] = {
            {.base = &magic, .len = sizeof(magic)},
            {.base = tag, .len = sizeof(tag)},
        };
        long rlen = ReadMsgV((int)msgid, 0, riov, 2);
        if (rlen != (long)(sizeof(magic) + sizeof(tag)) || magic != RTC_MAGIC) {
            ReplyMsg((int)msgid, (void *)0, 0);
            continue;
        }
        tag[sizeof(tag) - 1] = '\0';

        uint64_t now = ((uint64_t)st_rd(ST_CHI) << 32) | st_rd(ST_CLO);
        rtc_reply_hdr_t hdr = {
            .irq_count = irq_count,
            .hour = (uint8_t)((now / 3600000000ull) % 24ull),
            .min = (uint8_t)((now / 60000000ull) % 60ull),
            .sec = (uint8_t)((now / 1000000ull) % 60ull),
            .pad = 0,
        };
        ipc_iov_t wiov[2] = {
            {.base = &hdr, .len = sizeof(hdr)},
            {.base = tag, .len = sizeof(tag)},
        };
        (void)WriteMsgV((int)msgid, 0, wiov, 2);
        ReplyMsg((int)msgid, (void *)0, 0);
    }
    return 0;
}
