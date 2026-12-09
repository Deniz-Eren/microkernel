/**
 * @file     dwc2_host.c
 * @brief    Ring 3 DWC2 host-mode core for BCM2711 (channels, control, bulk)
 *
 * @details  The core follows the Synopsys DWC_otg host programming flow
 * referenced by `BCM2711_PERIPH` Ch. 13: AHB idle check, core soft reset,
 * force-host mode with 8-bit UTMI+ turnaround, FIFO flush, HCFG clock setup,
 * global and channel interrupt masks, root port power, reset, enable, and
 * recovery timing, and per-channel DMA transfers with EL0 cache maintenance and
 * BCM2711 legacy bus-alias addressing ({need}`COMP_IPC_0018`,
 * {need}`ADR_0024`).
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <stddef.h>
#include <stdint.h>
#include <sys/arch/cpu.h>
#include <sys/intr.h>
#include <sys/vm.h>
#include <time.h>
#include "dwc2_host.h"

/* need:: COMP_IPC_0018 */

/* Global registers (offsets from the DWC_otg register map). */
#define DWC2_MMIO_LEN 0x10000u
#define DWC2_GAHBCFG 0x008u
#define DWC2_GAHBCFG_GLBL_INTR_EN (1u << 0)
#define DWC2_GAHBCFG_DMA_EN (1u << 5)
#define DWC2_GUSBCFG 0x00Cu
#define DWC2_GUSBCFG_PHYSEL (1u << 6)
#define DWC2_GUSBCFG_USBTRDTIM_SHIFT 10u
#define DWC2_GUSBCFG_USBTRDTIM_MASK (0xFu << DWC2_GUSBCFG_USBTRDTIM_SHIFT)
#define DWC2_GUSBCFG_USBTRDTIM_UTMI8 9u
#define DWC2_GUSBCFG_FORCEHOSTMODE (1u << 29)
#define DWC2_GUSBCFG_FORCEDEVMODE (1u << 30)
#define DWC2_GRSTCTL 0x010u
#define DWC2_GRSTCTL_CSFTRST (1u << 0)
#define DWC2_GRSTCTL_RXFFLSH (1u << 4)
#define DWC2_GRSTCTL_TXFFLSH (1u << 5)
#define DWC2_GRSTCTL_TXFNUM_SHIFT 6u
#define DWC2_GRSTCTL_AHBIDLE (1u << 31)
#define DWC2_GINTSTS 0x014u
#define DWC2_GINTMSK 0x018u
#define DWC2_GINTSTS_HCHINT (1u << 25)
#define DWC2_GRXFSIZ 0x024u
#define DWC2_GNPTXFSIZ 0x028u
#define DWC2_HPTXFSIZ 0x100u

/* Host mode registers. */
#define DWC2_HCFG 0x400u
#define DWC2_HCFG_FSLSPCLKSEL_MASK 0x3u
#define DWC2_HAINT 0x414u
#define DWC2_HAINTMSK 0x418u
#define DWC2_HPRT0 0x440u
#define DWC2_HPRT0_CONNSTS (1u << 0)
#define DWC2_HPRT0_CONNDET (1u << 1)
#define DWC2_HPRT0_ENA (1u << 2)
#define DWC2_HPRT0_ENACHG (1u << 3)
#define DWC2_HPRT0_OVRCURRCHG (1u << 5)
#define DWC2_HPRT0_RST (1u << 8)
#define DWC2_HPRT0_PWR (1u << 12)
#define DWC2_HPRT0_SPD_SHIFT 17u
#define DWC2_HPRT0_SPD_MASK (3u << DWC2_HPRT0_SPD_SHIFT)

/* Host channel registers: 0x500 + 0x20 * channel. */
#define DWC2_HCCHAR(ch) (0x500u + 0x20u * (ch))
#define DWC2_HCINT(ch) (0x508u + 0x20u * (ch))
#define DWC2_HCINTMSK(ch) (0x50Cu + 0x20u * (ch))
#define DWC2_HCTSIZ(ch) (0x510u + 0x20u * (ch))
#define DWC2_HCDMA(ch) (0x514u + 0x20u * (ch))

#define DWC2_HCCHAR_CHENA (1u << 31)
#define DWC2_HCCHAR_CHDIS (1u << 30)
#define DWC2_HCCHAR_DEVADDR_SHIFT 22u
#define DWC2_HCCHAR_MC_1 (1u << 20)
#define DWC2_HCCHAR_EPTYPE_SHIFT 18u
#define DWC2_HCCHAR_EPDIR_IN (1u << 15)
#define DWC2_HCCHAR_EPNUM_SHIFT 11u

