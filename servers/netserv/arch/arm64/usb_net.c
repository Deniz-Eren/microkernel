/**
 * @file     usb_net.c
 * @brief    Ring 3 CDC-ECM USB network backend over the BCM2711 DWC2 host
 *
 * @details  This backend enumerates the QEMU `usb-net` CDC Ethernet device on
 * the DWC2 root port, switches the data interface to its bulk alternate
 * setting, and moves Ethernet frames over the bulk endpoints. It verifies the
 * USB chapter 9 sequence, the CDC union and Ethernet functional descriptors,
 * and the bulk endpoint addresses against the device descriptors before it
 * reports the NIC ready ({need}`COMP_IPC_0018`, {need}`ADR_0024`).
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/intr.h>
#include <sys/vm.h>
#include <time.h>
#include "dwc2_host.h"
#include "net_internal.h"

#define DWC2_MPS_FS 64u
#define DWC2_MPS_HS 512u

/* need:: COMP_IPC_0018 */

/* BCM2711 DWC2 OTG controller: `BCM2711_PERIPH` Sec. 1.2 base 0xFE980000,
 * GIC-400 SPI 73 -> INTID 105 (`BCM2711_PERIPH` Sec. 6.3). */
#define DWC2_BCM2711_BASE 0xFE980000ULL
#define DWC2_BCM2711_INTID 105u

#define USB_DIR_IN 0x80u
#define USB_REQ_CLEAR_FEATURE 0x01u
#define USB_REQ_SET_ADDRESS 0x05u
#define USB_FEATURE_ENDPOINT_HALT 0x0000u
#define USB_REQ_GET_DESCRIPTOR 0x06u
#define USB_REQ_SET_CONFIGURATION 0x09u
#define USB_REQ_SET_INTERFACE 0x0Bu
#define USB_LANGID_EN_US 0x0409u

#define USB_DESC_DEVICE 0x01u
#define USB_DESC_CONFIGURATION 0x02u
#define USB_DESC_STRING 0x03u
#define USB_DESC_INTERFACE 0x04u
#define USB_DESC_ENDPOINT 0x05u
#define USB_DESC_CS_INTERFACE 0x24u

#define USB_CLASS_CDC_CONTROL 0x02u
#define USB_CLASS_CDC_DATA 0x0Au

#define USB_CDC_SUBCLASS_ETHERNET 0x06u
#define USB_CDC_SUBTYPE_UNION 0x06u
#define USB_CDC_SUBTYPE_ETHERNET 0x0Fu
#define USB_CDC_REQ_SET_ETHERNET_PACKET_FILTER 0x43u
/* USB CDC-ECM 1.2 Table 8 packet filter bitmap bits. */
#define USB_CDC_PF_ALL_MULTICAST (1u << 1)
#define USB_CDC_PF_DIRECTED (1u << 2)
#define USB_CDC_PF_BROADCAST (1u << 3)
#define USB_CDC_PF_DEFAULT                                                     \
    (USB_CDC_PF_DIRECTED | USB_CDC_PF_ALL_MULTICAST | USB_CDC_PF_BROADCAST)

#define USB_EP_TYPE_BULK 0x02u

#define USB_NET_DMA_LEN 8192u
#define USB_NET_ENUM_BUF 512u

typedef struct {
    int ready;
    dwc2_host_t usb;
    uint8_t dev_addr;
    uint8_t ep_bulk_in;
    uint8_t ep_bulk_out;
    uint8_t mac[6];
    uint8_t ctrl_if;
    uint8_t data_if;
    uint8_t data_alt;
    uint8_t mac_idx;
    uint8_t config_value;
    uint32_t bulk_mps;
    uint64_t irq_count;
    uint64_t rx_packets;
    uint64_t tx_packets;
    uint64_t rx_bytes;
    uint64_t tx_bytes;
} usb_net_t;

static usb_net_t g_n;

static void setup_req(uint8_t out[8], uint8_t bm_req, uint8_t b_req,
                      uint16_t val, uint16_t idx, uint16_t len) {
    out[0] = bm_req;
    out[1] = b_req;
    out[2] = (uint8_t)(val & 0xFFu);
    out[3] = (uint8_t)(val >> 8);
    out[4] = (uint8_t)(idx & 0xFFu);
    out[5] = (uint8_t)(idx >> 8);
    out[6] = (uint8_t)(len & 0xFFu);
    out[7] = (uint8_t)(len >> 8);
}

