# USB Device and Host Specification URL Map

Specification catalog and chapter index for USB 2.0 device stacks, CDC-ACM 1.2
class protocols, Synopsys DesignWare USB 2.0 OTG (DWC2) PIO controllers, and
Intel xHCI 1.2 host controllers. This file routes to canonical root
specifications and reference portals. It has no specification prose. The
authoritative factual index is `usb-manifest.tsv` in this directory.

Trademark notice: USB® is a registered trademark of USB Implementers Forum, Inc.
Synopsys® and DesignWare® are registered trademarks of Synopsys, Inc. Intel® is
a registered trademark of Intel Corporation. Raspberry Pi® is a registered
trademark of Raspberry Pi Ltd. This document is not a certification, and it
implies no endorsement by USB Implementers Forum, Inc., Synopsys, Inc., Intel
Corporation, or Raspberry Pi Ltd.

## Root Specification Catalog

| Spec ID | Official Title | Revision | Publisher | Canonical Root URL |
| --- | --- | --- | --- | --- |
| `USB20` | Universal Serial Bus Specification | `Rev. 2.0` | USB Implementers Forum | `https://www.usb.org/document-library/usb-20-specification` |
| `USB_CDC12` | USB Class Definitions for Communications Devices (`CDC120`) | `Rev. 1.2` | USB Implementers Forum | `https://www.usb.org/document-library/class-definitions-communication-devices-12` |
| `USB_PSTN12` | USB Communications Class Subclass Specification for PSTN Devices (`PSTN120`) | `Rev. 1.2` | USB Implementers Forum | `https://www.usb.org/document-library/class-definitions-communication-devices-12` |
| `DWC2_BCM2711` | BCM2711 ARM Peripherals (Chapter 13: USB) | `BCM2711` | Raspberry Pi Ltd | `https://datasheets.raspberrypi.com/bcm2711/bcm2711-peripherals.pdf` |
| `DWC2_DATABOOK` | DesignWare Cores USB 2.0 Hi-Speed On-The-Go (OTG) Databook | `DWC_otg` | Synopsys, Inc. | `https://www.synopsys.com/designware-ip/interface-ip/usb.html` |
| `XHCI12` | Intel eXtensible Host Controller Interface for Universal Serial Bus (xHCI) | `Rev. 1.2b` | Intel Corporation | `https://www.intel.com/content/www/us/en/products/docs/io/universal-serial-bus/extensible-host-controler-interface-usb-xhci.html` |

Note on document access: `USB20`, `USB_CDC12`, `USB_PSTN12`, `DWC2_BCM2711`, and
`XHCI12` are directly downloadable from their linked publisher URLs.
`DWC2_DATABOOK` links to Synopsys's public DesignWare USB IP portal because the
full Databook PDF requires vendor access; this manifest stores only factual
hardware register offsets and bit positions with no copied specification prose.

## USB 2.0 Specification (`USB20`) Chapter Index

| Chapter | Topic | Scope Group |
| --- | --- | --- |
| `Ch. 4` | Architectural Overview (Bus Topology, Transfer Types) | `USB20_CH8` |
| `Ch. 5` | USB Data Flow Model (Control, Bulk, Interrupt, Isochronous) | `USB20_CH8` |
| `Ch. 7` | Electrical (Reset Signaling, High-Speed Chirp, Pull-ups) | `USB20_CH8` |
| `Ch. 8` | Protocol Layer (PIDs, Token/Data/Handshake Packets, Data Toggles, ZLP) | `USB20_CH8` |
| `Ch. 9` | USB Device Framework (Device States, Setup Packet, Standard Requests, Descriptors) | `USB20_CH9` |

## USB CDC 1.2 and PSTN 1.2 (`USB_CDC12`, `USB_PSTN12`) Chapter Index

| Spec ID | Chapter | Topic | Scope Group |
| --- | --- | --- | --- |
| `USB_CDC12` | `Ch. 4` | Class and Subclass Codes (`0x02` CDC, `0x0A` CDC Data) | `CDC12` |
| `USB_CDC12` | `Ch. 5` | Descriptors (`CS_INTERFACE = 0x24`, Header, Union Functional Descriptors) | `CDC12` |
| `USB_PSTN12` | `Ch. 5` | PSTN Functional Descriptors (Call Management `0x01`, ACM `0x02`) | `PSTN12` |
| `USB_PSTN12` | `Ch. 6` | PSTN Class Requests (`SET_LINE_CODING`, `GET_LINE_CODING`, `SET_CONTROL_LINE_STATE`) and Notifications | `PSTN12` |

## Synopsys DWC2 Register Map Index (`DWC2_BCM2711`, `DWC2_DATABOOK`)

| Offset Range | Register Block | Scope Group |
| --- | --- | --- |
| `0x000..0x3FF` | Core Global CSRs (`GOTGCTL`, `GAHBCFG`, `GUSBCFG`, `GRSTCTL`, `GINTSTS`, `GINTMSK`, `GRXSTSP`, `GRXFSIZ`, `GNPTXFSIZ`, `GSNPSID`) | `DWC2_CORE` |
| `0x800..0x8FF` | Device Global CSRs (`DCFG`, `DCTL`, `DSTS`, `DIEPMSK`, `DOEPMSK`, `DAINT`, `DAINTMSK`) | `DWC2_DEV` |
| `0x900..0xAFF` | Device IN Endpoint CSRs (`DIEPCTL0 = 0x900`, `DIEPINT0 = 0x908`, `DIEPTSIZ0 = 0x910`, `DTXFSTS0 = 0x918`) | `DWC2_EP0` |
| `0xB00..0xCFF` | Device OUT Endpoint CSRs (`DOEPCTL0 = 0xB00`, `DOEPINT0 = 0xB08`, `DOEPTSIZ0 = 0xB10`) | `DWC2_EP0` |
| `0x1000..0x1FFFF` | Endpoint Data FIFOs (`DFIFO0 = 0x1000`, stride `0x1000` per endpoint) | `DWC2_FIFO` |

## Intel xHCI 1.2 (`XHCI12`) Chapter Index

| Chapter | Topic | Scope Group |
| --- | --- | --- |
| `Ch. 4` | Operational Model (Initialization, Command/Transfer/Event Rings, Slot Enumeration) | `XHCI_RING` |
| `Ch. 5` | Register Interface (Capability, Operational, Runtime, Doorbell, Extended Caps) | `XHCI_CAP` |
| `Ch. 6` | Data Structures (DCBAA, Device/Slot/Endpoint Contexts, TRB Formats, Completion Codes) | `XHCI_RING` |
