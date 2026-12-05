# Automatic Hardware-in-the-Loop (HIL) Test Document

This document gives the general Hardware-in-the-Loop (HIL) framework for the
initial port of `microkernel` to new boards and SoCs. It operates with the
QEMU-first loop that does a check of each change. The concrete setup for the
Raspberry Pi 400 (BCM2711) is in the [Raspberry Pi 400 document](hil-rpi400.md).
[WDR_0011](../00-overview/wdr/WDR_0011.md) records the workflow decision, and
[ADR_0061](../30-architecture/adr/ADR_0061.md) records the USB architecture.

## Principles

### Isolated host and target roles

- **Linux host (agent environment):** The host operates the target compiler, the
  `tools/hil/` runner, the configured reboot backend (`watchdog` or `uhubctl`),
  and `rpiboot` for USB-C RAM load. It also operates USB check tools (`dmesg`,
  `usbmon`, `lsusb`, and the console device that the Linux `cdc_acm` host driver
  makes). The host keeps only board configuration files and copied firmware
  blobs for the target.
- **Bare-metal target:** After one-time configuration, the target operates no OS
  and no local utilities. The boot media slot stays empty. The boot chain is
  Boot ROM, a RAM-loaded firmware module, and then the `microkernel` image. No
  SSH daemon, no flash disk, and no GPIO jumper cables are in the loop.
- **One-cable physical topology:** One data-capable USB-C cable carries 5 V
  supply and USB 2.0 OTG data between the Linux host and the target. In
  `reboot_mode: watchdog`, the cable connects directly to a host USB port. In
  `reboot_mode: uhubctl`, it routes through a powered `PPPS` USB hub.

### QEMU comes first

QEMU emulates the CPU cores, MMU, interrupt controller, timers, and debug UART
of a board. This emulator gives the fastest loop for the architecture port and
lets you do unit tests for the isolated console protocol logic. QEMU cannot
emulate each peripheral. For example, upstream QEMU emulates the DWC2 controller
only in USB host mode and does not emulate the PCIe VL805 xHCI controller.
Developers must do tests of MMIO driver code for these peripherals on physical
hardware in the HIL steps.

## Supported HIL reboot strategies

The generalized HIL framework supports two pluggable reboot backends. Each board
configuration file selects one strategy with `reboot_mode`.

```mermaid
flowchart TD
    HOST["Linux Host (tools/hil runner)"]
    MODE{"Board YAML reboot_mode"}
    OPT_A["Option A: watchdog (direct USB-C cable)"]
    OPT_B["Option B: uhubctl (powered PPPS USB hub)"]
    WDT["Target _start arms hardware watchdog and resets SoC"]
    VBUS["Host toggles 5 V VBUS via uhubctl (USB 2.0 + 3.0 hubs)"]
    RPI["Target enters Boot ROM / RPIBOOT RAM-load mode"]
    HOST --> MODE
    MODE -->|"reboot_mode: watchdog"| OPT_A
    MODE -->|"reboot_mode: uhubctl"| OPT_B
    OPT_A --> WDT
    OPT_B --> VBUS
    WDT --> RPI
    VBUS --> RPI
```

| Property | Option A (`watchdog`) | Option B (`uhubctl`) |
| --- | --- | --- |
| Cabling | Direct USB-C (5 V / >= 1.5 A) | Host -> PPPS hub -> target |
| Extra hardware | None | Verified hardware PPPS hub |
| Reset mechanism | Target hardware watchdog | Host cuts 5 V `VBUS` |
| Hang recovery | Automatic after `_start` | Automatic even pre-`_start` |
| Pre-`_start` | Manual USB-C cable replug | Automatic cold-boot reset |

### Option A: Target hardware watchdog self-reset (`reboot_mode: watchdog`)

A single data-capable USB-C cable connects a Linux host port (5 V, at least 1.5
A) directly to the target USB-C OTG port with no external hub. Target firmware
arms its hardware watchdog at the very top of `_start` before MMU setup,
privilege-level drop, or peripheral initialization. The kernel exposes
`arm64_watchdog_kick(seconds)` and `arm64_watchdog_reboot_now()` helpers.

When a test completes, hangs, or faults, the watchdog triggers a full SoC reset.
The target drops straight back into Boot ROM RAM-load mode while 5 V supply
stays connected. The host runner waits for the target to re-enumerate in
RAM-load mode without cutting USB VBUS.

