# Raspberry Pi 400 Initial Port and USB-C HIL Document

This document uses the general [HIL test document](hil-testing.md) for the
Raspberry Pi 400 (BCM2711). After one-time configuration, the Pi 400 operates
bare metal in RAM only. The SD slot stays empty. No OS or utility operates on
the target. The active Pi 400 workflow uses the BCM2711 hardware watchdog reboot
method (`reboot_mode: watchdog`) over a single direct USB-C cable.

## Target hardware and boot chain

The BCM2711 provides four Cortex-A72 cores, the GIC-400 interrupt controller,
and ARM generic timers. It also includes the Power Management (`PM`) hardware
watchdog at `0xFE100000` and the Synopsys DWC2 USB 2.0 OTG controller at
`0xFE980000`. The boot chain for the HIL loop is:

```mermaid
flowchart TD
    ROM["Boot ROM (USB-C RPIBOOT 0a5c:2711)"]
    ELF["start4.elf in RAM (DWC2 PHY setup)"]
    IMG["microkernel8.img at 0x80000 (_start arms PM watchdog)"]
    CDC["Ring 3 USB CDC-ACM server (/dev/ttyACM0)"]
    RST["arm64_watchdog_reboot_now() or timeout resets SoC"]
    ROM --> ELF
    ELF --> IMG
    IMG --> CDC
    CDC --> RST
    RST --> ROM
```

The firmware module `start4.elf` configures the DWC2 peripheral PHY from the
copied device tree overlay before it jumps to the kernel image.

## Physical topology

The active Pi 400 workflow uses **Option A (`reboot_mode: watchdog`)** from the
[HIL test document](hil-testing.md):

- **Direct single-cable setup (active default):** One data-capable USB-C cable
  connects a Linux host USB port (5 V, at least 1.5 A) directly to the Pi 400
  USB-C OTG port with no external hub. This setup uses no GPIO jumper cables, no
  debug UART, and no HDMI cable for console output.
- **Optional PPPS hub setup (`reboot_mode: uhubctl`):** Developers who prefer
  host `VBUS` power cycling connect a verified hardware `PPPS` hub between the
  host and the Pi 400. Enable `reboot_mode: uhubctl` and set the hub location
  and port in `boards/rpi400.yaml`. On a dual-tier USB 3.x hub, also set
  `usb3_hub_location` and `usb3_port` so `VBUS` actually drops.

## BCM2711 hardware watchdog reset

The Pi 400 `_start` entry point arms the BCM2711 PM watchdog in its very first
instructions, before MMU setup, privilege-level drop, or peripheral init:

- `PM_BASE = 0xFE100000`
- `PM_RSTC = 0xFE10001C` (`PM_PASSWORD | WRCFG_FULL_RESET`, with `PM_PASSWORD =
  0x5A000000` and `WRCFG_FULL_RESET = 0x00000020`)
- `PM_WDOG = 0xFE100024` (`65,536` ticks per second, 20-bit max `0xFFFFF`,
  approximately `16.0` seconds)

Once the MMU is active, the kernel maps `0xFE100000` as `Device-nGnRnE` memory.
The kernel exposes `arm64_watchdog_kick(seconds)` to extend the active deadline.
It also exposes `arm64_watchdog_reboot_now()` to reset the SoC back into
`RPIBOOT` (`0a5c:2711`) while 5 V power stays connected. If an early boot bug
locks up before `_start` arms the watchdog, unplug and replug the USB-C cable
manually.

## Step 2: One-time configuration

Do steps 1 through 3 through SSH while the Pi 400 operates Raspberry Pi OS from
the flash medium. After step 3, do not use SSH or the flash disk again.

1. **Set the SPI EEPROM boot sequence.** Start `rpi-eeprom-config` on the Pi 400
   and set `BOOT_ORDER=0xf31`. When the flash medium is absent, the Boot ROM
   enters USB-C `RPIBOOT` device mode immediately.
2. **Copy firmware and device tree blobs to the host.** Copy `start4.elf`,
   `fixup4.dat`, `bcm2711-rpi-400.dtb`, and `overlays/dwc2.dtbo` from the boot
   partition to the Linux host. The HIL loop loads these files into RAM so
   `start4.elf` configures the DWC2 peripheral PHY.
3. **Power off and remove the flash medium permanently.** Run `sudo poweroff`
   and remove the flash disk physically. The target then operates bare metal in
   RAM only.
