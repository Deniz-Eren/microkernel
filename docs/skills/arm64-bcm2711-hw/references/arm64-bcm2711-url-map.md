# Arm64 and BCM2711 Specification URL Map

Specification catalog and chapter index for 64-bit Arm (AArch64) and Raspberry
Pi 4 / 400 (BCM2711) hardware development. This file routes to canonical root
specifications and reference portals. It has no specification prose. The
authoritative factual index is `arm64-bcm2711-manifest.tsv` in this directory.

Trademark notice: Arm® and Cortex® are registered trademarks of Arm Limited (or
its subsidiaries or affiliates) in the US and/or elsewhere. Raspberry Pi® is a
registered trademark of Raspberry Pi Ltd. Broadcom® is a registered trademark of
Broadcom Inc. PCIe® is a registered trademark of PCI-SIG. This document is not a
certification, and it implies no endorsement by Arm Limited, Raspberry Pi Ltd,
Broadcom Inc., or PCI-SIG.

## Root Specification Catalog

| Spec ID | Official Title | Document ID / Rev | Publisher | Canonical Root URL |
| --- | --- | --- | --- | --- |
| `ARM_ARM` | Arm Architecture Reference Manual for A-profile architecture | `DDI 0487` (Armv8-A) | Arm Limited | `https://developer.arm.com/documentation/ddi0487/latest/` |
| `GICV2_ARCH` | Arm Generic Interrupt Controller Architecture Specification (GICv2) | `IHI 0048B.b` | Arm Limited | `https://developer.arm.com/documentation/ihi0048/b/` |
| `GIC400_TRM` | Arm CoreLink GIC-400 Generic Interrupt Controller Technical Reference Manual | `DDI 0471B` | Arm Limited | `https://developer.arm.com/documentation/ddi0471/b/` |
| `PL011_TRM` | Arm PrimeCell UART (PL011) Technical Reference Manual | `DDI 0183G` | Arm Limited | `https://developer.arm.com/documentation/ddi0183/g/` |
| `BCM2711_PERIPH` | BCM2711 ARM Peripherals | `BCM2711` (2022+) | Raspberry Pi Ltd | `https://datasheets.raspberrypi.com/bcm2711/bcm2711-peripherals.pdf` |
| `AAPCS64` | Procedure Call Standard for the Arm 64-bit Architecture | `IHI 0055` | Arm Limited | `https://github.com/ARM-software/abi-aa/blob/main/aapcs64/aapcs64.rst` |
| `AAELF64` | ELF for the Arm 64-bit Architecture | `IHI 0056` | Arm Limited | `https://github.com/ARM-software/abi-aa/blob/main/aaelf64/aaelf64.rst` |
| `RPI_MBOX` | Raspberry Pi Firmware Mailbox Property Interface | `RPI-MBOX` | Raspberry Pi Ltd | `https://github.com/raspberrypi/firmware/wiki/Mailbox-property-interface` |

## ARM_ARM (`DDI 0487`) Chapter Index

| Part / Chapter | Topic | Scope Group |
| --- | --- | --- |
| `Part B` | The AArch64 Application Level Programmers' Model | `CORE_EL` |
| `Part C` | The AArch64 Instruction Set | `CORE_EL` |
| `Chapter D1` | The AArch64 System Level Programmers' Model (EL0..EL3, Exceptions, Vector Table) | `CORE_EL` |
| `Chapter D5` / `D8` | The AArch64 Virtual Memory System Architecture (VMSAv8-64, 4 KiB granules) | `CORE_MMU` |
| `Chapter D11` | The Generic Timer in AArch64 state | `CORE_TIMER` |
| `Chapter D19` / `D23` | AArch64 System Register Descriptions (`SCTLR`, `TCR`, `MAIR`, `ESR`, `MPIDR`) | `CORE_EL` |

## GICV2_ARCH (`IHI 0048B.b`) and GIC400_TRM (`DDI 0471B`) Index

| Spec ID | Chapter | Topic | Scope Group |
| --- | --- | --- | --- |
| `GICV2_ARCH` | `Ch. 2` | Interrupt Handling and INTID Partitioning (SGI 0-15, PPI 16-31, SPI 32-1019) | `GIC400` |
| `GICV2_ARCH` | `Ch. 3` | Interrupt Prioritization and Spurious IDs (1020-1023) | `GIC400` |
| `GICV2_ARCH` | `Ch. 4` | Distributor (`GICD_*`) and CPU Interface (`GICC_*`) Register Descriptions | `GIC400` |
| `GIC400_TRM` | `Ch. 3` | GIC-400 Programmers Model and Register Map (`0x1000` GICD, `0x2000` GICC) | `GIC400` |

## PL011_TRM (`DDI 0183G`) Chapter Index

| Chapter | Topic | Scope Group |
| --- | --- | --- |
| `Ch. 2` | Functional Overview (UART clock, baud generation, FIFO control) | `PL011` |
| `Ch. 3` | Programmers Model and Register Summary (`UARTDR` through `UARTDMACR`) | `PL011` |

## BCM2711_PERIPH Chapter Index

| Chapter | Topic | Scope Group |
| --- | --- | --- |
| `Ch. 1` | Address Map (Low Peripheral `0xFE000000`, Full 35-bit `0x47E000000`, GIC `0xFF840000`) | `BCM2711_MAP` |
| `Ch. 2` | Auxiliary Peripherals (Mini UART, SPI1, SPI2) | `BCM2711_MAP` |
| `Ch. 4` | DMA Controller | `BCM2711_MAP` |
| `Ch. 5` | General Purpose I/O (GPIO) | `BCM2711_GPIO` |
| `Ch. 6` | Interrupts (GIC-400 SPI table and legacy interrupt mapping) | `GIC400` |
| `Ch. 10` | System Timer | `BCM2711_MAP` |
| `Ch. 11` | UART (PL011 UART0, UART2..UART5) | `PL011` |
| `Ch. 13` | USB (Synopsys DWC2 OTG controller at `0xFE980000`, GIC SPI 73) | `BCM2711_MAP` |

## ABI and Firmware Interface Index (`AAPCS64`, `AAELF64`, `RPI_MBOX`)

| Spec ID | Section | Topic | Scope Group |
| --- | --- | --- | --- |
| `AAPCS64` | `Sec. 6` | Machine Registers, Stack Alignment, and Parameter Passing | `ABI64` |
| `AAELF64` | `Sec. 5` | ELF Header (`EM_AARCH64 = 183`) and Dynamic Relocations | `ABI64` |
| `RPI_MBOX` | `Property` | VideoCore Mailbox Channel 8 Property Tag Buffer Protocol | `BCM2711_MBOX` |