**Trade-off:** Option A needs zero extra hardware. If a broken image locks up
before the first instructions of `_start` arm the watchdog, an operator must
unplug and replug the USB-C cable manually.

### Option B: Host USB VBUS power cycling (`reboot_mode: uhubctl`)

A Linux host USB port connects to an externally powered USB hub with verified
hardware Per-Port Power Switching (`PPPS`), which physically cuts 5 V `VBUS`. A
data cable connects the hub port to the target.

Before launching `rpiboot`, the host runner invokes `uhubctl` to cut and restore
5 V `VBUS`. On dual-tier USB 3.x hubs, the runner toggles both the USB 2.0 and
USB 3.0 companion hubs so `VBUS` actually drops.

**Trade-off:** Option B requires an external verified `PPPS` hub. It guarantees
cold-boot recovery even if a corrupt image locks up before `_start` arms the
watchdog.

## BCM2711 hardware watchdog interface

On BCM2711 targets (such as the Raspberry Pi 400), the Power Management (`PM`)
watchdog resets the full SoC while USB-C 5 V supply remains attached:

| Register or constant | Value | Function |
| --- | --- | --- |
| `PM_BASE` | `0xFE100000` | BCM2711 PM MMIO base |
| `PM_RSTC` | `0xFE10001C` | Reset control (`PM_PASSWORD \| WRCFG_FULL_RESET`) |
| `PM_WDOG` | `0xFE100024` | 20-bit counter (`65,536` ticks/s) |
| `PM_PASSWORD` | `0x5A000000` | Upper-byte write key for PM registers |
| `WRCFG_FULL_RESET` | `0x00000020` | Selects full SoC reset on zero |
| Max timeout | `0xFFFFF` | Maximum 20-bit count (~`16.0` s) |

Software writes `PM_PASSWORD | ticks` to `PM_WDOG`. It then writes `PM_PASSWORD
| WRCFG_FULL_RESET` (preserving other reset bits as required) to `PM_RSTC`. Once
the MMU activates, the kernel must map the `0xFE100000` PM window as
`Device-nGnRnE` memory so watchdog kicks never stall in write buffers or caches.
Under QEMU `-M raspi4b` with `-no-reboot`, arming and kicking the PM watchdog
must stay safe during boot tests.

## The four-step workflow

```mermaid
flowchart TD
    P1["Step 1: QEMU boot and protocol unit tests"]
    P2["Step 2: One-time configuration through SSH"]
    P3["Step 3: Automatic HIL loop and initial console"]
    P4["Step 4: Automatic bare-metal driver development"]
    P1 --> P2
    P2 --> P3
    P3 --> P4
```

### Step 1: QEMU boot and protocol unit tests

- The `ConsoleBackend` interface makes the console backend a compile-time
  selection for each build.
- QEMU builds and does tests of the core architecture port with the emulated
  debug UART. These tests include initial boot, hardware watchdog arming, MMU
  setup, the interrupt controller, timers, the scheduler, and IPC.
- The platform-agnostic USB 2.0 and CDC-ACM protocol engine and the DWC2 PIO
  core logic operate independently from hardware MMIO. Host and QEMU unit tests
  do a check of enumeration state changes.
- When developers add USB drivers, the two active architectures receive them.
  Because `x86-64` has no USB driver at this time, the shared protocol layer
  operates for `x86-64` and `arm64` from the start.

### Step 2: One-time configuration

An operator does the configuration steps through SSH while the target operates
its stock OS from flash. The operator sets the boot ROM sequence, copies
firmware and device tree blobs to the host, powers off, and removes the flash
medium permanently. The operator then verifies direct USB-C `RPIBOOT` detection
on the host (or optional `uhubctl` hub control when using `reboot_mode:
uhubctl`). SSH and the flash disk do not operate again. The exact steps for the
Pi 400 are in the [Raspberry Pi 400 document](hil-rpi400.md).

### Step 3: Automatic HIL loop and initial console

The host runner closes the loop without human interaction:

1. The reboot backend ensures the target is in RAM-load mode. In `watchdog`
   mode, the host waits for target self-reset into `RPIBOOT`. In `uhubctl` mode,
   the host cycles hub port 5 V `VBUS`.