#define DWC2_HCINT_XFERCOMPL (1u << 0)
#define DWC2_HCINT_CHHLTD (1u << 1)
#define DWC2_HCINT_AHBERR (1u << 2)
#define DWC2_HCINT_STALL (1u << 3)
#define DWC2_HCINT_NAK (1u << 4)
#define DWC2_HCINT_XACTERR (1u << 7)
#define DWC2_HCINT_BBLERR (1u << 8)
#define DWC2_HCINT_FRMOVRUN (1u << 9)
#define DWC2_HCINT_DATATGLERR (1u << 10)
#define DWC2_HCINT_ERROR_MASK                                                  \
    (DWC2_HCINT_AHBERR | DWC2_HCINT_STALL | DWC2_HCINT_XACTERR |               \
     DWC2_HCINT_BBLERR | DWC2_HCINT_FRMOVRUN | DWC2_HCINT_DATATGLERR)

#define DWC2_HCTSIZ_XFERSIZE_MASK 0x7FFFFu
#define DWC2_HCTSIZ_PKTCNT_SHIFT 19u
#define DWC2_HCTSIZ_PID_SHIFT 29u
#define DWC2_HCTSIZ_PID_MASK 0x3u

/* BCM2711 legacy AHB DMA masters reach the lower 1 GiB of SDRAM via the
 * uncached VideoCore bus alias 0xC0000000 (`BCM2711_PERIPH` Sec. 1.2). */
#define DWC2_BCM2711_DMA_LIMIT 0x40000000ULL
#define DWC2_BCM2711_BUS_ALIAS 0xC0000000u

#define DWC2_MPS_FS 64u
#define DWC2_CTRL_TIMEOUT_MS 300u
#define DWC2_BULK_TIMEOUT_MS 2000u
#define DWC2_HALT_TIMEOUT_MS 50u
#define DWC2_PORT_CONNECT_TIMEOUT_MS 2000u
#define DWC2_FORCE_HOST_DELAY_MS 25u
#define DWC2_PORT_RESET_MS 60u
#define DWC2_PORT_RECOVERY_MS 10u
#define DWC2_PORT_ENABLE_TIMEOUT_MS 500u

static uint32_t rd32(const dwc2_host_t *h, uint32_t off) {
    return h->regs[off / 4u];
}

static void wr32(const dwc2_host_t *h, uint32_t off, uint32_t val) {
    h->regs[off / 4u] = val;
}

static size_t dcache_line_size(void) {
    uint64_t ctr = 0ULL;
    __asm__ volatile("mrs %0, ctr_el0" : "=r"(ctr));
    uint64_t dmin = (ctr >> 16) & 0xFULL;
    return (size_t)(4ULL << dmin);
}

/* Clean cache lines to PoC before non-coherent DWC2 DMA reads from memory. */
static void dwc2_cache_clean(const void *va, size_t len) {
    if (len > 0u) {
        size_t line = dcache_line_size();
        uintptr_t start = (uintptr_t)va & ~(line - 1u);
        uintptr_t end = (uintptr_t)va + len;
        for (uintptr_t p = start; p < end; p += line) {
            __asm__ volatile("dc cvac, %0" ::"r"(p) : "memory");
        }
    }
    __asm__ volatile("dsb sy" ::: "memory");
}

/* Clean and invalidate cache lines to PoC around non-coherent DWC2 DMA writes.
 */
static void dwc2_cache_clean_inv(const void *va, size_t len) {
    if (len > 0u) {
        size_t line = dcache_line_size();
        uintptr_t start = (uintptr_t)va & ~(line - 1u);
        uintptr_t end = (uintptr_t)va + len;
        for (uintptr_t p = start; p < end; p += line) {
            __asm__ volatile("dc civac, %0" ::"r"(p) : "memory");
        }
    }
    __asm__ volatile("dsb sy" ::: "memory");
}

static uint64_t now_mono_ns(void) {
    struct timespec ts = {0};
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0ULL;
    }
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static int wait_deadline(uint64_t deadline) {
    return now_mono_ns() < deadline;
}

static void sleep_ms(uint32_t ms) {
    struct timespec req = {
        .tv_sec = (time_t)(ms / 1000u),
        .tv_nsec = (long)((ms % 1000u) * 1000000u),
    };
    (void)nanosleep(&req, NULL);
}

static uint32_t dwc2_dma_bus_addr(uint64_t phys) {
    return DWC2_BCM2711_BUS_ALIAS | (uint32_t)phys;
}

