/**
 * @file     dwc2_host.c
 * @brief    Ring 3 DWC2 host-mode core for BCM2711 (channels, control, bulk)
 *
 * @details  The core follows the Synopsys DWC_otg host programming flow
 * referenced by `BCM2711_PERIPH` Ch. 13: core soft reset, force-host mode,
 * global and channel interrupt masks, root port reset and enable, and
 * per-channel character, transfer-size, and DMA registers. Data moves through
 * one coherent DMA buffer per channel in buffer-DMA mode. Register offsets
 * and bit positions trace to the DWC_otg register map of `BCM2711_PERIPH`
 * ({need}`COMP_IPC_0018`, {need}`ADR_0024`).
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <stdint.h>
#include <sys/arch/cpu.h>
#include <sys/intr.h>
#include <time.h>
#include "dwc2_host.h"

/* need:: COMP_IPC_0018 */

/* Global registers (offsets from the DWC_otg register map). */
#define DWC2_GAHBCFG 0x008u
#define DWC2_GAHBCFG_GLBL_INTR_EN (1u << 0)
#define DWC2_GAHBCFG_DMA_EN (1u << 5)
#define DWC2_GUSBCFG 0x00Cu
#define DWC2_GUSBCFG_FORCEHOSTMODE (1u << 29)
#define DWC2_GUSBCFG_USBTRDTIM_SHIFT 10u
#define DWC2_GRSTCTL 0x010u
#define DWC2_GRSTCTL_CSFTRST (1u << 0)
#define DWC2_GRSTCTL_RXFFLSH (1u << 4)
#define DWC2_GRSTCTL_TXFFLSH (1u << 5)
#define DWC2_GRSTCTL_TXFNUM_SHIFT 6u
#define DWC2_GRSTCTL_AHBIDLE (1u << 31)
#define DWC2_GINTSTS 0x014u
#define DWC2_GINTMSK 0x018u
#define DWC2_GINTSTS_HCHINT (1u << 25)

/* Host mode registers. */
#define DWC2_HCFG 0x400u
#define DWC2_HFIR 0x404u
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
#define DWC2_HCCHAR_EPTYPE_SHIFT 18u
#define DWC2_HCCHAR_LSPDDEV (1u << 17)
#define DWC2_HCCHAR_EPDIR_IN (1u << 15)
#define DWC2_HCCHAR_EPNUM_SHIFT 11u

#define DWC2_HCINT_XFERCOMPL (1u << 0)
#define DWC2_HCINT_CHHLTD (1u << 1)
#define DWC2_HCINT_STALL (1u << 3)
#define DWC2_HCINT_NAK (1u << 4)
#define DWC2_HCINT_XACTERR (1u << 7)
#define DWC2_HCINT_BBLERR (1u << 8)
#define DWC2_HCINT_FRMOVRUN (1u << 9)
#define DWC2_HCINT_DATATGLERR (1u << 10)
#define DWC2_HCINT_ERROR_MASK                                                  \
    (DWC2_HCINT_STALL | DWC2_HCINT_XACTERR | DWC2_HCINT_BBLERR |               \
     DWC2_HCINT_FRMOVRUN | DWC2_HCINT_DATATGLERR)

#define DWC2_HCTSIZ_XFERSIZE_MASK 0x7FFFFu
#define DWC2_HCTSIZ_PKTCNT_SHIFT 19u
#define DWC2_HCTSIZ_PID_SHIFT 29u

#define DWC2_MPS_FS 64u
#define DWC2_CTRL_TIMEOUT_MS 300u
#define DWC2_BULK_TIMEOUT_MS 2000u
#define DWC2_PORT_CONNECT_TIMEOUT_MS 2000u
#define DWC2_PORT_RESET_MS 60u
#define DWC2_PORT_ENABLE_TIMEOUT_MS 500u

static uint32_t rd32(const dwc2_host_t *h, uint32_t off) {
    return h->regs[off / 4u];
}

static void wr32(const dwc2_host_t *h, uint32_t off, uint32_t val) {
    h->regs[off / 4u] = val;
}

