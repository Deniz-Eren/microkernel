/**
 * @file     emmc2_sdhci.c
 * @brief    arm64 Ring 3 BCM2711 EMMC2/SDHCI block backend for blkdrv
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include "blk_backend.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/arch/cpu.h>
#include <sys/blk.h>
#include <sys/intr.h>
#include <sys/ipc.h>
#include <time.h>

/* need:: COMP_IPC_0015 */

/* BCM2711_PERIPH Sec 1.2: EMMC2 window 0xFE340000 (bus 0x7E340000) and the
 * legacy Arasan SDHCI window 0xFE300000 (bus 0x7E300000). */
#define EMMC2_BASE 0xFE340000ULL
#define EMMC1_BASE 0xFE300000ULL
#define EMMC_WINDOW_LEN 4096u

/* BCM2711_PERIPH Sec 6.3: EMMC2 interrupt SPI 126 on the GIC-400; the IRQ slots
 * index raw GIC INTIDs, so Ring 3 attaches INTID 32 + SPI. */
#define EMMC2_GIC_INTID 158u

/* SDHCI register offsets (SD Host Controller Simplified Specification v3.0). */
#define SDHC_SYSAD 0x00u
#define SDHC_BLKSIZE 0x04u
#define SDHC_BLKCNT 0x06u
#define SDHC_ARGUMENT 0x08u
#define SDHC_TRNMOD 0x0Cu
#define SDHC_CMDREG 0x0Eu
#define SDHC_RSPREG0 0x10u
#define SDHC_BDATA 0x20u
#define SDHC_PRNSTS 0x24u
#define SDHC_PWRCON 0x29u
#define SDHC_CLKCON 0x2Cu
#define SDHC_TIMEOUTCTL 0x2Eu
#define SDHC_SWRST 0x2Fu
#define SDHC_NORINTSTS 0x30u
#define SDHC_ERRINTSTS 0x32u
#define SDHC_NORINTSTSEN 0x34u
#define SDHC_NORINTSIGEN 0x38u
#define SDHC_CAPAB 0x40u

/* Command register response type encodings. */
#define SDHC_CMD_RSP_NONE 0x0000u
#define SDHC_CMD_RSP_136 0x0001u
#define SDHC_CMD_RSP_48 0x0002u
#define SDHC_CMD_RSP_48_BUSY 0x0003u
#define SDHC_CMD_CRC_CHECK 0x0008u
#define SDHC_CMD_IDX_CHECK 0x0010u
#define SDHC_CMD_DATA_PRESENT 0x0020u

/* Transfer mode register bits (SDHCI v3.0 Sec 2.2.5). */
#define SDHC_TRNS_BLKCNT_EN 0x0002u
#define SDHC_TRNS_ACMD12 0x0004u
#define SDHC_TRNS_READ 0x0010u
#define SDHC_TRNS_MULTI 0x0020u

/* Normal interrupt status bits. */
#define SDHC_NIS_CMDCMP 0x0001u
#define SDHC_NIS_TRSCMP 0x0002u
#define SDHC_NIS_WBUFRDY 0x0010u
#define SDHC_NIS_RBUFRDY 0x0020u
#define SDHC_NIS_ERR 0x8000u

/* Present state bits. */
#define SDHC_PRNSTS_CMD_INHIBIT 0x00000001u
#define SDHC_PRNSTS_DATA_INHIBIT 0x00000002u
#define SDHC_PRNSTS_SPACE_AVAILABLE 0x00000400u
#define SDHC_PRNSTS_DATA_AVAILABLE 0x00000800u
#define SDHC_PRNSTS_CARD_PRESENT 0x00010000u

/* Clock control bits and the 10-bit SDCLK frequency select field. */
#define SDHC_CLKCON_INT_EN 0x0001u
#define SDHC_CLKCON_INT_STABLE 0x0002u
#define SDHC_CLKCON_SDCLK_EN 0x0004u
#define SDHC_CAPAB_BASECLK_SHIFT 8u
#define SDHC_CAPAB_BASECLK_DEFAULT_MHZ 52u