static void chan_update_pid(dwc2_chan_t *c, uint32_t hctsiz) {
    uint32_t next_pid =
        (hctsiz >> DWC2_HCTSIZ_PID_SHIFT) & DWC2_HCTSIZ_PID_MASK;
    if (next_pid == DWC2_PID_DATA0 || next_pid == DWC2_PID_DATA1) {
        c->next_pid = next_pid;
    }
}

static void chan_program(dwc2_host_t *h, uint8_t ch, uint8_t addr, uint8_t ep,
                         uint8_t eptype, int dir_in, uint32_t mps, uint32_t pid,
                         uint32_t len) {
    dwc2_chan_t *c = &h->chan[ch];
    uint32_t eff_mps = mps & 0x7FFu;
    if (eff_mps == 0u) {
        eff_mps = DWC2_MPS_FS;
    }
    uint32_t pkts = (len + eff_mps - 1u) / eff_mps;
    if (pkts == 0u) {
        pkts = 1u;
    }
    /* In DWC2 Host Buffer DMA mode, IN HCTSIZ.XferSize must be an integer
     * multiple of MaxPacketSize so full-packet arrivals never trigger babble,
     * and EL0 cache invalidation must cover the full DMA-writable span. */
    uint32_t xfer_len = (dir_in && len > 0u) ? (pkts * eff_mps) : len;
    if (xfer_len > c->buf_len) {
        if (dir_in) {
            pkts = c->buf_len / eff_mps;
            if (pkts == 0u) {
                return;
            }
            xfer_len = pkts * eff_mps;
        } else {
            xfer_len = c->buf_len;
        }
    }
    c->programmed_len = xfer_len;
    if (dir_in) {
        dwc2_cache_clean_inv(c->buf_va, xfer_len);
    } else {
        dwc2_cache_clean(c->buf_va, xfer_len);
    }

    wr32(h, DWC2_HCINT(ch), 0xFFFFFFFFu);
    wr32(h, DWC2_HCTSIZ(ch),
         (xfer_len & DWC2_HCTSIZ_XFERSIZE_MASK) |
             ((pkts & 0x3FFu) << DWC2_HCTSIZ_PKTCNT_SHIFT) |
             ((pid & DWC2_HCTSIZ_PID_MASK) << DWC2_HCTSIZ_PID_SHIFT));
    wr32(h, DWC2_HCDMA(ch), dwc2_dma_bus_addr(c->buf_phys));
    wr32(h, DWC2_HCINTMSK(ch), 0u);
    uint32_t hcchar = (((uint32_t)addr & 0x7Fu) << DWC2_HCCHAR_DEVADDR_SHIFT) |
                      DWC2_HCCHAR_MC_1 |
                      (((uint32_t)eptype & 0x3u) << DWC2_HCCHAR_EPTYPE_SHIFT) |
                      (((uint32_t)ep & 0xFu) << DWC2_HCCHAR_EPNUM_SHIFT) |
                      eff_mps;
    if (dir_in) {
        hcchar |= DWC2_HCCHAR_EPDIR_IN;
    }
    wr32(h, DWC2_HCCHAR(ch), hcchar | DWC2_HCCHAR_CHENA);
}

static void chan_halt(dwc2_host_t *h, uint8_t ch) {
    uint32_t hcchar = rd32(h, DWC2_HCCHAR(ch));
    if ((hcchar & DWC2_HCCHAR_CHENA) != 0u) {
        wr32(h, DWC2_HCCHAR(ch), hcchar | DWC2_HCCHAR_CHDIS);
        uint64_t deadline = now_mono_ns() + DWC2_HALT_TIMEOUT_MS * 1000000ULL;
        while ((rd32(h, DWC2_HCINT(ch)) & DWC2_HCINT_CHHLTD) == 0u &&
               wait_deadline(deadline)) {
            arch_cpu_relax();
        }
    }
    wr32(h, DWC2_HCINT(ch), 0xFFFFFFFFu);
}

