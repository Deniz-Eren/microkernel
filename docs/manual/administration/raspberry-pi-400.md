# Raspberry Pi 400 Hardware Setup

The `arm64` target supports bare-metal RAM-boot on Raspberry Pi 400 (BCM2711)
over a single direct USB-C cable with hardware watchdog recovery.

## Hardware-in-the-Loop Boot Flow

```mermaid
flowchart TD
    ROM["Pi 400 Boot ROM (USB-C RPIBOOT 0a5c:2711)"]
    RPI["Host rpiboot pushes start4.elf + microkernel8.img"]
    WDT["_start arms BCM2711 PM Watchdog (0xFE10001C / 0xFE100024)"]
    USB["Ring 3 usbserv opens USB-C CDC-ACM (/dev/ttyACM0)"]
    RST["arm64_watchdog_reboot_now() or timeout resets SoC"]

    ROM --> RPI
    RPI --> WDT
    WDT --> USB
    USB --> RST
    RST --> ROM
```

## One-Time Target Preparation

1. Boot Raspberry Pi OS from the flash medium and run `rpi-eeprom-config` to set
   `BOOT_ORDER=0xf31` in the SPI EEPROM.
2. Copy `start4.elf`, `fixup4.dat`, `bcm2711-rpi-400.dtb`, and
   `overlays/dwc2.dtbo` to the Linux host.
3. Power off the Pi 400 and remove the flash medium permanently.
4. Connect the Pi 400 USB-C port directly to a Linux host USB port (5 V, at
   least 1.5 A). Confirm `0a5c:2711` appears in `lsusb`.

## Watchdog Recovery (`reboot_mode: watchdog`)

The active configuration in `boards/rpi400.yaml` uses `reboot_mode: watchdog`.
`_start` arms the BCM2711 PM hardware watchdog before MMU setup so a hung test
resets back to `0a5c:2711` automatically without touching the USB-C cable.

```{note}
If an early boot defect locks up before `_start` arms the watchdog, unplug and
replug the USB-C cable manually to re-enter `RPIBOOT`.
```

## See Also

- [Installation and Build Setup](../getting-started/installation.md)
- [Ring 3 Driver Model](../drivers/driver-model.md)