static int ctrl_in(dwc2_host_t *h, uint8_t bm_req, uint8_t b_req, uint16_t val,
                   uint16_t idx, uint8_t *data, uint16_t len,
                   uint16_t *act_len) {
    uint8_t setup[8];
    setup_req(setup, bm_req, b_req, val, idx, len);
    return dwc2_ctrl_xfer(h, g_n.dev_addr, setup, data, len, act_len);
}

static int ctrl_out(dwc2_host_t *h, uint8_t bm_req, uint8_t b_req, uint16_t val,
                    uint16_t idx) {
    uint8_t setup[8];
    setup_req(setup, bm_req, b_req, val, idx, 0u);
    return dwc2_ctrl_xfer(h, g_n.dev_addr, setup, NULL, 0u, NULL);
}

/* Read one string descriptor and convert the iMACAddress ASCII hex string
 * ("aabbccddeeff", UTF-16LE on the wire) into six bytes. */
static int read_mac_string(dwc2_host_t *h, uint8_t idx, uint8_t mac_out[6]) {
    uint8_t buf[USB_NET_ENUM_BUF];
    uint16_t act = 0u;
    int rc = ctrl_in(h, USB_DIR_IN, USB_REQ_GET_DESCRIPTOR,
                     (USB_DESC_STRING << 8) | idx, USB_LANGID_EN_US, buf,
                     USB_NET_ENUM_BUF, &act);
    if (rc != DWC2_XFER_OK || act < 26u || buf[0] < 26u ||
        buf[1] != USB_DESC_STRING) {
        return -1;
    }
    for (int i = 0; i < 6; i++) {
        uint8_t hi = 0u;
        uint8_t lo = 0u;
        int ok = 1;
        for (int nib = 0; nib < 2 && ok; nib++) {
            uint8_t c = buf[2u + (uint32_t)i * 4u + (uint32_t)nib * 2u];
            uint8_t v;
            if (c >= (uint8_t)'0' && c <= (uint8_t)'9') {
                v = (uint8_t)(c - (uint8_t)'0');
            } else if (c >= (uint8_t)'a' && c <= (uint8_t)'f') {
                v = (uint8_t)(c - (uint8_t)'a' + 10u);
            } else if (c >= (uint8_t)'A' && c <= (uint8_t)'F') {
                v = (uint8_t)(c - (uint8_t)'A' + 10u);
            } else {
                ok = 0;
                v = 0u;
            }
            if (nib == 0) {
                hi = v;
            } else {
                lo = v;
            }
        }
        if (!ok) {
            return -1;
        }
        mac_out[i] = (uint8_t)((hi << 4) | lo);
    }
    return 0;
}

/* Walk one configuration descriptor and collect the CDC union, the Ethernet
 * functional descriptor MAC string index, and the bulk endpoint addresses and
 * sizes of the data interface alternate setting. Returns 0 when the
 * configuration is a CDC Ethernet configuration, 1 when it is another
 * configuration type, and -1 on a transfer or descriptor error. */