/* Wait for one channel transfer to halt and classify the outcome. */
static int chan_wait(dwc2_host_t *h, uint8_t ch, int dir_in,
                     uint64_t deadline_ns, uint32_t *act_len,
                     uint32_t *hctsiz_out) {
    dwc2_chan_t *c = &h->chan[ch];
    uint32_t programmed = c->programmed_len;
    if (act_len) {
        *act_len = 0u;
    }
    for (;;) {
        uint32_t hcint = rd32(h, DWC2_HCINT(ch));
        if ((hcint & DWC2_HCINT_CHHLTD) != 0u) {
            uint32_t hctsiz = rd32(h, DWC2_HCTSIZ(ch));
            uint32_t remain = hctsiz & DWC2_HCTSIZ_XFERSIZE_MASK;
            wr32(h, DWC2_HCINT(ch), 0xFFFFFFFFu);
            if (hctsiz_out) {
                *hctsiz_out = hctsiz;
            }
            if ((hcint & DWC2_HCINT_ERROR_MASK) != 0u) {
                if ((hcint & DWC2_HCINT_STALL) != 0u) {
                    return DWC2_XFER_STALL;
                }
                return DWC2_XFER_ERROR;
            }
            if ((hcint & DWC2_HCINT_XFERCOMPL) == 0u) {
                return DWC2_XFER_ERROR;
            }
            uint32_t sent = (remain <= programmed) ? (programmed - remain) : 0u;
            uint32_t max = c->buf_len;
            uint32_t got = (sent <= max) ? sent : max;
            if (dir_in && got > 0u) {
                dwc2_cache_clean_inv(c->buf_va, got);
            }
            if (act_len) {
                *act_len = got;
            }
            return DWC2_XFER_OK;
        }
        if (!wait_deadline(deadline_ns)) {
            chan_halt(h, ch);
            if (hctsiz_out) {
                *hctsiz_out = rd32(h, DWC2_HCTSIZ(ch));
            }
            return DWC2_XFER_TIMEOUT;
        }
        arch_cpu_relax();
    }
}

int dwc2_ctrl_xfer(dwc2_host_t *h, uint8_t addr, const uint8_t setup[8],
                   uint8_t *data, uint16_t len, uint16_t *act_len) {
    if (!h || !setup || (len > 0u && !data)) {
        return DWC2_XFER_ERROR;
    }
    if (!h->port_enabled) {
        return DWC2_XFER_NO_DEVICE;
    }
    uint64_t deadline = now_mono_ns() + DWC2_CTRL_TIMEOUT_MS * 1000000ULL;
    dwc2_chan_t *c = &h->chan[0];
    if ((uint32_t)len > c->buf_len) {
        return DWC2_XFER_ERROR;
    }
    uint32_t ep0_mps = (h->ep0_mps > 0u) ? h->ep0_mps : DWC2_MPS_FS;
    int dir_in = (setup[0] & 0x80u) != 0u;

    /* SETUP stage: always SETUP PID 3 with an eight-byte packet. */
    for (int i = 0; i < 8; i++) {
        c->buf_va[i] = setup[i];
    }
    chan_program(h, 0u, addr, 0u, DWC2_EPTYPE_CONTROL, 0, ep0_mps,
                 DWC2_PID_SETUP, 8u);
    int rc = chan_wait(h, 0u, 0, deadline, NULL, NULL);
    if (rc != DWC2_XFER_OK) {
        return rc;
    }

    /* Data stage: DATA1 PID, or no tokens when wLength is zero. */
    if (len > 0u) {
        uint16_t got = 0u;
        if (dir_in) {
            chan_program(h, 0u, addr, 0u, DWC2_EPTYPE_CONTROL, 1, ep0_mps,
                         DWC2_PID_DATA1, (uint32_t)len);
            uint32_t act = 0u;
            rc = chan_wait(h, 0u, 1, deadline, &act, NULL);
            if (rc != DWC2_XFER_OK) {
                return rc;
            }
            got = (act <= len) ? (uint16_t)act : len;
            for (uint16_t i = 0; i < got; i++) {
                data[i] = c->buf_va[i];
            }
        } else {
            for (uint16_t i = 0; i < len; i++) {
                c->buf_va[i] = data[i];
            }
            chan_program(h, 0u, addr, 0u, DWC2_EPTYPE_CONTROL, 0, ep0_mps,
                         DWC2_PID_DATA1, (uint32_t)len);
            rc = chan_wait(h, 0u, 0, deadline, NULL, NULL);
            if (rc != DWC2_XFER_OK) {
                return rc;
            }
            got = len;
        }
        if (act_len) {
            *act_len = got;
        }
    } else if (act_len) {
        *act_len = 0u;
    }

    /* Status stage (`USB20` Sec. 8.5.3): zero-length DATA1 token. No-data
     * control transfers always use an IN status stage; data transfers use the
     * direction opposite to the data stage. */
    int status_in = (len == 0u) ? 1 : (dir_in ? 0 : 1);
    chan_program(h, 0u, addr, 0u, DWC2_EPTYPE_CONTROL, status_in, ep0_mps,
                 DWC2_PID_DATA1, 0u);
    rc = chan_wait(h, 0u, status_in, deadline, NULL, NULL);
    if (rc != DWC2_XFER_OK) {
        return rc;
    }
    return DWC2_XFER_OK;
}