2. The host runner packages the kernel image with the copied firmware and device
   tree blobs. It includes a boot configuration that selects RAM boot and
   peripheral USB mode.
3. The image deployer loads the package into target RAM.
4. The host runner monitors the target through the four feedback milestones that
   follow.

These milestones do a check of the initial USB console layer by layer without a
debug UART or display:

1. **PHY and `USBRST` handshake (`dmesg`):** When the USB server sets the
   disconnect bit to 0, it pulls the USB data line high. The host kernel output
   then shows a new high-speed USB device, which shows that `USBRST` and chirp
   negotiation succeeded.
2. **Raw `EP0` control capture (`usbmon`):** The host USB monitor records
   accurate `SETUP` packets and device responses to find descriptor or FIFO
   problems.
3. **Checkpoint breadcrumbs (`lsusb -v`):** The USB server puts initial boot
   checkpoints and error codes into the device `bcdDevice` field and ASCII
   string descriptors. The host reads them without a target console.
4. **Bidirectional serial console (`/dev/ttyACM0`):** After configuration
   selection succeeds with the CDC communication and data interfaces, the host
   driver makes the console device for live kernel output and test commands.

### Step 4: Automatic driver development

With live console output and verified automated reset recovery, the agent writes
and does tests of native board drivers on bare metal automatically. The driver
work includes the display framebuffer, the PCIe root complex, and the xHCI host
controller. The xHCI controller controls the built-in keyboard and USB-A ports.

## Host HIL runner (`tools/hil/`)

The runner is board-agnostic. One configuration file for each board gives the
board parameters, and pluggable backends do the hardware operations:

- **Reboot backends:** The runner provides both `watchdog` (target hardware
  watchdog self-reset and `RPIBOOT` re-entry polling) and `uhubctl` (host 5 V
  `VBUS` cycling across USB 2.0 and USB 3.0 companion hubs). The `power` section
  selects the backend with `reboot_mode`. The `watchdog` backend polls `lsusb`
  until the target `RPIBOOT` device re-appears. The board config sets the device
  ID with `rpiboot_device` and the wait with `reentry_wait_seconds`. The
  `uhubctl` backend switches both hub tiers when the config sets
  `usb3_hub_location` and `usb3_port`.
- **Deployer backend:** This backend loads the boot package into target RAM with
  `rpiboot` for Broadcom boards.
- **Telemetry collectors:** These collectors record host messages, USB bus
  captures, USB descriptor dumps, and the console device stream.

The runner entry point is `tools/hil/hil.py`. The configuration loader is
`tools/hil/config.py`, the backends are `tools/hil/backends.py`, and the
milestone loop is `tools/hil/runner.py`. The board configuration for the
Raspberry Pi 400 is `boards/rpi400.yaml` (active `reboot_mode: watchdog`, with
`uhubctl` parameters documented as an alternative). CTest `hil.runner`
(`tests/hil/test_hil.py`) checks both reboot backends with fake backends on the
host ({need}`VER_BOOT_0007`).

A future board adds a configuration file and console code without runner
changes. Each HIL milestone must give an automatic `PASS` or error signal to
keep the loop automatic.

## Ring 3 USB console architecture

Per [ADR_0061](../30-architecture/adr/ADR_0061.md), the USB stack operates in
Ring 3 (`servers/usbserv/`) with no USB code in Ring 0. This stack divides into
three isolated layers:

1. **USB 2.0 and CDC-ACM protocol engine (platform-agnostic):** This layer has
   device, configuration, and string descriptors, the `EP0` `SETUP` state
   machine (`GET_DESCRIPTOR`, `SET_ADDRESS`, `SET_CONFIGURATION`,
   `SET_LINE_CODING`), and TX and RX ring buffers. You can do unit tests of this
   layer on the host and in QEMU.
2. **Synopsys DWC2 core register driver in device PIO mode (shared across DWC2
   SoCs):** This layer does core controller initialization, FIFO partition
   setup, interrupt dispatch, and PIO packet push and read. It prevents DMA
   cache-coherency complexity and ports across Pi boards, Rockchip, Allwinner,
   and STM32 parts.
3. **Board and SoC adapter (small board module):** This layer maps the
   controller MMIO window through `CAP_SYS_INTR` `VMMapMMIO` and returns the
   board GIC interrupt identifier.