/* Software reset bits (SDHCI v3.0 Sec 2.2.16). */
#define SDHC_SWRST_ALL 0x01u
#define SDHC_SWRST_CMD 0x02u
#define SDHC_SWRST_DAT 0x04u
#define SDHC_TIMEOUT_MAX 0x0Eu

/* Power control (SDHCI v3.0 Sec 2.2.11): bits [3:1] = 7 (3.3 V) and bit 0 = SD
 * bus power on -> (7 << 1) | 1 = 0x0F. */
#define SDHC_PWRCON_3V3_ON 0x0Fu

#define SDHC_BLOCK_LEN 512u
#define SDHC_BDATA_WORDS (SDHC_BLOCK_LEN / 4u)

#define CARD_OCR_HCS (1u << 30)
#define CARD_OCR_VDD_3V3 (1u << 21)
#define CARD_OCR_BUSY (1u << 31)
#define CARD_OCR_CCS (1u << 30)
#define CARD_ACMD41_MAX_TRIES 100u
#define CARD_R1_READY_FOR_DATA (1u << 8)
#define CARD_R1_STATE_SHIFT 9u
#define CARD_R1_STATE_MASK 0xFu
#define CARD_R1_STATE_TRAN 4u
/* SD Physical Layer Simplified Specification Sec 4.10.1 Table 4-42 (R1 Card
 * Status): Error (E) bits only (bits 31..26, 24..19, 16, 15, and 3). */
#define CARD_R1_ERROR_MASK                                                     \
    ((1u << 31) | (1u << 30) | (1u << 29) | (1u << 28) | (1u << 27) |          \
     (1u << 26) | (1u << 24) | (1u << 23) | (1u << 22) | (1u << 21) |          \
     (1u << 20) | (1u << 19) | (1u << 16) | (1u << 15) | (1u << 3))
#define CARD_FLUSH_MAX_POLLS 500u

typedef struct {
    volatile uint8_t *base;
    uint64_t irq_count;
    uint64_t capacity;
    uint32_t flush_count;
    uint32_t rca;
    int hc_addressing;
    int irq_chan;
    unsigned irq_line;
    uint8_t *bounce;
} emmc2_t;

static emmc2_t g_emmc;

static uint8_t rd8(uint32_t off) {
    return g_emmc.base[off];
}

static uint16_t rd16(uint32_t off) {
    volatile uint16_t *p = (volatile uint16_t *)(g_emmc.base + off);
    return *p;
}

static uint32_t rd32(uint32_t off) {
    volatile uint32_t *p = (volatile uint32_t *)(g_emmc.base + off);
    return *p;
}

static void wr8(uint32_t off, uint8_t v) {
    g_emmc.base[off] = v;
}

static void wr16(uint32_t off, uint16_t v) {
    volatile uint16_t *p = (volatile uint16_t *)(g_emmc.base + off);
    *p = v;
}

static void wr32(uint32_t off, uint32_t v) {
    volatile uint32_t *p = (volatile uint32_t *)(g_emmc.base + off);
    *p = v;
}

/* BCM2711_PERIPH Sec 1.3: order peripheral access with full system data
 * synchronization barriers at peripheral entry and exit points. */
static void barrier_out(void) {
    __asm__ volatile("dsb sy" ::: "memory");
}

static void barrier_in(void) {
    __asm__ volatile("dsb sy" ::: "memory");
}

/* The controller latches event bits that one write-back clear consumes, so
 * every wait keeps unread events in a latch: the command complete and the first
 * buffer ready event can assert in the same status read. */
static uint16_t g_status_latch;

/* Reset the CMD and DAT state machines after a transfer error so CMD_INHIBIT
 * and DATA_INHIBIT cannot stay stuck high (SDHCI v3.0 Sec 3.10.1). */