int dwc2_bulk_out(dwc2_host_t *h, uint8_t addr, uint8_t ep, const uint8_t *data,
                  uint32_t len) {
    if (!h || (len > 0u && !data)) {
        return DWC2_XFER_ERROR;
    }
    if (!h->port_enabled) {
        return DWC2_XFER_NO_DEVICE;
    }
    uint64_t deadline = now_mono_ns() + DWC2_BULK_TIMEOUT_MS * 1000000ULL;
    dwc2_chan_t *c = &h->chan[1];
    uint32_t mps = (h->bulk_mps > 0u) ? h->bulk_mps : DWC2_MPS_FS;
    if (len > c->buf_len) {
        return DWC2_XFER_ERROR;
    }
    for (uint32_t i = 0; i < len; i++) {
        c->buf_va[i] = data[i];
    }
    uint32_t hctsiz = 0u;
    chan_program(h, 1u, addr, ep, DWC2_EPTYPE_BULK, 0, mps, c->next_pid, len);
    int rc = chan_wait(h, 1u, 0, deadline, NULL, &hctsiz);
    if (rc != DWC2_XFER_STALL) {
        chan_update_pid(c, hctsiz);
    }
    if (rc != DWC2_XFER_OK) {
        return rc;
    }
    /* CDC-ECM frames that end on a packet boundary need a zero-length packet;
     * send it as its own transfer so the frame is delivered. */
    if (len > 0u && (len % mps) == 0u) {
        hctsiz = 0u;
        chan_program(h, 1u, addr, ep, DWC2_EPTYPE_BULK, 0, mps, c->next_pid,
                     0u);
        rc = chan_wait(h, 1u, 0, deadline, NULL, &hctsiz);
        if (rc != DWC2_XFER_STALL) {
            chan_update_pid(c, hctsiz);
        }
        if (rc != DWC2_XFER_OK) {
            return rc;
        }
    }
    return DWC2_XFER_OK;
}

int dwc2_bulk_in(dwc2_host_t *h, uint8_t addr, uint8_t ep, uint8_t *data,
                 uint32_t len, uint32_t *act_len) {
    if (!h || !act_len || (len > 0u && !data)) {
        return DWC2_XFER_ERROR;
    }
    if (!h->port_enabled) {
        return DWC2_XFER_NO_DEVICE;
    }
    uint64_t deadline = now_mono_ns() + DWC2_BULK_TIMEOUT_MS * 1000000ULL;
    dwc2_chan_t *c = &h->chan[2];
    uint32_t mps = (h->bulk_mps > 0u) ? h->bulk_mps : DWC2_MPS_FS;
    if (len > c->buf_len) {
        return DWC2_XFER_ERROR;
    }
    uint32_t hctsiz = 0u;
    chan_program(h, 2u, addr, ep, DWC2_EPTYPE_BULK, 1, mps, c->next_pid, len);
    int rc = chan_wait(h, 2u, 1, deadline, act_len, &hctsiz);
    if (rc != DWC2_XFER_STALL) {
        chan_update_pid(c, hctsiz);
    }
    if (rc != DWC2_XFER_OK) {
        return rc;
    }
    if (*act_len > len) {
        *act_len = len;
    }
    for (uint32_t i = 0; i < *act_len; i++) {
        data[i] = c->buf_va[i];
    }
    return DWC2_XFER_OK;
}

void dwc2_arm_bulk_in(dwc2_host_t *h, uint8_t ch, uint8_t addr, uint8_t ep) {
    if (!h || !h->port_enabled || ch >= 3u) {
        return;
    }
    dwc2_chan_t *c = &h->chan[ch];
    uint32_t mps = h->bulk_mps & 0x7FFu;
    if (mps == 0u) {
        mps = DWC2_MPS_FS;
    }
    uint32_t pkts = c->buf_len / mps;
    if (pkts == 0u) {
        return;
    }
    uint32_t xfer_len = pkts * mps;
    c->programmed_len = xfer_len;
    dwc2_cache_clean_inv(c->buf_va, xfer_len);
    wr32(h, DWC2_HCINT(ch), 0xFFFFFFFFu);
    wr32(h, DWC2_HCTSIZ(ch),
         (xfer_len & DWC2_HCTSIZ_XFERSIZE_MASK) |
             ((pkts & 0x3FFu) << DWC2_HCTSIZ_PKTCNT_SHIFT) |
             ((c->next_pid & DWC2_HCTSIZ_PID_MASK) << DWC2_HCTSIZ_PID_SHIFT));
    wr32(h, DWC2_HCDMA(ch), dwc2_dma_bus_addr(c->buf_phys));
    wr32(h, DWC2_HCINTMSK(ch), DWC2_HCINT_CHHLTD);
    uint32_t hcchar = (((uint32_t)addr & 0x7Fu) << DWC2_HCCHAR_DEVADDR_SHIFT) |
                      DWC2_HCCHAR_MC_1 |
                      (DWC2_EPTYPE_BULK << DWC2_HCCHAR_EPTYPE_SHIFT) |
                      (((uint32_t)ep & 0xFu) << DWC2_HCCHAR_EPNUM_SHIFT) | mps |
                      DWC2_HCCHAR_EPDIR_IN;
    wr32(h, DWC2_HCCHAR(ch), hcchar | DWC2_HCCHAR_CHENA);
}