/* Order DMA-visible register writes and buffer accesses against the DWC2 AHB
 * DMA engine (`ARM_ARM` memory ordering for device DMA masters). */
static void dwc2_dsb(void) {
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

static void chan_program(dwc2_host_t *h, uint8_t ch, uint8_t addr, uint8_t ep,
                         uint8_t eptype, int dir_in, uint32_t mps, uint32_t pid,
                         const void *buf, uint32_t len) {
    dwc2_chan_t *c = &h->chan[ch];
    uint32_t pkts = (len + mps - 1u) / mps;
    if (pkts == 0u) {
        pkts = 1u;
    }
    /* The channel completes synchronously under fast device models, so the
     * programmed transfer size is captured before the enable write. */
    c->programmed_len = len;

    wr32(h, DWC2_HCINT(ch), 0xFFFFFFFFu);
    wr32(h, DWC2_HCTSIZ(ch),
         (len & DWC2_HCTSIZ_XFERSIZE_MASK) |
             (pkts << DWC2_HCTSIZ_PKTCNT_SHIFT) |
             (pid << DWC2_HCTSIZ_PID_SHIFT));
    wr32(h, DWC2_HCDMA(ch), c->buf_phys);
    (void)buf;
    wr32(h, DWC2_HCINTMSK(ch), DWC2_HCINT_CHHLTD);
    uint32_t hcchar = ((uint32_t)addr << DWC2_HCCHAR_DEVADDR_SHIFT) |
                      ((uint32_t)eptype << DWC2_HCCHAR_EPTYPE_SHIFT) |
                      ((uint32_t)ep << DWC2_HCCHAR_EPNUM_SHIFT) | mps;
    if (dir_in) {
        hcchar |= DWC2_HCCHAR_EPDIR_IN;
    }
    dwc2_dsb();
    wr32(h, DWC2_HCCHAR(ch), hcchar | DWC2_HCCHAR_CHENA);
}

static void chan_halt(dwc2_host_t *h, uint8_t ch) {
    uint32_t hcchar = rd32(h, DWC2_HCCHAR(ch));
    if (hcchar & DWC2_HCCHAR_CHENA) {
        wr32(h, DWC2_HCCHAR(ch), hcchar | DWC2_HCCHAR_CHDIS);
    }
    wr32(h, DWC2_HCINT(ch), 0xFFFFFFFFu);
}

/* Wait for one channel transfer to halt and classify the outcome. */
static int chan_wait(dwc2_host_t *h, uint8_t ch, uint64_t deadline_ns,
                     uint32_t *act_len) {
    dwc2_chan_t *c = &h->chan[ch];
    uint32_t programmed = c->programmed_len;
    if (act_len) {
        *act_len = 0u;
    }
    for (;;) {
        uint32_t hcint = rd32(h, DWC2_HCINT(ch));
        if ((hcint & DWC2_HCINT_CHHLTD) != 0u) {
            dwc2_dsb();
            uint32_t remain =
                rd32(h, DWC2_HCTSIZ(ch)) & DWC2_HCTSIZ_XFERSIZE_MASK;
            wr32(h, DWC2_HCINT(ch), 0xFFFFFFFFu);
            if (hcint & DWC2_HCINT_ERROR_MASK) {
                if (hcint & DWC2_HCINT_STALL) {
                    return DWC2_XFER_STALL;
                }
                return DWC2_XFER_ERROR;
            }
            if ((hcint & DWC2_HCINT_XFERCOMPL) == 0u) {
                return DWC2_XFER_ERROR;
            }
            if (act_len) {
                uint32_t sent = programmed - remain;
                uint32_t max = c->buf_len;
                *act_len = (sent <= max) ? sent : max;
            }
            return DWC2_XFER_OK;
        }
        if (!wait_deadline(deadline_ns)) {
            chan_halt(h, ch);
            return DWC2_XFER_TIMEOUT;
        }
        arch_cpu_relax();
    }
}

int dwc2_ctrl_xfer(dwc2_host_t *h, uint8_t addr, const uint8_t setup[8],
                   uint8_t *data, uint16_t len, uint16_t *act_len) {
    if (!h->port_enabled) {
        return DWC2_XFER_NO_DEVICE;
    }
    uint64_t deadline = now_mono_ns() + DWC2_CTRL_TIMEOUT_MS * 1000000ULL;
    dwc2_chan_t *c = &h->chan[0];
    int dir_in = (setup[0] & 0x80u) != 0u;

    /* SETUP stage: always DATA0 PID 3 with an eight-byte packet. */
    for (int i = 0; i < 8; i++) {
        c->buf_va[i] = setup[i];
    }
    chan_program(h, 0u, addr, 0u, DWC2_EPTYPE_CONTROL, 0, DWC2_MPS_FS,
                 DWC2_PID_SETUP, NULL, 8u);
    int rc = chan_wait(h, 0u, deadline, NULL);
    if (rc != DWC2_XFER_OK) {
        return rc;
    }

    /* Data stage: DATA1 PID, or no tokens when wLength is zero. */
    if (len > 0u) {
        uint16_t got = 0u;
        if (dir_in) {
            chan_program(h, 0u, addr, 0u, DWC2_EPTYPE_CONTROL, 1, DWC2_MPS_FS,
                         DWC2_PID_DATA1, NULL, (uint32_t)len);
            uint32_t act = 0u;
            rc = chan_wait(h, 0u, deadline, &act);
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
            chan_program(h, 0u, addr, 0u, DWC2_EPTYPE_CONTROL, 0, DWC2_MPS_FS,
                         DWC2_PID_DATA1, NULL, (uint32_t)len);
            rc = chan_wait(h, 0u, deadline, NULL);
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

    /* Status stage: zero-length DATA1 token in the opposite direction. */
    chan_program(h, 0u, addr, 0u, DWC2_EPTYPE_CONTROL, dir_in ? 0 : 1,
                 DWC2_MPS_FS, DWC2_PID_DATA1, NULL, 0u);
    rc = chan_wait(h, 0u, deadline, NULL);
    if (rc != DWC2_XFER_OK) {
        return rc;
    }
    return DWC2_XFER_OK;
}

int dwc2_bulk_out(dwc2_host_t *h, uint8_t addr, uint8_t ep, const uint8_t *data,
                  uint32_t len) {
    if (!h->port_enabled) {
        return DWC2_XFER_NO_DEVICE;
    }
    uint64_t deadline = now_mono_ns() + DWC2_BULK_TIMEOUT_MS * 1000000ULL;
    dwc2_chan_t *c = &h->chan[1];
    uint32_t mps = h->bulk_mps;
    if (len > c->buf_len) {
        return DWC2_XFER_ERROR;
    }
    for (uint32_t i = 0; i < len; i++) {
        c->buf_va[i] = data[i];
    }
    uint32_t pid = c->next_pid;
    chan_program(h, 1u, addr, ep, DWC2_EPTYPE_BULK, 0, mps, pid, NULL, len);
    int rc = chan_wait(h, 1u, deadline, NULL);
    uint32_t pkts = (len + mps - 1u) / mps;
    if (len == 0u) {
        pkts = 1u;
    }
    if ((pkts & 1u) != 0u) {
        c->next_pid = (pid == DWC2_PID_DATA1) ? DWC2_PID_DATA0 : DWC2_PID_DATA1;
    }
    if (rc != DWC2_XFER_OK) {
        return rc;
    }
    /* CDC-ECM frames that end on a packet boundary need a zero-length packet;
     * send it as its own transfer so the frame is delivered. */
    if (len > 0u && (len % mps) == 0u) {
        uint32_t zlp_pid = c->next_pid;
        chan_program(h, 1u, addr, ep, DWC2_EPTYPE_BULK, 0, mps, zlp_pid, NULL,
                     0u);
        rc = chan_wait(h, 1u, deadline, NULL);
        c->next_pid =
            (zlp_pid == DWC2_PID_DATA1) ? DWC2_PID_DATA0 : DWC2_PID_DATA1;
        if (rc != DWC2_XFER_OK) {
            return rc;
        }
    }
    return DWC2_XFER_OK;
}

int dwc2_bulk_in(dwc2_host_t *h, uint8_t addr, uint8_t ep, uint8_t *data,
                 uint32_t len, uint32_t *act_len) {
    if (!h->port_enabled) {
        return DWC2_XFER_NO_DEVICE;
    }
    uint64_t deadline = now_mono_ns() + DWC2_BULK_TIMEOUT_MS * 1000000ULL;
    dwc2_chan_t *c = &h->chan[2];
    uint32_t mps = h->bulk_mps;
    if (len > c->buf_len) {
        return DWC2_XFER_ERROR;
    }
    uint32_t pid = c->next_pid;
    chan_program(h, 2u, addr, ep, DWC2_EPTYPE_BULK, 1, mps, pid, NULL, len);
    int rc = chan_wait(h, 2u, deadline, act_len);
    uint32_t pkts = (*act_len + mps - 1u) / mps;
    if ((pkts & 1u) != 0u) {
        c->next_pid = (pid == DWC2_PID_DATA1) ? DWC2_PID_DATA0 : DWC2_PID_DATA1;
    }
    if (rc != DWC2_XFER_OK) {
        return rc;
    }
    for (uint32_t i = 0; i < *act_len; i++) {
        data[i] = c->buf_va[i];
    }
    return DWC2_XFER_OK;
}

void dwc2_arm_bulk_in(dwc2_host_t *h, uint8_t ch, uint8_t addr, uint8_t ep) {
    if (!h->port_enabled) {
        return;
    }
    dwc2_chan_t *c = &h->chan[ch];
    uint32_t mps = h->bulk_mps;
    c->programmed_len = c->buf_len;
    wr32(h, DWC2_HCINT(ch), 0xFFFFFFFFu);
    wr32(h, DWC2_HCTSIZ(ch),
         (c->buf_len & DWC2_HCTSIZ_XFERSIZE_MASK) |
             (((c->buf_len + mps - 1u) / mps) << DWC2_HCTSIZ_PKTCNT_SHIFT) |
             (c->next_pid << DWC2_HCTSIZ_PID_SHIFT));
    wr32(h, DWC2_HCDMA(ch), c->buf_phys);
    wr32(h, DWC2_HCINTMSK(ch), DWC2_HCINT_CHHLTD);
    uint32_t hcchar = ((uint32_t)addr << DWC2_HCCHAR_DEVADDR_SHIFT) |
                      (DWC2_EPTYPE_BULK << DWC2_HCCHAR_EPTYPE_SHIFT) |
                      ((uint32_t)ep << DWC2_HCCHAR_EPNUM_SHIFT) | mps |
                      DWC2_HCCHAR_EPDIR_IN;
    dwc2_dsb();
    wr32(h, DWC2_HCCHAR(ch), hcchar | DWC2_HCCHAR_CHENA);
}

int dwc2_poll_bulk_in(dwc2_host_t *h, uint8_t ch, uint32_t *act_len) {
    *act_len = 0u;
    uint32_t hcint = rd32(h, DWC2_HCINT(ch));
    if ((hcint & DWC2_HCINT_CHHLTD) == 0u) {
        return 0;
    }
    dwc2_chan_t *c = &h->chan[ch];
    dwc2_dsb();
    uint32_t remain = rd32(h, DWC2_HCTSIZ(ch)) & DWC2_HCTSIZ_XFERSIZE_MASK;
    uint32_t got = c->programmed_len - remain;
    if (got > c->buf_len) {
        got = c->buf_len;
    }
    wr32(h, DWC2_HCINT(ch), 0xFFFFFFFFu);
    if ((hcint & DWC2_HCINT_STALL) != 0u) {
        return DWC2_XFER_STALL;
    }
    if ((hcint & (DWC2_HCINT_XFERCOMPL | DWC2_HCINT_ERROR_MASK)) == 0u) {
        /* Halt without completion (for example a NAK halt): re-arm the channel
         * and report busy so callers never spin on a dead channel. */
        uint32_t hcchar = rd32(h, DWC2_HCCHAR(ch));
        dwc2_arm_bulk_in(h, ch, (hcchar >> DWC2_HCCHAR_DEVADDR_SHIFT) & 0x7Fu,
                         (hcchar >> DWC2_HCCHAR_EPNUM_SHIFT) & 0xFu);
        return 0;
    }
    if ((hcint & DWC2_HCINT_ERROR_MASK) != 0u) {
        return DWC2_XFER_ERROR;
    }
    *act_len = got;
    return 1;
}

int dwc2_host_init(dwc2_host_t *h, uint64_t mmio_phys, uint32_t intid,
                   uint64_t dma_phys, uint8_t *dma_va, uint32_t dma_len) {
    for (int i = 0; i < 3; i++) {
        h->chan[i].regs = NULL;
        h->chan[i].buf_va = NULL;
        h->chan[i].buf_phys = 0ULL;
        h->chan[i].buf_len = 0u;
        h->chan[i].next_pid = DWC2_PID_DATA0;
    }
    h->port_enabled = 0;
    h->port_speed = 0u;
    h->intid = intid;
    h->bulk_mps = DWC2_MPS_FS;

    uint64_t aligned = mmio_phys & ~0xFFFULL;
    long va = VMMapMMIO(aligned, 0x10000u, 0u);
    if (va < 0) {
        return -1;
    }
    h->mmio_phys = mmio_phys;
    h->regs =
        (volatile uint32_t *)(uintptr_t)(va + (long)(mmio_phys & 0xFFFULL));

    /* Channel 0 is control, channel 1 is bulk OUT, channel 2 is bulk IN. Each
     * channel owns one slice of the single coherent DMA window. */
    uint32_t ctrl_len = 512u;
    uint32_t bulk_len = 2048u;
    if (dma_len < ctrl_len + 2u * bulk_len) {
        return -1;
    }
    h->chan[0].buf_va = dma_va;
    h->chan[0].buf_phys = dma_phys;
    h->chan[0].buf_len = ctrl_len;
    h->chan[1].buf_va = dma_va + ctrl_len;
    h->chan[1].buf_phys = dma_phys + ctrl_len;
    h->chan[1].buf_len = bulk_len;
    h->chan[2].buf_va = dma_va + ctrl_len + bulk_len;
    h->chan[2].buf_phys = dma_phys + ctrl_len + bulk_len;
    h->chan[2].buf_len = bulk_len;

    /* Force host mode and program the UTMI turnaround time. Wait for the AHB
     * master to go idle, then soft-reset the core and flush both FIFOs. The
     * reset and flush bits self-clear on hardware; the bounded waits also
     * tolerate implementations that keep the bits readable. */
    wr32(h, DWC2_GUSBCFG,
         DWC2_GUSBCFG_FORCEHOSTMODE | (5u << DWC2_GUSBCFG_USBTRDTIM_SHIFT));
    uint64_t deadline =
        now_mono_ns() + DWC2_PORT_ENABLE_TIMEOUT_MS * 1000000ULL;
    while ((rd32(h, DWC2_GRSTCTL) & DWC2_GRSTCTL_AHBIDLE) == 0u &&
           wait_deadline(deadline)) {
        arch_cpu_relax();
    }
    wr32(h, DWC2_GRSTCTL, DWC2_GRSTCTL_AHBIDLE | DWC2_GRSTCTL_CSFTRST);
    deadline = now_mono_ns() + DWC2_PORT_ENABLE_TIMEOUT_MS * 1000000ULL;
    while ((rd32(h, DWC2_GRSTCTL) & DWC2_GRSTCTL_CSFTRST) != 0u &&
           wait_deadline(deadline)) {
        arch_cpu_relax();
    }
    wr32(h, DWC2_GRSTCTL,
         DWC2_GRSTCTL_AHBIDLE |
             (0x10u << DWC2_GRSTCTL_TXFNUM_SHIFT) /* all TX FIFOs */ |
             DWC2_GRSTCTL_TXFFLSH | DWC2_GRSTCTL_RXFFLSH);
    deadline = now_mono_ns() + DWC2_PORT_ENABLE_TIMEOUT_MS * 1000000ULL;
    while ((rd32(h, DWC2_GRSTCTL) &
            (DWC2_GRSTCTL_TXFFLSH | DWC2_GRSTCTL_RXFFLSH)) != 0u &&
           wait_deadline(deadline)) {
        arch_cpu_relax();
    }

    /* Enable global interrupts and DMA. Only the bulk IN channel raises the
     * controller interrupt: the control and bulk OUT channels are polled
     * synchronously, so their channel interrupt masks stay clear. */
    wr32(h, DWC2_GAHBCFG, DWC2_GAHBCFG_GLBL_INTR_EN | DWC2_GAHBCFG_DMA_EN);
    wr32(h, DWC2_GINTSTS, 0xFFFFFFFFu);
    wr32(h, DWC2_GINTMSK, DWC2_GINTSTS_HCHINT);
    wr32(h, DWC2_HAINTMSK, 1u << 2);
    wr32(h, DWC2_HCINTMSK(0), 0u);
    wr32(h, DWC2_HCINTMSK(1), 0u);
    wr32(h, DWC2_HCINTMSK(2), DWC2_HCINT_CHHLTD);

    /* Root port bring-up: wait for the device, clear change bits, apply power,
     * drive reset, and wait for the enabled state. */
    deadline = now_mono_ns() + DWC2_PORT_CONNECT_TIMEOUT_MS * 1000000ULL;
    for (;;) {
        uint32_t hprt = rd32(h, DWC2_HPRT0);
        if ((hprt & DWC2_HPRT0_CONNSTS) != 0u) {
            break;
        }
        if (!wait_deadline(deadline)) {
            return -1;
        }
        arch_cpu_relax();
    }
    /* HPRT0 change bits (CONNDET, ENACHG, OVRCURRCHG) and PRTENA are W1C or
     * self-setting; mask them out of every value that only means to touch PWR
     * or RST so a stray 1 can never disable the port. */
    const uint32_t w1c =
        DWC2_HPRT0_CONNDET | DWC2_HPRT0_ENACHG | DWC2_HPRT0_OVRCURRCHG;
    const uint32_t keep_mask =
        ~(w1c | DWC2_HPRT0_ENA | DWC2_HPRT0_RST | DWC2_HPRT0_PWR);
    uint32_t hprt = rd32(h, DWC2_HPRT0);
    wr32(h, DWC2_HPRT0, (hprt & keep_mask) | DWC2_HPRT0_PWR);
    hprt = rd32(h, DWC2_HPRT0);
    wr32(h, DWC2_HPRT0, (hprt & keep_mask) | DWC2_HPRT0_RST);
    deadline = now_mono_ns() + 200u * 1000000ULL;
    while ((rd32(h, DWC2_HPRT0) & DWC2_HPRT0_RST) != 0u &&
           wait_deadline(deadline)) {
        arch_cpu_relax();
    }
    hprt = rd32(h, DWC2_HPRT0);
    wr32(h, DWC2_HPRT0, hprt & ~(DWC2_HPRT0_RST | DWC2_HPRT0_ENA | w1c));
    deadline = now_mono_ns() + DWC2_PORT_ENABLE_TIMEOUT_MS * 1000000ULL;
    for (;;) {
        hprt = rd32(h, DWC2_HPRT0);
        if ((hprt & DWC2_HPRT0_ENA) != 0u) {
            break;
        }
        if (!wait_deadline(deadline)) {
            return -1;
        }
        arch_cpu_relax();
    }
    /* Clear the connect and enable change bits with PRTENA left at 0 and port
     * power kept on. */
    wr32(h, DWC2_HPRT0, w1c | DWC2_HPRT0_PWR);
    h->port_speed =
        (rd32(h, DWC2_HPRT0) & DWC2_HPRT0_SPD_MASK) >> DWC2_HPRT0_SPD_SHIFT;
    h->port_enabled = 1;
    return 0;
}