static void reset_error_lines(void) {
    g_status_latch = 0u;
    wr8(SDHC_SWRST, (uint8_t)(SDHC_SWRST_CMD | SDHC_SWRST_DAT));
    for (uint32_t guard = 0; guard < 100000u; guard++) {
        if ((rd8(SDHC_SWRST) & (SDHC_SWRST_CMD | SDHC_SWRST_DAT)) == 0u) {
            break;
        }
        arch_cpu_relax();
    }
}

/* Block on the dedicated IRQ pulse channel until the latched normal status
 * reports one of the wanted bits, an error, or the guard count expires. Unmask
 * the level-triggered GIC-400 SPI only after draining SDHC_NORINTSTS so a
 * still-asserted status bit cannot immediately re-trigger SPI 126. */
static long wait_status(uint16_t want) {
    int woke = 0;
    for (uint32_t guard = 0; guard < 200000u; guard++) {
        uint16_t nis = rd16(SDHC_NORINTSTS);
        if (nis != 0u) {
            wr16(SDHC_NORINTSTS, nis); /* W1C: clear every read bit */
            g_status_latch = (uint16_t)(g_status_latch | nis);
        }
        if ((g_status_latch & SDHC_NIS_ERR) != 0u) {
            uint16_t eis = rd16(SDHC_ERRINTSTS);
            if (eis != 0u) {
                wr16(SDHC_ERRINTSTS, eis);
            }
            g_status_latch = 0u;
            reset_error_lines();
            barrier_in();
            (void)IntrUnmask(g_emmc.irq_line);
            return -EIO;
        }
        if ((g_status_latch & want) != 0u) {
            /* Each latched event bit matches one GIC-400 interrupt delivery of
             * the shared SPI line, so the count tracks the handled controller
             * interrupts. */
            g_emmc.irq_count +=
                __builtin_popcount((unsigned)(g_status_latch & want));
            g_status_latch = (uint16_t)(g_status_latch & ~want);
            barrier_in();
            (void)IntrUnmask(g_emmc.irq_line);
            return want;
        }
        if (nis != 0u || woke != 0) {
            barrier_in();
            (void)IntrUnmask(g_emmc.irq_line);
            woke = 0;
        }
        ipc_pulse_t pulse = {0};
        ipc_recv_info_t info = {0};
        (void)ReceiveMsg(g_emmc.irq_chan, &pulse, sizeof(pulse), &info);
        woke = 1;
    }
    g_status_latch = 0u;
    reset_error_lines();
    barrier_in();
    (void)IntrUnmask(g_emmc.irq_line);
    return -ETIMEDOUT;
}

static int wait_cmd_idle(void) {
    for (uint32_t guard = 0; guard < 1000000u; guard++) {
        if ((rd32(SDHC_PRNSTS) & SDHC_PRNSTS_CMD_INHIBIT) == 0u) {
            return 0;
        }
        arch_cpu_relax();
    }
    return -ETIMEDOUT;
}

static int wait_host_idle(void) {
    for (uint32_t guard = 0; guard < 1000000u; guard++) {
        if ((rd32(SDHC_PRNSTS) &
             (SDHC_PRNSTS_CMD_INHIBIT | SDHC_PRNSTS_DATA_INHIBIT)) == 0u) {
            return 0;
        }
        arch_cpu_relax();
    }
    return -ETIMEDOUT;
}

/* Issue one command and wait for the command complete pulse (plus transfer
 * complete for R1b busy responses). Per SDHCI v3.0 Sec 3.7.1.1, non-data
 * non-busy commands (such as CMD13 SEND_STATUS) wait only on CMD_INHIBIT. */