4. **Verify direct USB-C `RPIBOOT` on the host.** Connect the Pi 400 directly to
   the Linux host through a single data-capable USB-C cable with no flash disk
   inserted. Confirm `0a5c:2711` appears in `lsusb`, and confirm `rpiboot`
   pushes `start4.elf` cleanly.
5. **Optional `uhubctl` hub check (only for `reboot_mode: uhubctl`).** Skip this
   step for the default single-cable `watchdog` setup. If you use a verified
   `PPPS` hub, confirm `uhubctl` cuts and restores 5 V `VBUS` on both USB 2.0
   and USB 3.0 companion hubs.

## Step 3: Automatic HIL loop

Each cycle of the host loop (`boards/rpi400.yaml` with `reboot_mode: watchdog`)
does these steps:

1. **Reset / `RPIBOOT` wait:** In `watchdog` mode, the runner waits for the Pi
   400 to enumerate as `0a5c:2711` after the previous
   `arm64_watchdog_reboot_now()` or watchdog timeout reset. In optional
   `uhubctl` mode, the runner cycles hub port 5 V `VBUS`.
2. **Package:** The runner builds `boot.img` with `microkernel8.img`, a
   `config.txt` (`arm_64bit=1`, `boot_ramdisk=1`,
   `dtoverlay=dwc2,dr_mode=peripheral`), and the copied `start4.elf`,
   `fixup4.dat`, and device tree blobs.
3. **Deploy:** `sudo rpiboot -d <boot_dir>` loads the package into target RAM.

The kernel starts at `0x80000`, arms the BCM2711 PM watchdog immediately in
`_start`, and boots the Ring 3 USB server. The server drives the DWC2 controller
in peripheral mode and starts USB enumeration to the host.

### Step-by-step feedback milestones

Four host-side milestones check the BCM2711 DWC2 MMIO code (`0xFE980000`). Each
milestone checks one layer of the console stack without a debug UART or display.

1. **PHY and `USBRST` handshake (`dmesg`):** When the USB server sets
   `DCTL.SftDiscon` to 0, it pulls the `D+` line high. The host kernel output
   then shows `new high-speed USB device`, which confirms `USBRST`, High-Speed
   chirp negotiation, and `ENUMDONE`.
2. **Raw `EP0` control capture (`usbmon`):** The host capture file in
   `/sys/kernel/debug/usb/usbmon/` records `SETUP` packets and `DIEP0` responses
   to find descriptor, stall, or FIFO problems.
3. **Checkpoint breadcrumbs (`lsusb -v`):** The USB server puts boot checkpoints
   and `GINTSTS` or error codes into `bcdDevice` and the ASCII string
   descriptors (`iProduct`, `iSerialNumber`). The host reads these values with
   `lsusb -d <vid>:<pid> -v` before the console operates.
4. **Bidirectional serial console (`/dev/ttyACM0`):** After `SET_CONFIGURATION`
   succeeds, the CDC communication interface (`0x02`) and data interface
   (`0x0A`) activate. The Linux `cdc_acm` host driver then makes `/dev/ttyACM0`
   for live console output and test commands.

### Manual exit gate before autonomous runs (`TSK_0073` to `TSK_0074`)

All four manual checks must pass before enabling unattended agent runs in Step 4
(`TSK_0074`):

1. **RAM-boot and `/dev/ttyACM0` console:** Run `tools/hil` manually over the
   single USB-C cable to upload a minimal test image. Capture its startup banner
   on `/dev/ttyACM0` and observe a clean `/dev/ttyACM0` disconnect when
   `arm64_watchdog_reboot_now()` fires.
2. **Automatic `RPIBOOT` re-entry:** Without touching the USB-C cable, confirm
   that `0a5c:2711` reappears automatically in `lsusb`.
3. **Timeout recovery on deliberate hang:** Upload an image with an infinite
   loop (`while (true) {}`) and no watchdog kick. Confirm the Pi 400 resets
   within the approximate 10-second `_start` watchdog window and re-enumerates
   as `0a5c:2711`.
4. **Back-to-back unassisted cycles:** Run two consecutive CLI `tools/hil`
   invocations and confirm both execute and return the Pi 400 to `0a5c:2711`
   without physical intervention.

## Step 4: Automatic driver development

The agent writes and tests native Pi 400 drivers automatically over the verified
single-cable `/dev/ttyACM0` console and BCM2711 watchdog reset loop. Planned
driver work includes the VideoCore Mailbox HDMI framebuffer, the PCIe root
complex, and the VL805 xHCI host controller. The xHCI controller drives the
built-in keyboard and rear USB-A ports.