static int parse_config(dwc2_host_t *h, uint8_t cfg_idx) {
    uint8_t buf[USB_NET_ENUM_BUF];
    uint16_t act = 0u;
    int rc =
        ctrl_in(h, USB_DIR_IN, USB_REQ_GET_DESCRIPTOR,
                (USB_DESC_CONFIGURATION << 8) | cfg_idx, 0u, buf, 9u, &act);
    if (rc != DWC2_XFER_OK || act < 9u || buf[0] < 9u ||
        buf[1] != USB_DESC_CONFIGURATION) {
        return -1;
    }
    uint16_t total = (uint16_t)(buf[2] | ((uint16_t)buf[3] << 8));
    if (total < 9u || total > USB_NET_ENUM_BUF) {
        return -1;
    }
    rc = ctrl_in(h, USB_DIR_IN, USB_REQ_GET_DESCRIPTOR,
                 (USB_DESC_CONFIGURATION << 8) | cfg_idx, 0u, buf, total, &act);
    if (rc != DWC2_XFER_OK || act < total) {
        return -1;
    }

    uint32_t off = 0u;
    int data_if_alt_active = 0;
    int got_in = 0;
    int got_out = 0;
    int is_ethernet = 0;
    int got_union = 0;
    uint32_t in_mps = 0u;
    uint32_t out_mps = 0u;
    g_n.ctrl_if = 0u;
    g_n.data_if = 0u;
    g_n.data_alt = 0u;
    g_n.mac_idx = 0u;
    g_n.config_value = buf[5];
    while (off + 2u <= (uint32_t)total) {
        uint8_t blen = buf[off];
        uint8_t btype = buf[off + 1u];
        if (blen < 2u || off + blen > (uint32_t)total) {
            break;
        }
        if (btype == USB_DESC_INTERFACE && blen >= 9u) {
            /* USB 2.0 Table 9-12: bInterfaceNumber, bAlternateSetting,
             * bNumEndpoints, bInterfaceClass, bInterfaceSubClass. */
            uint8_t if_num = buf[off + 2u];
            uint8_t alt = buf[off + 3u];
            uint8_t num_eps = buf[off + 4u];
            uint8_t class_code = buf[off + 5u];
            uint8_t subclass = buf[off + 6u];
            if (!is_ethernet && alt == 0u &&
                class_code == USB_CLASS_CDC_CONTROL &&
                subclass == USB_CDC_SUBCLASS_ETHERNET) {
                is_ethernet = 1;
                g_n.ctrl_if = if_num;
            }
            data_if_alt_active =
                (got_union && class_code == USB_CLASS_CDC_DATA &&
                 if_num == g_n.data_if && num_eps >= 2u);
            if (data_if_alt_active) {
                g_n.data_alt = alt;
            }
        } else if (btype == USB_DESC_ENDPOINT && blen >= 7u &&
                   data_if_alt_active) {
            uint8_t ep_addr = buf[off + 2u];
            uint8_t attrs = buf[off + 3u];
            uint16_t mps =
                (uint16_t)((buf[off + 4u] | ((uint16_t)buf[off + 5u] << 8)) &
                           0x07FFu);
            if ((attrs & 0x03u) == USB_EP_TYPE_BULK) {
                if ((ep_addr & USB_DIR_IN) != 0u) {
                    g_n.ep_bulk_in = (uint8_t)(ep_addr & 0x0Fu);
                    in_mps = mps;
                    got_in = 1;
                } else {
                    g_n.ep_bulk_out = (uint8_t)(ep_addr & 0x0Fu);
                    out_mps = mps;
                    got_out = 1;
                }
            }
        } else if (btype == USB_DESC_CS_INTERFACE && blen >= 5u) {
            uint8_t subtype = buf[off + 2u];
            if (subtype == USB_CDC_SUBTYPE_ETHERNET && blen >= 6u) {
                g_n.mac_idx = buf[off + 3u];
            } else if (subtype == USB_CDC_SUBTYPE_UNION && is_ethernet) {
                uint8_t master = buf[off + 3u];
                if (master == g_n.ctrl_if) {
                    g_n.data_if = buf[off + 4u];
                    got_union = 1;
                }
            }
        }
        off += blen;
    }
    if (!is_ethernet || !got_union || !got_in || !got_out ||
        g_n.mac_idx == 0u) {
        return 1; /* Not a CDC Ethernet configuration; try the next one. */
    }
    g_n.bulk_mps = (in_mps > 0u && out_mps > 0u)
                       ? ((in_mps < out_mps) ? in_mps : out_mps)
                       : (in_mps > 0u ? in_mps : out_mps);
    return 0;
}