static int send_cmd(uint8_t idx, uint32_t arg, uint16_t rsp_type,
                    uint16_t extra_flags, uint32_t *rsp) {
    int needs_dat = (rsp_type == SDHC_CMD_RSP_48_BUSY) ||
                    ((extra_flags & SDHC_CMD_DATA_PRESENT) != 0u);
    int idle_rc = needs_dat ? wait_host_idle() : wait_cmd_idle();
    if (idle_rc != 0) {
        return idle_rc;
    }
    barrier_out();
    wr32(SDHC_ARGUMENT, arg);
    wr16(SDHC_CMDREG,
         (uint16_t)((uint16_t)((uint16_t)idx << 8) | rsp_type | extra_flags));
    long st = wait_status(SDHC_NIS_CMDCMP);
    if (st < 0) {
        return (int)st;
    }
    if (rsp_type == SDHC_CMD_RSP_48_BUSY) {
        st = wait_status(SDHC_NIS_TRSCMP);
        if (st < 0) {
            return (int)st;
        }
    }
    if (rsp != NULL) {
        *rsp = rd32(SDHC_RSPREG0);
    }
    return 0;
}

/* Extract a field from the big-endian CSD byte image. CSD register bits are
 * numbered 127 (most significant bit of byte 0) down to 0. */
static uint32_t csd_bits(const uint8_t csd[15], uint32_t msb, uint32_t lsb) {
    uint32_t v = 0u;
    for (uint32_t b = msb;; b--) {
        uint32_t idx = 127u - b;
        uint32_t byte = idx / 8u;
        uint32_t bit = 7u - (idx % 8u);
        v = (v << 1) | ((csd[byte] >> bit) & 1u);
        if (b == lsb) {
            break;
        }
    }
    return v;
}

/* Program the SD clock from the capabilities base clock for a target frequency,
 * then enable the internal and SD clocks. */
static int set_clock(uint32_t target_hz) {
    uint32_t capab = rd32(SDHC_CAPAB);
    uint32_t base_mhz = (capab >> SDHC_CAPAB_BASECLK_SHIFT) & 0xFFu;
    if (base_mhz == 0u) {
        base_mhz = SDHC_CAPAB_BASECLK_DEFAULT_MHZ;
    }
    uint32_t base_hz = base_mhz * 1000000u;
    /* SDCLK = base / (2 * N) with the 10-bit N field across bits [15:8] and
     * [7:6] of the clock control register. */
    uint32_t div = (base_hz + (2u * target_hz) - 1u) / (2u * target_hz);
    if (div == 0u) {
        div = 1u;
    }
    if (div > 1023u) {
        div = 1023u;
    }
    uint32_t field = ((div & 0xFFu) << 8) | ((div >> 8) << 6);

    wr16(SDHC_CLKCON, 0u);
    for (uint32_t guard = 0; guard < 100000u; guard++) {
        if ((rd16(SDHC_CLKCON) & SDHC_CLKCON_INT_STABLE) == 0u) {
            break;
        }
        arch_cpu_relax();
    }
    wr16(SDHC_CLKCON, (uint16_t)(field | SDHC_CLKCON_INT_EN));
    for (uint32_t guard = 0; guard < 100000u; guard++) {
        if ((rd16(SDHC_CLKCON) & SDHC_CLKCON_INT_STABLE) != 0u) {
            break;
        }
        arch_cpu_relax();
    }
    if ((rd16(SDHC_CLKCON) & SDHC_CLKCON_INT_STABLE) == 0u) {
        return -EIO;
    }
    wr16(SDHC_CLKCON,
         (uint16_t)(field | SDHC_CLKCON_INT_EN | SDHC_CLKCON_SDCLK_EN));
    return 0;
}

/* Reset one SDHCI window, program the interrupt path, and run the SD card
 * identification sequence. Returns 0 when a card answered. On failure the
 * probed MMIO window and its pulse channel stay behind; the driver then probes
 * the fallback window into the same state. */
