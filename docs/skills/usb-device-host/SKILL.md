---
name: usb-device-host
description: >-
  Write and audit USB 2.0 device stacks, CDC-ACM class drivers, Synopsys DWC2
  PIO controllers, and Intel xHCI host drivers against canonical USB-IF,
  Synopsys, BCM2711, and Intel specifications. Use this skill when you write or
  review Ring 3 USB servers, Chapter 9 EP0 control transfers, CDC-ACM line
  coding, DWC2 register sequences, or xHCI ring structures.
---

# USB Device and Host Controller Reference

Trademark notice: USB® is a registered trademark of USB Implementers Forum, Inc.
Synopsys® and DesignWare® are registered trademarks of Synopsys, Inc. Intel® is
a registered trademark of Intel Corporation. Raspberry Pi® is a registered
trademark of Raspberry Pi Ltd.

This skill is not a certification. It implies no endorsement by USB Implementers
Forum, Inc., Synopsys, Inc., Intel Corporation, or Raspberry Pi Ltd.

Use this skill to write and audit Ring 3 USB device and host controller stacks.
It routes to canonical specification PDFs and reference portals. It has no
specification prose. Two data files do the routing:

- `references/usb-url-map.md`: root specification catalog, document revisions,
  canonical URLs, and chapter indexes.
- `references/usb-manifest.tsv`: factual index of chapters, Chapter 9 requests,
  descriptors, CDC-ACM codes, DWC2 registers and bitfields, and xHCI structures
  with their canonical URLs.

## Target Specifications

Every USB protocol constant, register offset, and controller sequence must trace
to one of these root documents:

| Spec ID | Document | Revision |
| --- | --- | --- |
| `USB20` | Universal Serial Bus Specification | `Rev. 2.0` |
| `USB_CDC12` | USB Class Definitions for Communications Devices | `Rev. 1.2` |
| `USB_PSTN12` | USB Communications Class Subclass for PSTN | `Rev. 1.2` |
| `DWC2_BCM2711` | BCM2711 ARM Peripherals Ch. 13 (DWC2) | `BCM2711` |
| `DWC2_DATABOOK` | Synopsys DesignWare USB 2.0 HS OTG Databook | `DWC_otg` |
| `XHCI12` | Intel eXtensible Host Controller Interface | `Rev. 1.2b` |

Refer to `references/usb-url-map.md` for canonical root URLs.

## Specification Lookup Workflow

Follow these steps before you write or review USB protocol or driver code.

### Step 1: Resolve Protocol and Register Facts

1. Find the request, descriptor, register, or bitfield in
   `references/usb-manifest.tsv`.
2. Record the `spec_id`, `section`, and `factual_value` from that row.
3. For chapter rules, examine `references/usb-url-map.md` and open only the
   cited section in the root specification.
4. Never rely on mock registers alone. Check every hardware bit position and
   handshake sequence against the manifest before you close a task.

### Step 2: Check Microkernel Placement

Keep all USB drivers and protocol stacks in Ring 3 under `CNV_0007` and
`ADR_0061`:

- Ring 3 (`servers/usbserv/`) owns USB Chapter 9 enumeration, CDC-ACM, DWC2 PIO,
  xHCI rings, and board MMIO adapters.
- Ring 0 gives only `CAP_SYS_INTR`, `VMMapMMIO`, DMA buffer mapping, and IRQ
  pulse delivery.

### Step 3: Run Skill Validation Gates

Run the offline validator before you commit USB or skill changes:

```bash
python3 docs/skills/usb-device-host/scripts/validate_skill.py --audit-repo
```

## Implementation Checklists

### USB 2.0 Chapter 9 Control Transfers (`USB20` Ch. 8 and 9)

- Validate `bmRequestType` direction (bit 7), type (bits 6:5), and recipient
  (bits 4:0) on every SETUP packet. Stall invalid combinations.
- Never truncate descriptor responses at 64 bytes. Segment EP0 IN transfers into
  64-byte packets, and send a zero-length packet (ZLP) when `tx_len < wLength`
  and `tx_len % max_packet == 0`.
- Keep all EP0 response staging buffers inside per-device context structs. Do
  not use global static staging arrays.
- For `SET_ADDRESS`, complete the STATUS IN handshake using the old address
  before the new address takes effect.
- Return exact standard descriptor lengths: Device (`18`), Configuration (`9`),
  Interface (`9`), Endpoint (`7`), and Language ID String (`4`).