int dwc2_poll_bulk_in(dwc2_host_t *h, uint8_t ch, uint32_t *act_len) {
    if (!h || !act_len || ch >= 3u) {
        return DWC2_XFER_ERROR;
    }
    *act_len = 0u;
    uint32_t hcint = rd32(h, DWC2_HCINT(ch));
    if ((hcint & DWC2_HCINT_CHHLTD) == 0u) {
        return 0;
    }
    dwc2_chan_t *c = &h->chan[ch];
    uint32_t hctsiz = rd32(h, DWC2_HCTSIZ(ch));
    uint32_t remain = hctsiz & DWC2_HCTSIZ_XFERSIZE_MASK;
    uint32_t got =
        (remain <= c->programmed_len) ? (c->programmed_len - remain) : 0u;
    if (got > c->buf_len) {
        got = c->buf_len;
    }
    wr32(h, DWC2_HCINT(ch), 0xFFFFFFFFu);
    if ((hcint & DWC2_HCINT_STALL) != 0u) {
        return DWC2_XFER_STALL;
    }
    if ((hcint & (DWC2_HCINT_XFERCOMPL | DWC2_HCINT_ERROR_MASK)) == 0u) {
        /* Halt without completion (for example a NAK halt): keep the hardware
         * PID toggle and re-arm the channel so callers never spin. */
        chan_update_pid(c, hctsiz);
        uint32_t hcchar = rd32(h, DWC2_HCCHAR(ch));
        dwc2_arm_bulk_in(
            h, ch, (uint8_t)((hcchar >> DWC2_HCCHAR_DEVADDR_SHIFT) & 0x7Fu),
            (uint8_t)((hcchar >> DWC2_HCCHAR_EPNUM_SHIFT) & 0xFu));
        return 0;
    }
    if ((hcint & DWC2_HCINT_ERROR_MASK) != 0u) {
        chan_update_pid(c, hctsiz);
        return DWC2_XFER_ERROR;
    }
    chan_update_pid(c, hctsiz);
    if (got > 0u) {
        dwc2_cache_clean_inv(c->buf_va, got);
    }
    *act_len = got;
    return 1;
}

void dwc2_sync_irq(dwc2_host_t *h, uint8_t chan) {
    if (!h || !h->regs || chan >= 3u) {
        return;
    }
    (void)rd32(h, DWC2_HCINT(chan));
    __asm__ volatile("dsb sy" ::: "memory");
}

void dwc2_host_deinit(dwc2_host_t *h) {
    if (!h) {
        return;
    }
    if (h->regs != NULL) {
        wr32(h, DWC2_GINTMSK, 0u);
        wr32(h, DWC2_HAINTMSK, 0u);
        wr32(h, DWC2_GAHBCFG, 0u);
        (void)rd32(h, DWC2_GAHBCFG);
        __asm__ volatile("dsb sy" ::: "memory");
        h->regs = NULL;
    }
    if (h->mmio_map_va != 0u) {
        (void)VMUnmap(h->mmio_map_va, DWC2_MMIO_LEN);
        h->mmio_map_va = 0u;
    }
    h->port_enabled = 0;
}