static int probe_window(uint64_t phys) {
    long va = VMMapMMIO(phys, EMMC_WINDOW_LEN, 0u);
    if (va < 0) {
        return -1;
    }
    g_emmc.base = (volatile uint8_t *)(uintptr_t)va;
    g_emmc.rca = 0u;
    g_emmc.hc_addressing = 0;
    g_emmc.capacity = 0u;
    g_emmc.irq_line = EMMC2_GIC_INTID;
    g_status_latch = 0u;

    /* A card on this bus reports the present state bits before reset; the
     * BCM2711 pending-insert behavior clears them in the QEMU model. */
    uint32_t prnsts = rd32(SDHC_PRNSTS);
    if ((prnsts & SDHC_PRNSTS_CARD_PRESENT) == 0u) {
        return -1;
    }

    /* Reset the controller before attaching or unmasking SPI 126 so leftover
     * firmware status bits cannot fire an interrupt before setup finishes. */
    wr8(SDHC_SWRST, SDHC_SWRST_ALL);
    for (uint32_t guard = 0; guard < 1000000u; guard++) {
        if (rd8(SDHC_SWRST) == 0u) {
            break;
        }
        arch_cpu_relax();
    }
    if (rd8(SDHC_SWRST) != 0u) {
        return -1;
    }

    if (g_emmc.irq_chan < 0) {
        int chan = (int)CreateChannel();
        if (chan < 0) {
            return -1;
        }
        if (AttachIntrEvent(g_emmc.irq_line, chan, PULSE_CODE_IRQ,
                            g_emmc.irq_line) != 0) {
            return -1;
        }
        g_emmc.irq_chan = chan;
    }
    if (IntrUnmask(g_emmc.irq_line) != 0) {
        return -1;
    }
    wr8(SDHC_TIMEOUTCTL, SDHC_TIMEOUT_MAX);
    wr8(SDHC_PWRCON, SDHC_PWRCON_3V3_ON);
    if (set_clock(400000u) != 0) {
        return -1;
    }

    /* Normal and error interrupt enables; the signal enables raise the GIC-400
     * SPI pulse line for the same events. */
    uint32_t stsen = (uint32_t)(SDHC_NIS_CMDCMP | SDHC_NIS_TRSCMP |
                                SDHC_NIS_WBUFRDY | SDHC_NIS_RBUFRDY) |
                     (0x03FFu << 16);
    wr32(SDHC_NORINTSTSEN, stsen);
    wr32(SDHC_NORINTSIGEN, stsen);

    /* Card identification: CMD0, CMD8 voltage check, ACMD41 polling. */
    if (send_cmd(0u, 0u, SDHC_CMD_RSP_NONE, 0u, NULL) != 0) {
        goto fail;
    }
    uint32_t rsp = 0u;
    if (send_cmd(8u, 0x1AAu, SDHC_CMD_RSP_48,
                 (uint16_t)(SDHC_CMD_CRC_CHECK | SDHC_CMD_IDX_CHECK),
                 &rsp) != 0) {
        goto fail;
    }
    if ((rsp & 0xFFFu) != 0x1AAu) {
        goto fail;
    }
    int ready = 0;
    for (uint32_t tries = 0; tries < CARD_ACMD41_MAX_TRIES; tries++) {
        if (send_cmd(55u, 0u, SDHC_CMD_RSP_48,
                     (uint16_t)(SDHC_CMD_CRC_CHECK | SDHC_CMD_IDX_CHECK),
                     NULL) != 0) {
            goto fail;
        }
        if (send_cmd(41u, (uint32_t)(CARD_OCR_HCS | CARD_OCR_VDD_3V3),
                     SDHC_CMD_RSP_48, 0u, &rsp) != 0) {
            goto fail;
        }
        if ((rsp & CARD_OCR_BUSY) != 0u) {
            ready = 1;
            break;
        }
        struct timespec delay = {0, 10000000L};
        (void)nanosleep(&delay, NULL);
    }
    if (ready == 0) {
        goto fail;
    }
    g_emmc.hc_addressing = ((rsp & CARD_OCR_CCS) != 0u) ? 1 : 0;

    /* CMD2 publishes the CID; CMD3 returns the published RCA. */
    if (send_cmd(2u, 0u, SDHC_CMD_RSP_136, SDHC_CMD_CRC_CHECK, NULL) != 0) {
        goto fail;
    }
    if (send_cmd(3u, 0u, SDHC_CMD_RSP_48,
                 (uint16_t)(SDHC_CMD_CRC_CHECK | SDHC_CMD_IDX_CHECK),
                 &rsp) != 0) {
        goto fail;
    }
    g_emmc.rca = rsp >> 16;
    if (g_emmc.rca == 0u) {
        goto fail;
    }

    /* CMD9 reads the CSD for the sector capacity, then CMD7 selects the card
     * and CMD16 sets the 512-byte block length for SDSC cards. */
    if (send_cmd(9u, g_emmc.rca << 16, SDHC_CMD_RSP_136, SDHC_CMD_CRC_CHECK,
                 NULL) != 0) {
        goto fail;
    }
    uint8_t csd[15];
    csd[0] = (uint8_t)(rd32(SDHC_RSPREG0 + 0x0Cu) >> 16);
    csd[1] = (uint8_t)(rd32(SDHC_RSPREG0 + 0x0Cu) >> 8);
    csd[2] = (uint8_t)rd32(SDHC_RSPREG0 + 0x0Cu);
    csd[3] = (uint8_t)(rd32(SDHC_RSPREG0 + 0x08u) >> 24);
    csd[4] = (uint8_t)(rd32(SDHC_RSPREG0 + 0x08u) >> 16);
    csd[5] = (uint8_t)(rd32(SDHC_RSPREG0 + 0x08u) >> 8);
    csd[6] = (uint8_t)rd32(SDHC_RSPREG0 + 0x08u);
    csd[7] = (uint8_t)(rd32(SDHC_RSPREG0 + 0x04u) >> 24);
    csd[8] = (uint8_t)(rd32(SDHC_RSPREG0 + 0x04u) >> 16);
    csd[9] = (uint8_t)(rd32(SDHC_RSPREG0 + 0x04u) >> 8);
    csd[10] = (uint8_t)rd32(SDHC_RSPREG0 + 0x04u);
    csd[11] = (uint8_t)(rd32(SDHC_RSPREG0) >> 24);
    csd[12] = (uint8_t)(rd32(SDHC_RSPREG0) >> 16);
    csd[13] = (uint8_t)(rd32(SDHC_RSPREG0) >> 8);
    csd[14] = (uint8_t)rd32(SDHC_RSPREG0);
    uint32_t structure = csd_bits(csd, 127u, 126u);
    uint64_t bytes = 0u;
    if (structure == 1u) {
        /* CSD v2.0 (SDHC/SDXC): 22-bit C_SIZE [69:48] in 512 KiB units. */
        uint32_t c_size = csd_bits(csd, 69u, 48u);
        bytes = ((uint64_t)c_size + 1u) << 19;
    } else if (structure == 2u) {
        /* CSD v3.0 (SDUC): 28-bit C_SIZE [75:48] in 512 KiB units. */
        uint32_t c_size = csd_bits(csd, 75u, 48u);
        bytes = ((uint64_t)c_size + 1u) << 19;
    } else if (structure == 0u) {
        /* CSD v1.0 (SDSC): C_SIZE, C_SIZE_MULT, and READ_BL_LEN. */
        uint32_t c_size = csd_bits(csd, 73u, 62u);
        uint32_t mult = csd_bits(csd, 49u, 47u);
        uint32_t bl_len = csd_bits(csd, 83u, 80u);
        bytes = ((uint64_t)c_size + 1u) << (uint32_t)(mult + 2u + bl_len);
    } else {
        /* CSD_STRUCTURE 3 is reserved (also catches an all-ones bus read). */
        goto fail;
    }
    g_emmc.capacity = bytes / SDHC_BLOCK_LEN;
    /* Standard 32-bit SDHCI sector arguments address up to 2^32 sectors. */
    if (g_emmc.capacity > 0x100000000ULL) {
        g_emmc.capacity = 0x100000000ULL;
    }
    if (g_emmc.capacity < 64u) {
        goto fail;
    }

    if (send_cmd(7u, g_emmc.rca << 16, SDHC_CMD_RSP_48_BUSY,
                 (uint16_t)(SDHC_CMD_CRC_CHECK | SDHC_CMD_IDX_CHECK),
                 NULL) != 0) {
        goto fail;
    }
    if (g_emmc.hc_addressing == 0 &&
        send_cmd(16u, SDHC_BLOCK_LEN, SDHC_CMD_RSP_48,
                 (uint16_t)(SDHC_CMD_CRC_CHECK | SDHC_CMD_IDX_CHECK),
                 NULL) != 0) {
        goto fail;
    }
    if (set_clock(25000000u) != 0) {
        goto fail;
    }
    return 0;

fail:
    wr32(SDHC_NORINTSIGEN, 0u);
    wr32(SDHC_NORINTSTSEN, 0u);
    barrier_out();
    g_status_latch = 0u;
    return -1;
}

