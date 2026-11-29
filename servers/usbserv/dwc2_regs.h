/**
 * @file     dwc2_regs.h
 * @brief    Synopsys DWC2 core and device-mode register definitions
 *
 * @details  This header defines the register offsets and the bit fields that
 * the Ring 3 DWC2 PIO core uses. The offsets follow the Synopsys DesignWare
 * Cores USB 2.0 On-The-Go controller databook layout. The definitions cover
 * the core global registers, the device global registers, and endpoint 0.
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

/* need:: COMP_IPC_0024 */

#pragma once

#include <stdint.h>

/* Core global registers. */
#define DWC2_GOTGCTL 0x000u
#define DWC2_GOTGINT 0x004u
#define DWC2_GAHBCFG 0x008u
#define DWC2_GUSBCFG 0x00Cu
#define DWC2_GRSTCTL 0x010u
#define DWC2_GINTSTS 0x014u
#define DWC2_GINTMSK 0x018u
#define DWC2_GRXSTSR 0x01Cu
#define DWC2_GRXSTSP 0x020u
#define DWC2_GRXFSIZ 0x024u
#define DWC2_GNPTXFSIZ 0x028u
#define DWC2_GSNPSID 0x040u

/* GAHBCFG bits. */
#define DWC2_GAHBCFG_GINTMSK (1u << 0)

/* GUSBCFG bits. */
#define DWC2_GUSBCFG_PHYSEL (1u << 6)
#define DWC2_GUSBCFG_TRDT_MASK (0xFu << 10)
#define DWC2_GUSBCFG_TRDT_FS (5u << 10)
#define DWC2_GUSBCFG_TRDT_HS (9u << 10)
#define DWC2_GUSBCFG_FDMOD (1u << 30)

/* GRSTCTL bits. */
#define DWC2_GRSTCTL_CSFTRST (1u << 0)
#define DWC2_GRSTCTL_RXFFLSH (1u << 4)
#define DWC2_GRSTCTL_TXFFLSH (1u << 5)
#define DWC2_GRSTCTL_TXFNUM_ALL (0x10u << 6)
#define DWC2_GRSTCTL_AHBIDL (1u << 31)

/* GINTSTS and GINTMSK bits. */
#define DWC2_GINTSTS_SOF (1u << 3)
#define DWC2_GINTSTS_RXFLVL (1u << 4)
#define DWC2_GINTSTS_USBRST (1u << 12)
#define DWC2_GINTSTS_ENUMDONE (1u << 13)
#define DWC2_GINTSTS_INEP (1u << 18)
#define DWC2_GINTSTS_OEP (1u << 19)

/* GRXSTSP fields. */
#define DWC2_GRXSTSP_EPNUM_MASK 0xFu
#define DWC2_GRXSTSP_BCNT_MASK (0x7FFu << 4)
#define DWC2_GRXSTSP_BCNT_SHIFT 4
#define DWC2_GRXSTSP_PKTSTS_MASK (0xFu << 17)
#define DWC2_GRXSTSP_PKTSTS_SHIFT 17
#define DWC2_PKTSTS_OUT_DATA 2u
#define DWC2_PKTSTS_OUT_COMP 3u
#define DWC2_PKTSTS_SETUP_DATA 6u
#define DWC2_PKTSTS_SETUP_COMP 7u

/* Device global registers. */
#define DWC2_DCFG 0x800u
#define DWC2_DCTL 0x804u
#define DWC2_DSTS 0x808u
#define DWC2_DIEPMSK 0x810u
#define DWC2_DOEPMSK 0x814u
#define DWC2_DAINT 0x818u
#define DWC2_DAINTMSK 0x81Cu

/* DCFG fields. */
#define DWC2_DCFG_DEVADDR_MASK (0x7Fu << 4)
#define DWC2_DCFG_DEVADDR_SHIFT 4

/* DCTL bits. */
#define DWC2_DCTL_SFTDISCON (1u << 1)

/* Device endpoint interrupt masks. */
#define DWC2_DIEPMSK_XFERCOMPL (1u << 0)
#define DWC2_DOEPMSK_XFERCOMPL (1u << 0)
#define DWC2_DOEPMSK_SETUP (1u << 3)

/* Endpoint 0 IN registers. */
#define DWC2_DIEPCTL0 0x900u
#define DWC2_DIEPINT0 0x908u
#define DWC2_DIEPTSIZ0 0x910u

/* Endpoint 0 OUT registers. */
#define DWC2_DOEPCTL0 0xB00u
#define DWC2_DOEPINT0 0xB08u
#define DWC2_DOEPTSIZ0 0xB10u

/* Endpoint 0 control bits. */
#define DWC2_EPCTL_USBACTEP (1u << 15)
#define DWC2_EPCTL_STALL (1u << 21)
#define DWC2_EPCTL_CNAK (1u << 26)
#define DWC2_EPCTL_SNAK (1u << 27)
#define DWC2_EPCTL_EPDIS (1u << 30)
#define DWC2_EPCTL_EPENA (1u << 31)

/* Endpoint transfer size fields. */
#define DWC2_EPTSIZ_XFRSIZ_MASK 0x7Fu
#define DWC2_EPTSIZ_PKTCNT (1u << 19)
#define DWC2_DOEPTSIZ0_SUPCNT3 (3u << 29)

/* EP0 SETUP packet size in bytes. */
#define DWC2_SETUP_SIZE 8u

/* Endpoint 0 FIFO data register. */
#define DWC2_DFIFO0 0x1000u