int dwc2_host_init(dwc2_host_t *h, uint64_t mmio_phys, uint32_t intid,
                   uint64_t dma_phys, uint8_t *dma_va, uint32_t dma_len) {
    if (!h || !dma_va) {
        return -1;
    }
    for (int i = 0; i < 3; i++) {
        h->chan[i].regs = NULL;
        h->chan[i].buf_va = NULL;
        h->chan[i].buf_phys = 0ULL;
        h->chan[i].buf_len = 0u;
        h->chan[i].next_pid = DWC2_PID_DATA0;
        h->chan[i].programmed_len = 0u;
    }
    h->regs = NULL;
    h->mmio_map_va = 0u;
    h->port_enabled = 0;
    h->port_speed = 0u;
    h->intid = intid;
    h->ep0_mps = DWC2_MPS_FS;
    h->bulk_mps = DWC2_MPS_FS;

    /* Channel 0 is control, channel 1 is bulk OUT, channel 2 is bulk IN. Each
     * channel owns one slice of the coherent lower-1-GiB DMA window. */
    uint32_t ctrl_len = 512u;
    uint32_t bulk_len = 2048u;
    if (dma_len < ctrl_len + 2u * bulk_len ||
        dma_phys >= DWC2_BCM2711_DMA_LIMIT ||
        dma_len > DWC2_BCM2711_DMA_LIMIT - dma_phys) {
        return -1;
    }

    uint64_t aligned = mmio_phys & ~0xFFFULL;
    long va = VMMapMMIO(aligned, DWC2_MMIO_LEN, 0u);
    if (va < 0) {
        return -1;
    }
    h->mmio_phys = mmio_phys;
    h->mmio_map_va = (uintptr_t)va;
    h->regs =
        (volatile uint32_t *)(uintptr_t)(va + (long)(mmio_phys & 0xFFFULL));

    h->chan[0].buf_va = dma_va;
    h->chan[0].buf_phys = dma_phys;
    h->chan[0].buf_len = ctrl_len;
    h->chan[1].buf_va = dma_va + ctrl_len;
    h->chan[1].buf_phys = dma_phys + ctrl_len;
    h->chan[1].buf_len = bulk_len;
    h->chan[2].buf_va = dma_va + ctrl_len + bulk_len;
    h->chan[2].buf_phys = dma_phys + ctrl_len + bulk_len;
    h->chan[2].buf_len = bulk_len;

    /* 1. Wait for AHB idle, trigger core soft reset, and wait for completion
     *    and AHB idle (`DWC2_DATABOOK` core reset sequence). */
    uint64_t deadline =
        now_mono_ns() + DWC2_PORT_ENABLE_TIMEOUT_MS * 1000000ULL;
    while ((rd32(h, DWC2_GRSTCTL) & DWC2_GRSTCTL_AHBIDLE) == 0u) {
        if (!wait_deadline(deadline)) {
            dwc2_host_deinit(h);
            return -1;
        }
        arch_cpu_relax();
    }
    wr32(h, DWC2_GRSTCTL, DWC2_GRSTCTL_CSFTRST);
    deadline = now_mono_ns() + DWC2_PORT_ENABLE_TIMEOUT_MS * 1000000ULL;
    while ((rd32(h, DWC2_GRSTCTL) & DWC2_GRSTCTL_CSFTRST) != 0u ||
           (rd32(h, DWC2_GRSTCTL) & DWC2_GRSTCTL_AHBIDLE) == 0u) {
        if (!wait_deadline(deadline)) {
            dwc2_host_deinit(h);
            return -1;
        }
        arch_cpu_relax();
    }

    /* 2. RMW GUSBCFG to select UTMI+ 8-bit HS mode (TRDT=9, PHYSEL=0) and force
     *    host mode, then allow the DWC2 25 ms mode settle time. */
    uint32_t usbcfg = rd32(h, DWC2_GUSBCFG);
    usbcfg &= ~(DWC2_GUSBCFG_FORCEDEVMODE | DWC2_GUSBCFG_PHYSEL |
                DWC2_GUSBCFG_USBTRDTIM_MASK);
    usbcfg |= DWC2_GUSBCFG_FORCEHOSTMODE |
              (DWC2_GUSBCFG_USBTRDTIM_UTMI8 << DWC2_GUSBCFG_USBTRDTIM_SHIFT);
    wr32(h, DWC2_GUSBCFG, usbcfg);
    sleep_ms(DWC2_FORCE_HOST_DELAY_MS);

    /* 3. Program HCFG for 30/60 MHz UTMI+ PHY clock (FSLSPclkSel = 0),
     *    partition BCM2711's 4096-word SPRAM across RX, non-periodic TX, and
     *    periodic TX FIFOs (`DWC2_DATABOOK` Host Initialization), and flush all
     *    TX and RX FIFOs. */
    uint32_t hcfg = rd32(h, DWC2_HCFG);
    wr32(h, DWC2_HCFG, hcfg & ~DWC2_HCFG_FSLSPCLKSEL_MASK);

    wr32(h, DWC2_GRXFSIZ, 1024u);
    wr32(h, DWC2_GNPTXFSIZ, (1024u << 16) | 1024u);
    wr32(h, DWC2_HPTXFSIZ, (1024u << 16) | 2048u);

    wr32(h, DWC2_GRSTCTL,
         (0x10u << DWC2_GRSTCTL_TXFNUM_SHIFT) /* all TX FIFOs */ |
             DWC2_GRSTCTL_TXFFLSH | DWC2_GRSTCTL_RXFFLSH);
    deadline = now_mono_ns() + DWC2_PORT_ENABLE_TIMEOUT_MS * 1000000ULL;
    while ((rd32(h, DWC2_GRSTCTL) &
            (DWC2_GRSTCTL_TXFFLSH | DWC2_GRSTCTL_RXFFLSH)) != 0u) {
        if (!wait_deadline(deadline)) {
            dwc2_host_deinit(h);
            return -1;
        }
        arch_cpu_relax();
    }

    /* 4. Enable global interrupts and DMA. Only the bulk IN channel raises the
     *    controller interrupt: control and bulk OUT channels stay polled. */
    wr32(h, DWC2_GAHBCFG, DWC2_GAHBCFG_GLBL_INTR_EN | DWC2_GAHBCFG_DMA_EN);
    wr32(h, DWC2_GINTSTS, 0xFFFFFFFFu);
    wr32(h, DWC2_GINTMSK, DWC2_GINTSTS_HCHINT);
    wr32(h, DWC2_HAINTMSK, 1u << 2);
    wr32(h, DWC2_HCINTMSK(0), 0u);
    wr32(h, DWC2_HCINTMSK(1), 0u);
    wr32(h, DWC2_HCINTMSK(2), DWC2_HCINT_CHHLTD);

    /* 5. Root port bring-up (`DWC2_DATABOOK`, `USB20` Sec. 7.1.7.5 & 9.2.6.2):
     *    power the root port first so bus-powered devices can assert CONNSTS,
     *    hold PRTRST for 60 ms, clear PRTRST keeping PRTPWR, wait for PRTENA,
     *    clear W1C change bits with PRTENA left at 0, and wait 10 ms recovery.
     */
    const uint32_t w1c =
        DWC2_HPRT0_CONNDET | DWC2_HPRT0_ENACHG | DWC2_HPRT0_OVRCURRCHG;
    const uint32_t keep_mask =
        ~(w1c | DWC2_HPRT0_ENA | DWC2_HPRT0_RST | DWC2_HPRT0_PWR);
    uint32_t hprt = rd32(h, DWC2_HPRT0);
    wr32(h, DWC2_HPRT0, (hprt & keep_mask) | DWC2_HPRT0_PWR);

    deadline = now_mono_ns() + DWC2_PORT_CONNECT_TIMEOUT_MS * 1000000ULL;
    for (;;) {
        hprt = rd32(h, DWC2_HPRT0);
        if ((hprt & DWC2_HPRT0_CONNSTS) != 0u) {
            break;
        }
        if (!wait_deadline(deadline)) {
            dwc2_host_deinit(h);
            return -1;
        }
        arch_cpu_relax();
    }

    hprt = rd32(h, DWC2_HPRT0);
    wr32(h, DWC2_HPRT0, (hprt & keep_mask) | DWC2_HPRT0_PWR | DWC2_HPRT0_RST);
    sleep_ms(DWC2_PORT_RESET_MS);
    hprt = rd32(h, DWC2_HPRT0);
    wr32(h, DWC2_HPRT0, (hprt & keep_mask) | DWC2_HPRT0_PWR);

    deadline = now_mono_ns() + DWC2_PORT_ENABLE_TIMEOUT_MS * 1000000ULL;
    for (;;) {
        hprt = rd32(h, DWC2_HPRT0);
        if ((hprt & DWC2_HPRT0_ENA) != 0u) {
            break;
        }
        if (!wait_deadline(deadline)) {
            dwc2_host_deinit(h);
            return -1;
        }
        arch_cpu_relax();
    }

    wr32(h, DWC2_HPRT0,
         (rd32(h, DWC2_HPRT0) & keep_mask) | w1c | DWC2_HPRT0_PWR);
    sleep_ms(DWC2_PORT_RECOVERY_MS);
    h->port_speed =
        (rd32(h, DWC2_HPRT0) & DWC2_HPRT0_SPD_MASK) >> DWC2_HPRT0_SPD_SHIFT;
    /* USB 2.0 Sec. 5.8.3: bulk endpoints exist only on high-speed (0) and
     * full-speed (1) devices; reject low-speed (2) or reserved (3) speeds. */
    if (h->port_speed > 1u) {
        dwc2_host_deinit(h);
        return -1;
    }
    h->port_enabled = 1;
    return 0;
}