int blk_backend_init(void) {
    memset(&g_emmc, 0, sizeof(g_emmc));
    g_emmc.irq_chan = -1;

    /* BCM2711 EMMC2 window first; the Arasan SDHCI window is the fallback that
     * carries the card in the QEMU raspi4b model. Both share SPI 126. */
    int probed = 0;
    uint64_t base = EMMC2_BASE;
    if (probe_window(EMMC2_BASE) == 0) {
        probed = 1;
    } else if (probe_window(EMMC1_BASE) == 0) {
        probed = 1;
        base = EMMC1_BASE;
    }
    if (probed == 0) {
        return -1;
    }

    /* Physically contiguous page-aligned bounce buffer for block data. */
    uint64_t bounce_phys = 0u;
    long bounce_va = DMAAlloc(SDHC_BLOCK_LEN * BLK_MAX_SECTORS, &bounce_phys);
    if (bounce_va < 0 || bounce_phys == 0u) {
        return -1;
    }
    g_emmc.bounce = (uint8_t *)(uintptr_t)bounce_va;
    memset(g_emmc.bounce, 0, (size_t)(SDHC_BLOCK_LEN * BLK_MAX_SECTORS));

    printf("[OK] blkdrv %s SDHCI ready: base=0x%08llX intid=%u"
           " sectors=%llu%s\n",
           base == EMMC2_BASE ? "EMMC2" : "EMMC", (unsigned long long)base,
           (unsigned)EMMC2_GIC_INTID, (unsigned long long)g_emmc.capacity,
           g_emmc.hc_addressing != 0 ? " hc" : " sc");
    return 0;
}