int net_nic_init(int irq_chan, uint8_t mac_out[6]) {
    memset(&g_n, 0, sizeof(g_n));

    uint64_t dma_phys = 0ULL;
    long dma_va = DMAAlloc(USB_NET_DMA_LEN, &dma_phys);
    if (dma_va < 0 || dma_phys == 0ULL) {
        return -1;
    }
    uint8_t *dma_base = (uint8_t *)(uintptr_t)dma_va;

    if (dwc2_host_init(&g_n.usb, DWC2_BCM2711_BASE, DWC2_BCM2711_INTID,
                       dma_phys, dma_base, USB_NET_DMA_LEN) != 0) {
        (void)VMUnmap((uintptr_t)dma_va, USB_NET_DMA_LEN);
        return -1;
    }

    /* Chapter 9 enumeration against the root port device at address 0: probe
     * the first 8 bytes first (`USB20` Sec. 5.5.3) to learn bMaxPacketSize0 for
     * 8-, 16-, 32-, or 64-byte full-speed devices before SET_ADDRESS. */
    uint8_t dev_desc[18];
    uint16_t act = 0u;
    int rc = ctrl_in(&g_n.usb, USB_DIR_IN, USB_REQ_GET_DESCRIPTOR,
                     (USB_DESC_DEVICE << 8), 0u, dev_desc, 8u, &act);
    if (rc != DWC2_XFER_OK || act < 8u || dev_desc[0] < 18u ||
        dev_desc[1] != USB_DESC_DEVICE) {
        goto fail;
    }
    if (g_n.usb.port_speed == 0u) {
        if (dev_desc[7] != DWC2_MPS_FS) {
            goto fail;
        }
    } else if (dev_desc[7] != 8u && dev_desc[7] != 16u && dev_desc[7] != 32u &&
               dev_desc[7] != DWC2_MPS_FS) {
        goto fail;
    }
    g_n.usb.ep0_mps = dev_desc[7];

    rc = ctrl_out(&g_n.usb, 0x00u, USB_REQ_SET_ADDRESS, 5u, 0u);
    if (rc != DWC2_XFER_OK) {
        goto fail;
    }
    /* USB 2.0 Sec. 9.2.6.3: allow at least 2 ms SET_ADDRESS recovery time. */
    struct timespec addr_rcy = {.tv_sec = 0, .tv_nsec = 2000000L};
    (void)nanosleep(&addr_rcy, NULL);
    g_n.dev_addr = 5u;

    rc = ctrl_in(&g_n.usb, USB_DIR_IN, USB_REQ_GET_DESCRIPTOR,
                 (USB_DESC_DEVICE << 8), 0u, dev_desc, 18u, &act);
    if (rc != DWC2_XFER_OK || act < 18u || dev_desc[0] < 18u ||
        dev_desc[1] != USB_DESC_DEVICE) {
        goto fail;
    }

    /* Walk every configuration and select the CDC Ethernet one; devices may
     * also expose vendor or RNDIS configurations first. */
    int found = 0;
    for (uint8_t cfg = 0u; cfg < dev_desc[17] && !found; cfg++) {
        found = (parse_config(&g_n.usb, cfg) == 0);
    }
    if (!found) {
        goto fail;
    }
    if (read_mac_string(&g_n.usb, g_n.mac_idx, g_n.mac) != 0) {
        goto fail;
    }

    /* Validate legal USB 2.0 Sec. 5.8.3 bulk wMaxPacketSize values: 512 B for
     * high speed (HPRT0.PRTSPD == 0), or {8, 16, 32, 64} B for full speed. */
    if (g_n.usb.port_speed == 0u) {
        if (g_n.bulk_mps != DWC2_MPS_HS) {
            goto fail;
        }
    } else {
        if (g_n.bulk_mps != 8u && g_n.bulk_mps != 16u && g_n.bulk_mps != 32u &&
            g_n.bulk_mps != DWC2_MPS_FS) {
            goto fail;
        }
    }
    g_n.usb.bulk_mps = g_n.bulk_mps;

    rc = ctrl_out(&g_n.usb, 0x00u, USB_REQ_SET_CONFIGURATION, g_n.config_value,
                  0u);
    if (rc != DWC2_XFER_OK) {
        goto fail;
    }
    /* CDC data interface: switch to the bulk alternate setting. */
    rc = ctrl_out(&g_n.usb, 0x01u, USB_REQ_SET_INTERFACE, g_n.data_alt,
                  g_n.data_if);
    if (rc != DWC2_XFER_OK) {
        goto fail;
    }
    /* CDC Ethernet packet filter: directed, all-multicast, broadcast. */
    rc = ctrl_out(&g_n.usb, 0x21u, USB_CDC_REQ_SET_ETHERNET_PACKET_FILTER,
                  USB_CDC_PF_DEFAULT, g_n.ctrl_if);
    if (rc != DWC2_XFER_OK) {
        goto fail;
    }

    if (AttachIntrEvent(DWC2_BCM2711_INTID, irq_chan, PULSE_CODE_IRQ,
                        DWC2_BCM2711_INTID) != 0) {
        goto fail;
    }

    g_n.ready = 1;
    memcpy(mac_out, g_n.mac, 6u);

    /* Arm the persistent bulk IN channel: it stays enabled and raises one
     * channel-halt interrupt per received frame. */
    dwc2_arm_bulk_in(&g_n.usb, 2u, g_n.dev_addr, g_n.ep_bulk_in);

    printf("[OK] netserv usb-net ready: addr=%u eps=%u/%u speed=%u"
           " mac=%02x:%02x:%02x:%02x:%02x:%02x\n",
           g_n.dev_addr, g_n.ep_bulk_out, g_n.ep_bulk_in, g_n.usb.port_speed,
           g_n.mac[0], g_n.mac[1], g_n.mac[2], g_n.mac[3], g_n.mac[4],
           g_n.mac[5]);
    return 0;

fail:
    dwc2_host_deinit(&g_n.usb);
    (void)VMUnmap((uintptr_t)dma_va, USB_NET_DMA_LEN);
    return -1;
}