### USB CDC-ACM 1.2 Class Protocol (`USB_CDC12`, `USB_PSTN12`)

- Emit a valid 67-byte composite configuration for CDC-ACM. Include
  Configuration (`9`), Control Interface (`9`), Header (`5`), Call Management
  (`5`), ACM (`4`), and Union (`5`) descriptors. Append the Notification
  Endpoint (`7`), Data Interface (`9`), Bulk OUT (`7`), and Bulk IN (`7`)
  descriptors.
- Handle class requests with `bmRequestType` type `CLASS` (`0x20`) and recipient
  `INTERFACE` (`0x01`): `SET_LINE_CODING` (`0x20`), `GET_LINE_CODING` (`0x21`),
  and `SET_CONTROL_LINE_STATE` (`0x22`).
- Decode `LINE_CODING` as 7 packed little-endian bytes (`dwDTERate`,
  `bCharFormat`, `bParityType`, `bDataBits`).
- Track `DTR` (bit 0) and `RTS` (bit 1) from `wValue` in
  `SET_CONTROL_LINE_STATE`.

### Synopsys DWC2 Device-Mode PIO (`DWC2_BCM2711`, `DWC2_DATABOOK`)

- Map BCM2711 DWC2 MMIO at `0xFE980000` (size `0x10000`) and attach GIC-400
  INTID `105` (`32 + SPI 73`).
- Wait for `GRSTCTL.AHBIDL` (bit 31) before reset, trigger `CSFTRST` (bit 0),
  and poll until `CSFTRST`, `RXFFLSH`, and `TXFFLSH` self-clear.
- Keep UTMI+ High-Speed mode on BCM2711 (`GUSBCFG.TRDT = 9`, `FDMOD = bit 30`).
  Do not set `GUSBCFG.PHYSEL` (bit 6), which selects Full-Speed serial PHY.
- Set `GAHBCFG.GINTMSK` (bit 0) to unmask global core interrupts.
- Set `DOEPMSK.SetUP` at bit 3 (`0x08`) and handle `GINTSTS.ENUMDONE` (bit 13)
  as write-1-to-clear.
- Read `GRXSTSP` only while `GINTSTS.RXFLVL` (bit 4) is set. Decode
  `GRXSTSP.PKTSTS` (bits 20:17): `2` is OUT data, `3` is OUT complete, `4` is
  SETUP complete, and `6` is SETUP data.
- For every EP0 IN packet in PIO mode, program `DIEPTSIZ0` and set
  `DIEPCTL0.EPENA | CNAK` before you write 32-bit words into `DFIFO0`
  (`0x1000`).

### Intel xHCI 1.2 Host Controller Readiness (`XHCI12`)

- Locate Capability (`CAPLENGTH`), Operational (`base + CAPLENGTH`), Runtime
  (`base + RTSOFF`), and Doorbell (`base + DBOFF`) register spaces.
- On BCM2711 with VL805 over PCIe, notify firmware with Mailbox tag `0x00030058`
  after PCIe reset so VL805 firmware loads before `USBCMD.HCRST`.
- Stop the controller (`USBCMD.R/S = 0`), wait for `USBSTS.HCH = 1`, assert
  `USBCMD.HCRST = 1`, and wait for `HCRST = 0` and `USBSTS.CNR = 0`.
- Allocate 64-byte-aligned `DCBAA`, Command Ring, Event Ring, and ERST in DMA
  memory, and track the Producer and Consumer Cycle State bits on every TRB.

## Copyright and Originality Rules

- Write goal-oriented wording such as "targets USB 2.0 Chapter 9 interfaces" or
  "targets CDC-ACM 1.2 interfaces". Never claim USB certification or official
  compliance.
- Write all comments, code, and documents in original words. Never copy prose or
  tables verbatim from USB-IF, Synopsys, Raspberry Pi, or Intel PDFs.
- Keep trademark and non-endorsement notices in public documents that name these
  standards or controllers.

## Gotchas

- Never paste specification PDF text into the conversation context. Look up the
  row in `references/usb-manifest.tsv` and cite its `spec_id`, `section`, and
  canonical URL.
- In DWC2, `GRXSTSP` pops the RX FIFO status queue on every read. Use `GRXSTSR`
  (`0x01C`) if you need a non-destructive peek.
- In DWC2, `GRXSTSP.PKTSTS` value `4` (`0b0100`) is SETUP transaction completed,
  and `6` (`0b0110`) is SETUP data packet received. Value `7` is reserved.