uint64_t blk_backend_capacity(void) {
    return g_emmc.capacity;
}

uint64_t blk_backend_irq_count(void) {
    return g_emmc.irq_count;
}

uint32_t blk_backend_flush_count(void) {
    return g_emmc.flush_count;
}

/* Verify SD card programming completion via CMD13 (SEND_STATUS) until the card
 * reports READY_FOR_DATA in the tran state (SD Physical Layer Spec Sec 4.7.4).
 * CMD13 checks only CMD_INHIBIT so it can poll while DAT0 is busy in prg. */
int blk_backend_flush(void) {
    struct timespec backoff = {.tv_sec = 0, .tv_nsec = 1000000L}; /* 1 ms */
    barrier_out();
    for (uint32_t tries = 0u; tries < CARD_FLUSH_MAX_POLLS; tries++) {
        uint32_t rsp = 0u;
        int rc =
            send_cmd(13u, g_emmc.rca << 16, SDHC_CMD_RSP_48,
                     (uint16_t)(SDHC_CMD_CRC_CHECK | SDHC_CMD_IDX_CHECK), &rsp);
        if (rc != 0) {
            return rc;
        }
        if ((rsp & CARD_R1_ERROR_MASK) != 0u) {
            reset_error_lines();
            return -EIO;
        }
        uint32_t state = (rsp >> CARD_R1_STATE_SHIFT) & CARD_R1_STATE_MASK;
        if ((rsp & CARD_R1_READY_FOR_DATA) != 0u &&
            state == CARD_R1_STATE_TRAN) {
            barrier_in();
            g_emmc.flush_count++;
            return 0;
        }
        (void)clock_nanosleep(CLOCK_MONOTONIC, 0, &backoff, NULL);
    }
    return -ETIMEDOUT;
}