int net_nic_is_ready(void) {
    return g_n.ready;
}

const char *net_nic_name(void) {
    return "usb-net";
}

void net_nic_drain_rx(void) {
    if (!g_n.ready) {
        return;
    }
    dwc2_host_t *h = &g_n.usb;
    for (;;) {
        uint32_t act = 0u;
        int rc = dwc2_poll_bulk_in(h, 2u, &act);
        if (rc <= 0) {
            if (rc == DWC2_XFER_STALL) {
                /* USB 2.0 Sec. 9.4.1: clear endpoint halt and reset toggle to
                 * DATA0 before re-arming the bulk IN channel. */
                (void)ctrl_out(h, 0x02u, USB_REQ_CLEAR_FEATURE,
                               USB_FEATURE_ENDPOINT_HALT,
                               (uint16_t)(USB_DIR_IN | g_n.ep_bulk_in));
                h->chan[2].next_pid = DWC2_PID_DATA0;
                dwc2_arm_bulk_in(h, 2u, g_n.dev_addr, g_n.ep_bulk_in);
            } else if (rc < 0) {
                /* Non-stall error: re-arm the channel and keep polling. */
                dwc2_arm_bulk_in(h, 2u, g_n.dev_addr, g_n.ep_bulk_in);
            }
            return;
        }
        if (act > 0u) {
            g_n.rx_packets++;
            g_n.rx_bytes += act;
            if (act >= ETH_HDR_LEN && act <= ETH_FRAME_MAX) {
                net_rx_eth(h->chan[2].buf_va, act);
            }
        }
        dwc2_arm_bulk_in(h, 2u, g_n.dev_addr, g_n.ep_bulk_in);
    }
}

void net_nic_handle_irq(uint32_t irq_val) {
    if (!g_n.ready) {
        return;
    }
    g_n.irq_count++;
    /* Drain first: the level-triggered DWC2 line stays asserted until the
     * channel interrupt status is cleared and the channel is re-armed. Sync
     * posted DWC2 MMIO writes before unmasking GIC-400 SPI 73. */
    net_nic_drain_rx();
    dwc2_sync_irq(&g_n.usb, 2u);
    (void)IntrUnmask(irq_val);
}

int net_nic_tx(const uint8_t *frame, uint32_t len) {
    if (!g_n.ready) {
        return -ENETDOWN;
    }
    if (!frame || len < ETH_HDR_LEN || len > ETH_FRAME_MAX) {
        return -EINVAL;
    }
    int rc = dwc2_bulk_out(&g_n.usb, g_n.dev_addr, g_n.ep_bulk_out, frame, len);
    if (rc == DWC2_XFER_STALL) {
        (void)ctrl_out(&g_n.usb, 0x02u, USB_REQ_CLEAR_FEATURE,
                       USB_FEATURE_ENDPOINT_HALT, (uint16_t)g_n.ep_bulk_out);
        g_n.usb.chan[1].next_pid = DWC2_PID_DATA0;
        return -EIO;
    }
    if (rc != DWC2_XFER_OK) {
        return -EIO;
    }
    g_n.tx_packets++;
    g_n.tx_bytes += len;
    return 0;
}

void net_nic_get_counters(uint64_t *irqs, uint64_t *rx_pkts, uint64_t *tx_pkts,
                          uint64_t *rx_bytes, uint64_t *tx_bytes) {
    if (irqs) {
        *irqs = g_n.irq_count;
    }
    if (rx_pkts) {
        *rx_pkts = g_n.rx_packets;
    }
    if (tx_pkts) {
        *tx_pkts = g_n.tx_packets;
    }
    if (rx_bytes) {
        *rx_bytes = g_n.rx_bytes;
    }
    if (tx_bytes) {
        *tx_bytes = g_n.tx_bytes;
    }
}