/* Move one 512-byte block through the Buffer Data Port in PIO mode. */
static int pio_block(int is_write, uint8_t *block) {
    uint16_t ready_bit = is_write ? SDHC_NIS_WBUFRDY : SDHC_NIS_RBUFRDY;
    long st = wait_status(ready_bit);
    if (st < 0) {
        return (int)st;
    }
    uint32_t state_bit =
        is_write ? SDHC_PRNSTS_SPACE_AVAILABLE : SDHC_PRNSTS_DATA_AVAILABLE;
    if ((rd32(SDHC_PRNSTS) & state_bit) == 0u) {
        return -EIO;
    }
    if (is_write) {
        barrier_out();
        for (uint32_t w = 0; w < SDHC_BDATA_WORDS; w++) {
            uint32_t v;
            __builtin_memcpy(&v, block + w * 4u, sizeof(v));
            wr32(SDHC_BDATA, v);
        }
    } else {
        for (uint32_t w = 0; w < SDHC_BDATA_WORDS; w++) {
            uint32_t v = rd32(SDHC_BDATA);
            __builtin_memcpy(block + w * 4u, &v, sizeof(v));
        }
        barrier_in();
    }
    return 0;
}

int blk_backend_io(int is_write, uint64_t lba, uint32_t count, void *buf) {
    if (count == 0u || count > BLK_MAX_SECTORS || lba >= g_emmc.capacity ||
        count > g_emmc.capacity - lba) {
        return -EINVAL;
    }
    uint32_t nbytes = count * SDHC_BLOCK_LEN;

    if (is_write) {
        memcpy(g_emmc.bounce, buf, nbytes);
    } else {
        memset(g_emmc.bounce, 0, nbytes);
    }

    uint8_t cmd = is_write ? (uint8_t)((count > 1u) ? 25u : 24u)
                           : (uint8_t)((count > 1u) ? 18u : 17u);
    uint64_t addr =
        g_emmc.hc_addressing != 0 ? lba : (uint64_t)lba * SDHC_BLOCK_LEN;
    if (addr > 0xFFFFFFFFULL) {
        return -EINVAL;
    }
    uint16_t trnmod =
        (uint16_t)((is_write ? 0u : SDHC_TRNS_READ) |
                   (count > 1u ? (uint16_t)(SDHC_TRNS_BLKCNT_EN |
                                            SDHC_TRNS_MULTI | SDHC_TRNS_ACMD12)
                               : 0u));

    int idle_rc = wait_host_idle();
    if (idle_rc != 0) {
        return idle_rc;
    }
    barrier_out();
    g_status_latch = 0u;
    wr32(SDHC_BLKSIZE, ((uint32_t)count << 16) | SDHC_BLOCK_LEN);
    wr32(SDHC_ARGUMENT, (uint32_t)addr);
    wr16(SDHC_TRNMOD, trnmod);
    wr16(SDHC_CMDREG,
         (uint16_t)((uint16_t)((uint16_t)cmd << 8) | SDHC_CMD_RSP_48 |
                    (uint16_t)(SDHC_CMD_CRC_CHECK | SDHC_CMD_IDX_CHECK |
                               SDHC_CMD_DATA_PRESENT)));

    long st = wait_status(SDHC_NIS_CMDCMP);
    if (st < 0) {
        return (int)st;
    }
    uint32_t rsp = rd32(SDHC_RSPREG0);
    if ((rsp & CARD_R1_ERROR_MASK) != 0u) {
        reset_error_lines();
        return -EIO;
    }

    for (uint32_t b = 0; b < count; b++) {
        int rc = pio_block(is_write, g_emmc.bounce + b * SDHC_BLOCK_LEN);
        if (rc != 0) {
            reset_error_lines();
            return rc;
        }
    }

    st = wait_status(SDHC_NIS_TRSCMP);
    if (st < 0) {
        return (int)st;
    }
    if (!is_write) {
        barrier_in();
        memcpy(buf, g_emmc.bounce, nbytes);
    }
    return 0;
}
