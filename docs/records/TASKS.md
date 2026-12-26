# Tasks

## Purpose

This file records active, temporary tasks (`task`) for `microkernel`.

## Structure

This file shows tasks in priority sequence (highest priority first). Each task
connects to the normative model through `:traces:`.

## Format Rules

- Normative specifications and records must not connect to `TSK_` items.
- Move completed or canceled tasks with no text changes into
  [HISTORY.md](HISTORY.md) with status `done` or `cancelled`.
- Put optional detailed implementation plans in `docs/records/tasks/<TSK_ID>.md`
  with YAML frontmatter (`id`, `status`, `created`, `updated` in `YYYY-MM-DD`)
  and no duplicate `{task}` directives. Update `status` and `updated` whenever a
  task changes status or moves to [HISTORY.md](HISTORY.md).

```{needtable} All tasks
:types: task
:filter: docname == 'records/TASKS'
:columns: id; title; status; traces as "Traces to"; traces_back as "Traced by"
```

## Phase 0 — Engineering and verification foundation

### TSK_0283 — Unify QEMU test harness and register x86-64 boot suite in CTest

```{task} Unify QEMU test harness and register x86-64 boot suite in CTest
:id: TSK_0283
:status: open
:traces: ADR_0066, WDR_0008, RDM_0016

Merge the arm64 boot test into one parameterized QEMU runner. Use one shared
expectation manifest. Fix crash diagnostics and enable fail-on-fail by default.
Isolate block images and register `boot.x86_64` in CTest ({need}`ADR_0066`,
{need}`RDM_0016`).
```

### TSK_0284 — Fix coverage instrumentation and expand dynamic Ring 3 coverage

```{task} Fix coverage instrumentation and expand dynamic Ring 3 coverage
:id: TSK_0284
:status: open
:traces: ADR_0025, WDR_0008, RDM_0016

Fix `cov.c` locking and chunked UART output. Move libc coverage flags to target
options. Extend coverage discovery to dynamic Ring 3 binaries or add a
static-coverage toggle ({need}`ADR_0025`, {need}`RDM_0016`).
```

### TSK_0285 — Tighten CMake glue, SDK packaging, and architecture linker flags

```{task} Tighten CMake glue, SDK packaging, and architecture linker flags
:id: TSK_0285
:status: open
:traces: ADR_0067, ADR_0024, WDR_0005, RDM_0016

Make SDK packaging build docs first. Centralize architecture and linker flags
and remove duplicate link rules. Use `find_program` for `zic` and fix the arm64
fallback. Reconcile `docs_auto_install` ({need}`ADR_0067`).
```

### TSK_0286 — Expand static analysis and formatting to all architectures

```{task} Expand static analysis and formatting to all architectures
:id: TSK_0286
:status: open
:traces: ADR_0067, CNV_0003, WDR_0008, RDM_0016

Expand arm64 `clang-tidy` and formatter coverage to architecture and port files.
Update `HeaderFilterRegex` and ignore `mon.sock` ({need}`ADR_0067`,
{need}`CNV_0003`).
```

### TSK_0287 — Refresh skills, document external skills, and compose AIR hooks

```{task} Refresh skills, document external skills, and compose AIR hooks
:id: TSK_0287
:status: open
:traces: WDR_0002, WDR_0003, WDR_0008, WDR_0013, WDR_0014, RDM_0016

Refresh the clang-tidy and clang-format skills and standardize skill metadata.
Document external skill dependencies in `README.md`. Compose AIR approval hooks
and script cleanup ({need}`WDR_0008`, {need}`WDR_0014`).
```

## Phase 1 — Foundational hardening and trust boundary

### TSK_0288 — Close Ring 0 authorization gaps and tighten the allowlist

```{task} Close Ring 0 authorization gaps and tighten the allowlist
:id: TSK_0288
:status: open
:traces: BDR_0002, CNV_0007, ADR_0002, ADR_0008, ADR_0017, WDR_0010, RDM_0015

Close the six Ring 0 authorization and validation flaws and add negative tests.
Govern `FD_OP_*` and `CRED_OP_*` in the allowlist. Remove `SYS_IPC_CLONE_CONNS`
and record bounded exceptions ({need}`CNV_0007`, {need}`RDM_0015`).
```

### TSK_0289 — Harden low-level memory, IRQ, and SMP concurrency

```{task} Harden low-level memory, IRQ, and SMP concurrency
:id: TSK_0289
:status: open
:traces: BDR_0002, ADR_0007, ADR_0027, ADR_0031, SWR_MEM_0004, SWR_PROC_0009,
  RDM_0015

Fix the arm64 futex flag bug and verified SMP races. Unmask arm64 syscall IRQs
for real-time responsiveness. Harden boot page tables and add regression checks
({need}`ADR_0027`, {need}`RDM_0015`).
```

### TSK_0290 — Add hardware entropy and a ChaCha20 CSPRNG

```{task} Add hardware entropy and a ChaCha20 CSPRNG
:id: TSK_0290
:status: open
:traces: BDR_0002, ADR_0014, SYS_MEM_0001, RDM_0010, RDM_0015

Harvest BCM2711 RNG200 entropy and IRQ jitter. Replace the Ring 0 `xoshiro256**`
mixer with ChaCha20. Add deterministic test hooks and a boot health check
({need}`ADR_0014`, {need}`RDM_0015`).
```

### TSK_0291 — Contain Ring 3 faults and harden user stacks

```{task} Contain Ring 3 faults and harden user stacks
:id: TSK_0291
:status: open
:traces: BDR_0002, ADR_0002, ADR_0007, SYS_PROC_0001, SWR_PROC_0007, RDM_0013,
  RDM_0015

Signal or terminate only the faulting Ring 3 process. Add stack guard pages and
bounded main-stack growth. Reap arm64 test processes and add survival and
shell-parser tests ({need}`SYS_PROC_0001`, {need}`RDM_0015`).
```

### TSK_0292 — Make kernel allocation fallible and fix teardown and priority

```{task} Make kernel allocation fallible and fix teardown and priority
:id: TSK_0292
:status: open
:traces: BDR_0002, ADR_0002, SYS_IPC_0001, SWR_IPC_0006, SWR_PROC_0009, RDM_0015

Make user-facing allocations fallible and fix channel teardown. Bound queued
pulses and pin `boot.tar` frames. Recompute effective priority across in-flight
IPC messages ({need}`SYS_IPC_0001`, {need}`RDM_0015`).
```

### TSK_0293 — Add IPC credentials, Ring 3 DAC, and file-backed accounts

```{task} Add IPC credentials, Ring 3 DAC, and file-backed accounts
:id: TSK_0293
:status: open
:traces: 

Stamp kernel-verified sender credentials in IPC and bind handles to owners.
Enforce POSIX DAC in `vfsserv` and gate privileged operations. Read `/mnt/etc`
and `/etc` with compiled-in fallbacks ({need}`SYS_IPC_0001`, {need}`RDM_0015`).
```

### TSK_0294 — Move boot and test orchestration to a Ring 3 init process

```{task} Move boot and test orchestration to a Ring 3 init process
:id: TSK_0294
:status: open
:traces: BDR_0002, CNV_0007, ADR_0002, ADR_0066, SYS_BOOT_0001, RDM_0015

Shrink kernel spawn logic to `sysproc` and one init process. Let Ring 3 init own
server, driver, shell, and test startup. Update boot archives and tests
({need}`ADR_0066`, {need}`RDM_0015`).
```

### TSK_0295 — Add authenticated registry, server supervision, and reconnect

```{task} Add authenticated registry, server supervision, and reconnect
:id: TSK_0295
:status: open
:traces: BDR_0002, ADR_0002, SYS_IPC_0001, SYS_PROC_0001, RDM_0015

Require privilege for `/dev/*` attach. Support replace and unregister on server
exit. Monitor and restart servers in `sysproc`. Invalidate libc cached
connections on `ESRCH` ({need}`SYS_IPC_0001`, {need}`RDM_0015`).
```

### TSK_0296 — Harden SSH defaults, Ring 3 mitigations, and port shims

```{task} Harden SSH defaults, Ring 3 mitigations, and port shims
:id: TSK_0296
:status: open
:traces: 

Gate `sshd-setup` behind explicit opt-in. Seed TCP ISS from `getentropy` and
enable stack protector and ASLR. Remove shadowed `fsync` and `wcwidth` shims and
tighten OpenSSL build glue ({need}`ADR_0054`, {need}`RDM_0015`).
```

### TSK_0297 — Make ext2 mounting safe and persist filesystem metadata

```{task} Make ext2 mounting safe and persist filesystem metadata
:id: TSK_0297
:status: open
:traces: BDR_0003, ADR_0002, SYS_IPC_0001, SWR_IPC_0007, RDM_0010, RDM_0013,
  RDM_0015

Refuse automatic formatting of non-zero disks without explicit `mkfs`. Persist
hard links, symlinks, and FIFOs. Add double-indirect and multi-group support
({need}`RDM_0013`, {need}`RDM_0015`).
```

### TSK_0298 — Harden executable loading and dynamic linking

```{task} Harden executable loading and dynamic linking
:id: TSK_0298
:status: open
:traces: CNV_0007, ADR_0057, ADR_0059, ADR_0067, SYS_PROC_0001, SYS_LIBC_0001,

Load ELF images from Ring 3 VFS into read-only buffers. Handle shebangs in libc.
Add loader hash lookup, futex locking, error unmapping, `AT_SECURE`, and slot
reclamation ({need}`ADR_0057`, {need}`RDM_0015`).
```

### TSK_0299 — Adopt semantic POSIX conformance tiers and fail-closed stubs

```{task} Adopt semantic POSIX conformance tiers and fail-closed stubs
:id: TSK_0299
:status: open
:traces: BDR_0003, BDR_0004, WDR_0002, SYS_LIBC_0001, RDM_0012, RDM_0015

Keep the POSIX header, symbol, and call-graph gates. Add deterministic semantic
conformance tiers. Implement security-critical semantics and fail closed on
isolation stubs. Extend call-graph auditing to `libc.so` ({need}`BDR_0003`,
{need}`RDM_0012`).
```

### TSK_0300 — Add event-driven multi-server I/O multiplexing and FIFO readiness

```{task} Add event-driven multi-server I/O multiplexing and FIFO readiness
:id: TSK_0300
:status: open
:traces: CNV_0007, ADR_0002, ADR_0018, SYS_IPC_0001, SYS_LIBC_0001, RDM_0013,
  RDM_0015

Give libc a notification channel and add notify and arm RPC operations. Include
FIFO readiness. Block once on `ReceiveMsg` instead of polling
({need}`SYS_IPC_0001`, {need}`RDM_0013`).
```

### TSK_0301 — Add bounded dynamic growth to Ring 3 server tables

```{task} Add bounded dynamic growth to Ring 3 server tables
:id: TSK_0301
:status: open
:traces: CNV_0007, BDR_0002, SYS_IPC_0001, RDM_0013, RDM_0015

Keep fixed kernel tables. Let `sysproc`, `pipeserv`, and `vfsserv` tables grow
to documented limits. Return explicit exhaustion errors and add tests
({need}`RDM_0013`, {need}`RDM_0015`).
```

## Phase 2 — Documentation truth reconciliation

### TSK_0302 — Reconcile documentation truth and superseded decision records

```{task} Reconcile documentation truth and superseded decision records
:id: TSK_0302
:status: open
:traces: ADR_0001, WDR_0015, CNV_0002, CNV_0005, SYS_DOCS_0001, RDM_0016

Update overview, product, manual, notices, and header comments to match code.
Mark superseded ADR and WDR clauses. Extend manual documentation checks
({need}`WDR_0015`, {need}`RDM_0016`).
```

## Phase 3 — Pi 400 HIL readiness and physical bring-up

### TSK_0303 — Reconcile Pi 400 HIL configuration and documentation

```{task} Reconcile Pi 400 HIL configuration and documentation
:id: TSK_0303
:status: open
:traces: ADR_0024, ADR_0061, WDR_0011, RDM_0010, RDM_0016

Align `boards/rpi400.yaml` with `hil-rpi400.md` and verify the watchdog tick.
Audit DMA cache maintenance and record a DWC2 role-selection ADR. Define
baseline telemetry before PCIe and xHCI work ({need}`WDR_0011`,
{need}`RDM_0010`).
```

### TSK_0072 — Do one-time Pi 400 setup through SSH

```{task} Do one-time Pi 400 setup through SSH
:id: TSK_0072
:status: open
:traces: WDR_0011, RDM_0010

While the flash medium is active, boot Raspberry Pi OS with SSH and configure
`BOOT_ORDER=0xf31` in the SPI EEPROM with `rpi-eeprom-config`. Copy
`start4.elf`, `fixup4.dat`, `bcm2711-rpi-400.dtb`, and `overlays/dwc2.dtbo` to
the host. Power off and remove the flash medium permanently. Connect the Pi 400
directly to the host via one USB-C cable with no flash disk inserted. Confirm
`0a5c:2711` appears in `lsusb` and `rpiboot` pushes `start4.elf` cleanly.
`uhubctl` hub verification is optional and required only when using
`reboot_mode: uhubctl` with a verified `PPPS` hub ({need}`WDR_0011`).
```

### TSK_0073 — Pi 400 bring-up, DWC2 EP0 checks, and exit gate

```{task} Pi 400 bring-up, DWC2 EP0 verification, and exit gate before TSK_0074
:id: TSK_0073
:status: open
:traces: ADR_0061, WDR_0011, RDM_0010

Verify DWC2 peripheral `EP0` enumeration on the physical Pi 400 through
`tools/hil/` (`dmesg` PHY handshake, `usbmon` `SETUP` capture, `lsusb -v`
`bcdDevice` and string breadcrumbs). Pass all four manual exit-gate checks
before unattended `TSK_0074` runs. Gate 1 uploads a minimal test image over one
USB-C cable, captures its banner on `/dev/ttyACM0`, and observes clean
disconnect on `arm64_watchdog_reboot_now()`. Gate 2 confirms `0a5c:2711`
reappears automatically in `lsusb` without touching the USB-C cable. Gate 3
uploads a deliberate hang image with no watchdog kick and confirms reset to
`0a5c:2711` within the approximate 10-second `_start` window. Gate 4 executes
two consecutive CLI `tools/hil` runs back to back and returns the Pi 400 to
`0a5c:2711` without physical intervention ({need}`ADR_0061`, {need}`WDR_0011`).
```

## Phase 4 — Arm64 platform and hardware expansion

### TSK_0304 — Add DTB-driven arm64 board discovery and boot information

```{task} Add DTB-driven arm64 board discovery and boot information
:id: TSK_0304
:status: open
:traces: ADR_0024, ADR_0061, ADR_0062, SYS_BOOT_0001, RDM_0008, RDM_0010,
  RDM_0015

Keep BCM2711 primary. Parse PL011, GIC, timer, and device bases from DTB
compatible nodes. Pass board information to Ring 3 servers ({need}`ADR_0024`,
{need}`RDM_0008`).
```

### TSK_0074 — Add arm64 Ring 3 VideoCore Mailbox and HDMI /dev/fb0

```{task} Add arm64 Ring 3 VideoCore Mailbox and HDMI /dev/fb0
:id: TSK_0074
:status: open
:traces: ADR_0061, WDR_0011, ADR_0024, SYS_IPC_0001, RDM_0010, RDM_0008

Add a Ring 3 VideoCore Mailbox and HDMI framebuffer server in
`servers/fbserv/arch/arm64/` (`/dev/fb0`, `0xFE00B880`, property channel 8) over
`SYS_VM_MAP_MMIO` and `SYS_DMA_ALLOC`. Allocate a linear framebuffer through
`RPI_MBOX` property tags, map it for Ring 3 clients, and verify pixel-write
output. Check Mailbox alignment, bus-address conversion, and cache cleaning
against `RPI_MBOX`, `BCM2711_PERIPH`, and `ARM_ARM`. Add a QEMU `-M raspi4b`
framebuffer test and verify live HDMI output on the Pi 400 over `tools/hil/`
({need}`ADR_0061`, {need}`WDR_0011`, {need}`ADR_0024`, {need}`SYS_IPC_0001`).
```

### TSK_0264 — Add arm64 Ring 3 BCM2711 PCIe Root Complex and VL805 enum

```{task} Add arm64 Ring 3 BCM2711 PCIe Root Complex and VL805 enumeration
:id: TSK_0264
:status: open
:traces: ADR_0024, ADR_0061, WDR_0011, SYS_IPC_0001, RDM_0010, RDM_0008

Add a Ring 3 BCM2711 PCIe Gen2 Root Complex driver (`0xFD500000`, GIC SPI 148)
in `servers/usbhost/arch/arm64/` over `SYS_VM_MAP_MMIO`, `SYS_DMA_ALLOC`, and
`CAP_SYS_INTR`. Program link bring-up, outbound configuration and MMIO windows,
and inbound DMA translation windows. Enumerate bus 1 to detect the VIA VL805
(`1106:3483`), program its BAR0, and notify VideoCore firmware with `RPI_MBOX`
tag `0x00030058`. Verify register offsets and interrupts against
`BCM2711_PERIPH` and `RPI_MBOX`. Add mock host tests and verify bus 1
enumeration on the Pi 400 over `tools/hil/` ({need}`ADR_0024`, {need}`ADR_0061`,
{need}`WDR_0011`, {need}`SYS_IPC_0001`).
```

### TSK_0265 — Add arm64 Ring 3 VL805 xHCI USB 3.0 host controller

```{task} Add arm64 Ring 3 VL805 xHCI USB 3.0 host controller (servers/usbhost/)
:id: TSK_0265
:status: open
:traces: ADR_0024, ADR_0061, WDR_0011, SYS_IPC_0001, RDM_0010, RDM_0008

Add a Ring 3 xHCI host controller server (`servers/usbhost/`) on top of the
VL805 BAR0 and `TSK_0264` PCIe setup. Implement controller halt and `HCRST`,
64-byte-aligned `DCBAA`, Command Ring, Event Ring, `ERST`, scratchpad buffers,
and doorbell interrupts. Support root-hub port reset, `Enable Slot`, `Address
Device`, and `EP0` control transfers to read device descriptors. Verify xHCI
structures and USB Chapter 9 sequencing against `XHCI12` and `USB20`. Add mock
register unit tests and verify live USB device enumeration on the Pi 400 over
`tools/hil/` ({need}`ADR_0024`, {need}`ADR_0061`, {need}`WDR_0011`,
{need}`SYS_IPC_0001`).
```

### TSK_0266 — Add Ring 3 USB HID keyboard driver and local HDMI sh console

```{task} Add Ring 3 USB HID keyboard driver and local HDMI sh console
:id: TSK_0266
:status: open
:traces: ADR_0024, ADR_0061, WDR_0011, SYS_IPC_0001, RDM_0010, RDM_0008

Add a Ring 3 USB HID keyboard driver on `servers/usbhost/` for interrupt-IN
reports from the Pi 400 keyboard. Decode HID usage codes and modifier keys into
UTF-8 and ANSI key sequences and deliver them to `/dev/tty`. Render `/dev/tty`
output onto `/dev/fb0` with a bitmap console font so the Pi 400 boots standalone
into interactive `sh`. Add host tests for HID keymap decoding and verify local
keyboard and HDMI console on Pi 400 ({need}`ADR_0024`, {need}`ADR_0061`,
{need}`WDR_0011`, {need}`SYS_IPC_0001`).
```

### TSK_0267 — Add arm64 Ring 3 BCM54213PE GENET Gigabit Ethernet backend

```{task} Add arm64 Ring 3 BCM54213PE GENET Gigabit Ethernet backend
:id: TSK_0267
:status: open
:traces: ADR_0024, WDR_0011, SYS_IPC_0001, SYS_LIBC_0001, RDM_0010, RDM_0008

Add a Ring 3 BCM54213PE GENET Gigabit Ethernet backend (`0xFD580000`, GIC SPI
157) in `servers/netserv/arch/arm64/` over `SYS_VM_MAP_MMIO`, `SYS_DMA_ALLOC`,
and `CAP_SYS_INTR`. Implement MDIO PHY link detection, MAC address setup, and
TX/RX DMA descriptor rings connected to `servers/netserv/`. Verify register
offsets, DMA cache maintenance, and SPI routing against `BCM2711_PERIPH`,
`GIC400_TRM`, and `ARM_ARM`. Add mock host tests and verify Ethernet packet
exchange on the Pi 400 over `tools/hil/` ({need}`ADR_0024`, {need}`WDR_0011`,
{need}`SYS_IPC_0001`, {need}`SYS_LIBC_0001`).
```

## Phase 5 — POSIX.1-2024 utility compatibility

### TSK_0083 — Add `ar` and do tests (POSIX.1-2024)

```{task} Add ar and do tests (POSIX.1-2024)
:id: TSK_0083
:status: open
:traces: BDR_0003, WDR_0012, WDR_0016, SYS_LIBC_0001, RDM_0012

Add the `ar` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/ar.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the SD option
group, put it behind the feature macro.

Cross-compile GNU `binutils` as a Group A CMake port (`cmake/binutils.cmake`,
{need}`WDR_0012`, {need}`WDR_0016`) to provide `ar` instead of writing a custom
native implementation in `bin/`.

Update `docs/manual/utilities/ar.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0085 — Add `at` and do tests (POSIX.1-2024)

```{task} Add at and do tests (POSIX.1-2024)
:id: TSK_0085
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `at` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/at.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/at.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0086 — Add `awk` and do tests (POSIX.1-2024)

```{task} Add awk and do tests (POSIX.1-2024)
:id: TSK_0086
:status: open
:traces: BDR_0003, WDR_0012, WDR_0016, SYS_LIBC_0001, RDM_0012

Add the `awk` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/awk.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Cross-compile `mawk` as a Group A CMake port (`cmake/mawk.cmake`,
{need}`WDR_0012`, {need}`WDR_0016`) and remove the custom native `bin/awk/`
implementation.

Update `docs/manual/utilities/awk.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0088 — Add `batch` and do tests (POSIX.1-2024)

```{task} Add batch and do tests (POSIX.1-2024)
:id: TSK_0088
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `batch` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/batch.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/batch.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0089 — Add `bc` and do tests (POSIX.1-2024)

```{task} Add bc and do tests (POSIX.1-2024)
:id: TSK_0089
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `bc` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/bc.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/bc.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0090 — Add `bg` and do tests (POSIX.1-2024)

```{task} Add bg and do tests (POSIX.1-2024)
:id: TSK_0090
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `bg` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/bg.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UP option
group, put it behind the feature macro.

Update `docs/manual/utilities/builtins/bg.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0092 — Add `cal` and do tests (POSIX.1-2024)

```{task} Add cal and do tests (POSIX.1-2024)
:id: TSK_0092
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `cal` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cal.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/cal.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0094 — Add `cd` and do tests (POSIX.1-2024)

```{task} Add cd and do tests (POSIX.1-2024)
:id: TSK_0094
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `cd` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cd.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/builtins/cd.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0096 — Add `chgrp` and do tests (POSIX.1-2024)

```{task} Add chgrp and do tests (POSIX.1-2024)
:id: TSK_0096
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `chgrp` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/chgrp.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/chgrp.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0097 — Add `chmod` and do tests (POSIX.1-2024)

```{task} Add chmod and do tests (POSIX.1-2024)
:id: TSK_0097
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `chmod` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/chmod.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/chmod.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0098 — Add `chown` and do tests (POSIX.1-2024)

```{task} Add chown and do tests (POSIX.1-2024)
:id: TSK_0098
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `chown` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/chown.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/chown.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0102 — Add `command` and do tests (POSIX.1-2024)

```{task} Add command and do tests (POSIX.1-2024)
:id: TSK_0102
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `command` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/command.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/builtins/command.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0103 — Add `compress` and do tests (POSIX.1-2024)

```{task} Add compress and do tests (POSIX.1-2024)
:id: TSK_0103
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `compress` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/compress.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/compress.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0104 — Add `cp` and do tests (POSIX.1-2024)

```{task} Add cp and do tests (POSIX.1-2024)
:id: TSK_0104
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `cp` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cp.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/cp.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0105 — Add `crontab` and do tests (POSIX.1-2024)

```{task} Add crontab and do tests (POSIX.1-2024)
:id: TSK_0105
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `crontab` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/crontab.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/crontab.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0106 — Add `csplit` and do tests (POSIX.1-2024)

```{task} Add csplit and do tests (POSIX.1-2024)
:id: TSK_0106
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `csplit` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/csplit.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/csplit.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0107 — Add `ctags` and do tests (POSIX.1-2024)

```{task} Add ctags and do tests (POSIX.1-2024)
:id: TSK_0107
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `ctags` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/ctags.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/ctags.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0110 — Add `date` and do tests (POSIX.1-2024)

```{task} Add date and do tests (POSIX.1-2024)
:id: TSK_0110
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `date` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/date.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/date.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0111 — Add `dd` and do tests (POSIX.1-2024)

```{task} Add dd and do tests (POSIX.1-2024)
:id: TSK_0111
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `dd` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/dd.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/dd.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0113 — Add `df` and do tests (POSIX.1-2024)

```{task} Add df and do tests (POSIX.1-2024)
:id: TSK_0113
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `df` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/df.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/df.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0114 — Add `diff` and do tests (POSIX.1-2024)

```{task} Add diff and do tests (POSIX.1-2024)
:id: TSK_0114
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `diff` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/diff.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/diff.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0116 — Add `du` and do tests (POSIX.1-2024)

```{task} Add du and do tests (POSIX.1-2024)
:id: TSK_0116
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `du` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/du.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/du.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0117 — Add `echo` and do tests (POSIX.1-2024)

```{task} Add echo and do tests (POSIX.1-2024)
:id: TSK_0117
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `echo` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/echo.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/echo.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0118 — Add `ed` and do tests (POSIX.1-2024)

```{task} Add ed and do tests (POSIX.1-2024)
:id: TSK_0118
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `ed` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/ed.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/ed.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0120 — Add `ex` and do tests (POSIX.1-2024)

```{task} Add ex and do tests (POSIX.1-2024)
:id: TSK_0120
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `ex` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/ex.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UP option
group, put it behind the feature macro.

Update `docs/manual/utilities/ex.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0122 — Add `expr` and do tests (POSIX.1-2024)

```{task} Add expr and do tests (POSIX.1-2024)
:id: TSK_0122
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `expr` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/expr.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/expr.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0124 — Add `fc` and do tests (POSIX.1-2024)

```{task} Add fc and do tests (POSIX.1-2024)
:id: TSK_0124
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `fc` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/fc.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UP option
group, put it behind the feature macro.

Update `docs/manual/utilities/builtins/fc.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0125 — Add `fg` and do tests (POSIX.1-2024)

```{task} Add fg and do tests (POSIX.1-2024)
:id: TSK_0125
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `fg` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/fg.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UP option
group, put it behind the feature macro.

Update `docs/manual/utilities/builtins/fg.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0126 — Add `file` and do tests (POSIX.1-2024)

```{task} Add file and do tests (POSIX.1-2024)
:id: TSK_0126
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `file` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/file.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/file.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0127 — Add `find` and do tests (POSIX.1-2024)

```{task} Add find and do tests (POSIX.1-2024)
:id: TSK_0127
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `find` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/find.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/find.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0128 — Add `fold` and do tests (POSIX.1-2024)

```{task} Add fold and do tests (POSIX.1-2024)
:id: TSK_0128
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `fold` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/fold.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/fold.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0129 — Add `fuser` and do tests (POSIX.1-2024)

```{task} Add fuser and do tests (POSIX.1-2024)
:id: TSK_0129
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `fuser` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/fuser.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/fuser.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0130 — Add `gencat` and do tests (POSIX.1-2024)

```{task} Add gencat and do tests (POSIX.1-2024)
:id: TSK_0130
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `gencat` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/gencat.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/gencat.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0132 — Add `getconf` and do tests (POSIX.1-2024)

```{task} Add getconf and do tests (POSIX.1-2024)
:id: TSK_0132
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `getconf` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/getconf.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/getconf.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0133 — Add `getopts` and do tests (POSIX.1-2024)

```{task} Add getopts and do tests (POSIX.1-2024)
:id: TSK_0133
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `getopts` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/getopts.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/builtins/getopts.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0134 — Add `gettext` and do tests (POSIX.1-2024)

```{task} Add gettext and do tests (POSIX.1-2024)
:id: TSK_0134
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `gettext` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/gettext.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/gettext.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0135 — Add `grep` and do tests (POSIX.1-2024)

```{task} Add grep and do tests (POSIX.1-2024)
:id: TSK_0135
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `grep` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/grep.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/grep.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0136 — Add `hash` and do tests (POSIX.1-2024)

```{task} Add hash and do tests (POSIX.1-2024)
:id: TSK_0136
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `hash` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/hash.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/builtins/hash.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0138 — Add `iconv` and do tests (POSIX.1-2024)

```{task} Add iconv and do tests (POSIX.1-2024)
:id: TSK_0138
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `iconv` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/iconv.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/iconv.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0139 — Add `id` and do tests (POSIX.1-2024)

```{task} Add id and do tests (POSIX.1-2024)
:id: TSK_0139
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `id` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/id.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/id.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0140 — Add `ipcrm` and do tests (POSIX.1-2024)

```{task} Add ipcrm and do tests (POSIX.1-2024)
:id: TSK_0140
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `ipcrm` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/ipcrm.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/ipcrm.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0141 — Add `ipcs` and do tests (POSIX.1-2024)

```{task} Add ipcs and do tests (POSIX.1-2024)
:id: TSK_0141
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `ipcs` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/ipcs.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/ipcs.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0142 — Add `jobs` and do tests (POSIX.1-2024)

```{task} Add jobs and do tests (POSIX.1-2024)
:id: TSK_0142
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `jobs` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/jobs.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UP option
group, put it behind the feature macro.

Update `docs/manual/utilities/builtins/jobs.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0143 — Add `join` and do tests (POSIX.1-2024)

```{task} Add join and do tests (POSIX.1-2024)
:id: TSK_0143
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `join` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/join.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/join.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0144 — Add `kill` and do tests (POSIX.1-2024)

```{task} Add kill and do tests (POSIX.1-2024)
:id: TSK_0144
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `kill` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/kill.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/kill.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0146 — Add `link` and do tests (POSIX.1-2024)

```{task} Add link and do tests (POSIX.1-2024)
:id: TSK_0146
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `link` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/link.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/link.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0147 — Add `ln` and do tests (POSIX.1-2024)

```{task} Add ln and do tests (POSIX.1-2024)
:id: TSK_0147
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `ln` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/ln.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/ln.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0148 — Add `locale` and do tests (POSIX.1-2024)

```{task} Add locale and do tests (POSIX.1-2024)
:id: TSK_0148
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `locale` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/locale.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/locale.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0149 — Add `localedef` and do tests (POSIX.1-2024)

```{task} Add localedef and do tests (POSIX.1-2024)
:id: TSK_0149
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `localedef` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/localedef.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/localedef.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0150 — Add `logger` and do tests (POSIX.1-2024)

```{task} Add logger and do tests (POSIX.1-2024)
:id: TSK_0150
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `logger` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/logger.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/logger.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0152 — Add `lp` and do tests (POSIX.1-2024)

```{task} Add lp and do tests (POSIX.1-2024)
:id: TSK_0152
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `lp` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/lp.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/lp.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0153 — Add `ls` and do tests (POSIX.1-2024)

```{task} Add ls and do tests (POSIX.1-2024)
:id: TSK_0153
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `ls` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/ls.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/ls.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0154 — Add `m4` and do tests (POSIX.1-2024)

```{task} Add m4 and do tests (POSIX.1-2024)
:id: TSK_0154
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `m4` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/m4.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/m4.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0155 — Add `mailx` and do tests (POSIX.1-2024)

```{task} Add mailx and do tests (POSIX.1-2024)
:id: TSK_0155
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `mailx` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/mailx.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/mailx.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0156 — Add `make` and do tests (POSIX.1-2024)

```{task} Add make and do tests (POSIX.1-2024)
:id: TSK_0156
:status: open
:traces: BDR_0003, WDR_0012, WDR_0016, SYS_LIBC_0001, RDM_0012

Add the `make` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/make.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the SD option
group, put it behind the feature macro.

Cross-compile GNU `make` as a Group A CMake port (`cmake/make.cmake`,
{need}`WDR_0012`, {need}`WDR_0016`) instead of writing a custom native
implementation in `bin/`.

Update `docs/manual/utilities/make.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0157 — Add `man` and do tests (POSIX.1-2024)

```{task} Add man and do tests (POSIX.1-2024)
:id: TSK_0157
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `man` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/man.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UP option
group, put it behind the feature macro.

Update `docs/manual/utilities/man.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0158 — Add `mesg` and do tests (POSIX.1-2024)

```{task} Add mesg and do tests (POSIX.1-2024)
:id: TSK_0158
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `mesg` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/mesg.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/mesg.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0161 — Add `more` and do tests (POSIX.1-2024)

```{task} Add more and do tests (POSIX.1-2024)
:id: TSK_0161
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `more` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/more.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UP option
group, put it behind the feature macro.

Update `docs/manual/utilities/more.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0162 — Add `msgfmt` and do tests (POSIX.1-2024)

```{task} Add msgfmt and do tests (POSIX.1-2024)
:id: TSK_0162
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `msgfmt` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/msgfmt.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/msgfmt.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0163 — Add `mv` and do tests (POSIX.1-2024)

```{task} Add mv and do tests (POSIX.1-2024)
:id: TSK_0163
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `mv` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/mv.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/mv.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0164 — Add `newgrp` and do tests (POSIX.1-2024)

```{task} Add newgrp and do tests (POSIX.1-2024)
:id: TSK_0164
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `newgrp` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/newgrp.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/newgrp.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0165 — Add `ngettext` and do tests (POSIX.1-2024)

```{task} Add ngettext and do tests (POSIX.1-2024)
:id: TSK_0165
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `ngettext` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/ngettext.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/ngettext.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0166 — Add `nice` and do tests (POSIX.1-2024)

```{task} Add nice and do tests (POSIX.1-2024)
:id: TSK_0166
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `nice` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/nice.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/nice.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0167 — Add `nl` and do tests (POSIX.1-2024)

```{task} Add nl and do tests (POSIX.1-2024)
:id: TSK_0167
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `nl` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/nl.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/nl.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0168 — Add `nm` and do tests (POSIX.1-2024)

```{task} Add nm and do tests (POSIX.1-2024)
:id: TSK_0168
:status: open
:traces: BDR_0003, WDR_0012, WDR_0016, SYS_LIBC_0001, RDM_0012

Add the `nm` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/nm.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Cross-compile GNU `binutils` as a Group A CMake port (`cmake/binutils.cmake`,
{need}`WDR_0012`, {need}`WDR_0016`) to provide `nm` instead of writing a custom
native implementation in `bin/`.

Update `docs/manual/utilities/nm.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0169 — Add `nohup` and do tests (POSIX.1-2024)

```{task} Add nohup and do tests (POSIX.1-2024)
:id: TSK_0169
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `nohup` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/nohup.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/nohup.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0170 — Add `od` and do tests (POSIX.1-2024)

```{task} Add od and do tests (POSIX.1-2024)
:id: TSK_0170
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `od` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/od.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/od.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0172 — Add `patch` and do tests (POSIX.1-2024)

```{task} Add patch and do tests (POSIX.1-2024)
:id: TSK_0172
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `patch` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/patch.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/patch.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0174 — Add `pax` and do tests (POSIX.1-2024)

```{task} Add pax and do tests (POSIX.1-2024)
:id: TSK_0174
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `pax` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/pax.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/pax.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0175 — Add `pr` and do tests (POSIX.1-2024)

```{task} Add pr and do tests (POSIX.1-2024)
:id: TSK_0175
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `pr` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/pr.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/pr.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0176 — Add `printf` and do tests (POSIX.1-2024)

```{task} Add printf and do tests (POSIX.1-2024)
:id: TSK_0176
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `printf` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/printf.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/printf.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0178 — Add `ps` and do tests (POSIX.1-2024)

```{task} Add ps and do tests (POSIX.1-2024)
:id: TSK_0178
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `ps` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/ps.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/ps.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0179 — Add `pwd` and do tests (POSIX.1-2024)

```{task} Add pwd and do tests (POSIX.1-2024)
:id: TSK_0179
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `pwd` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/pwd.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/pwd.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0180 — Add `read` and do tests (POSIX.1-2024)

```{task} Add read and do tests (POSIX.1-2024)
:id: TSK_0180
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `read` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/read.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/builtins/read.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0183 — Add `renice` and do tests (POSIX.1-2024)

```{task} Add renice and do tests (POSIX.1-2024)
:id: TSK_0183
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `renice` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/renice.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/renice.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0184 — Add `rm` and do tests (POSIX.1-2024)

```{task} Add rm and do tests (POSIX.1-2024)
:id: TSK_0184
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `rm` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/rm.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/rm.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0189 — Add `sed` and do tests (POSIX.1-2024)

```{task} Add sed and do tests (POSIX.1-2024)
:id: TSK_0189
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `sed` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/sed.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/sed.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0190 — Add `sh` and do tests (POSIX.1-2024)

```{task} Add sh and do tests (POSIX.1-2024)
:id: TSK_0190
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `sh` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/sh.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/sh.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0192 — Add `sort` and do tests (POSIX.1-2024)

```{task} Add sort and do tests (POSIX.1-2024)
:id: TSK_0192
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `sort` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/sort.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/sort.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0194 — Add `strings` and do tests (POSIX.1-2024)

```{task} Add strings and do tests (POSIX.1-2024)
:id: TSK_0194
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `strings` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/strings.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/strings.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0195 — Add `strip` and do tests (POSIX.1-2024)

```{task} Add strip and do tests (POSIX.1-2024)
:id: TSK_0195
:status: open
:traces: BDR_0003, WDR_0012, WDR_0016, SYS_LIBC_0001, RDM_0012

Add the `strip` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/strip.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the SD option
group, put it behind the feature macro.

Cross-compile GNU `binutils` as a Group A CMake port (`cmake/binutils.cmake`,
{need}`WDR_0012`, {need}`WDR_0016`) to provide `strip` instead of writing a
custom native implementation in `bin/`.

Update `docs/manual/utilities/strip.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0196 — Add `stty` and do tests (POSIX.1-2024)

```{task} Add stty and do tests (POSIX.1-2024)
:id: TSK_0196
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `stty` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/stty.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/stty.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0197 — Add `tabs` and do tests (POSIX.1-2024)

```{task} Add tabs and do tests (POSIX.1-2024)
:id: TSK_0197
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `tabs` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/tabs.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/tabs.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0201 — Add `test` and do tests (POSIX.1-2024)

```{task} Add test and do tests (POSIX.1-2024)
:id: TSK_0201
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `test` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/test.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/test.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0202 — Add `time` and do tests (POSIX.1-2024)

```{task} Add time and do tests (POSIX.1-2024)
:id: TSK_0202
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `time` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/time.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/time.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0203 — Add `timeout` and do tests (POSIX.1-2024)

```{task} Add timeout and do tests (POSIX.1-2024)
:id: TSK_0203
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `timeout` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/timeout.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/timeout.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0204 — Add `touch` and do tests (POSIX.1-2024)

```{task} Add touch and do tests (POSIX.1-2024)
:id: TSK_0204
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `touch` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/touch.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/touch.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0205 — Add `tput` and do tests (POSIX.1-2024)

```{task} Add tput and do tests (POSIX.1-2024)
:id: TSK_0205
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `tput` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/tput.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/tput.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0210 — Add `type` and do tests (POSIX.1-2024)

```{task} Add type and do tests (POSIX.1-2024)
:id: TSK_0210
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `type` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/type.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/builtins/type.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0211 — Add `ulimit` and do tests (POSIX.1-2024)

```{task} Add ulimit and do tests (POSIX.1-2024)
:id: TSK_0211
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `ulimit` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/ulimit.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/builtins/ulimit.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0212 — Add `umask` and do tests (POSIX.1-2024)

```{task} Add umask and do tests (POSIX.1-2024)
:id: TSK_0212
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `umask` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/umask.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/builtins/umask.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0213 — Add `unalias` and do tests (POSIX.1-2024)

```{task} Add unalias and do tests (POSIX.1-2024)
:id: TSK_0213
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `unalias` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/unalias.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/builtins/unalias.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0215 — Add `uncompress` and do tests (POSIX.1-2024)

```{task} Add uncompress and do tests (POSIX.1-2024)
:id: TSK_0215
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `uncompress` utility for full POSIX.1-2024 (Issue 8) compatibility. Add
a test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uncompress.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/uncompress.md` and
`docs/manual/utilities/index.md` using the standard manual template.
```

### TSK_0219 — Add `unlink` and do tests (POSIX.1-2024)

```{task} Add unlink and do tests (POSIX.1-2024)
:id: TSK_0219
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `unlink` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/unlink.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/unlink.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0221 — Add `uudecode` and do tests (POSIX.1-2024)

```{task} Add uudecode and do tests (POSIX.1-2024)
:id: TSK_0221
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `uudecode` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uudecode.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/uudecode.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0222 — Add `uuencode` and do tests (POSIX.1-2024)

```{task} Add uuencode and do tests (POSIX.1-2024)
:id: TSK_0222
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `uuencode` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uuencode.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/uuencode.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0226 — Add `vi` and do tests (POSIX.1-2024)

```{task} Add vi and do tests (POSIX.1-2024)
:id: TSK_0226
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `vi` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/vi.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UP option
group, put it behind the feature macro.

Update `docs/manual/utilities/vi.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0227 — Add `wait` and do tests (POSIX.1-2024)

```{task} Add wait and do tests (POSIX.1-2024)
:id: TSK_0227
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `wait` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/wait.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/builtins/wait.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0230 — Add `who` and do tests (POSIX.1-2024)

```{task} Add who and do tests (POSIX.1-2024)
:id: TSK_0230
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `who` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/who.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/who.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0231 — Add `write` and do tests (POSIX.1-2024)

```{task} Add write and do tests (POSIX.1-2024)
:id: TSK_0231
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `write` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/write.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/write.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0232 — Add `xargs` and do tests (POSIX.1-2024)

```{task} Add xargs and do tests (POSIX.1-2024)
:id: TSK_0232
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `xargs` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/xargs.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/xargs.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0233 — Add `xgettext` and do tests (POSIX.1-2024)

```{task} Add xgettext and do tests (POSIX.1-2024)
:id: TSK_0233
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `xgettext` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/xgettext.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the CD option
group, put it behind the feature macro.

Update `docs/manual/utilities/xgettext.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0235 — Add `zcat` and do tests (POSIX.1-2024)

```{task} Add zcat and do tests (POSIX.1-2024)
:id: TSK_0235
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `zcat` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/zcat.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/zcat.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

## Phase 6 — Full-screen editors and terminal multiplexers

### TSK_0239 — Ship a terminfo database and propagate $TERM over SSH

```{task} Ship a terminfo database and propagate $TERM over SSH
:id: TSK_0239
:status: open
:traces: ADR_0060, BDR_0003, ADR_0054, SYS_LIBC_0001, RDM_0013

Add a `terminfo` database to the sysroot. Include `xterm`, `xterm-256color`,
`tmux-256color`, and `screen-256color`. Put the database at
`/usr/share/terminfo`. Verify that OpenSSH passes the client `$TERM` into the
session. Add a CTest case that opens a PTY and reads the active `TERM`.
```

### TSK_0240 — Build ncurses and Vim with CMake

```{task} Build ncurses and Vim with CMake
:id: TSK_0240
:status: open
:traces: WDR_0012, ADR_0060, BDR_0003, BDR_0004, ADR_0054, SYS_LIBC_0001,
  RDM_0013

Add `cmake/ncurses.cmake` and `cmake/vim.cmake` to build `ncurses` and Vim for
Ring 3 on both `x86-64` and `arm64`. Link Vim to `libc.so` and `libncurses` with
`--dynamic-linker=/boot/ld.so`. Install `/usr/bin/vim` and the `ncurses` library
into the sysroot and `boot.tar`.
```

### TSK_0241 — Build tmux with CMake and test PTY attach and detach

```{task} Build tmux with CMake and test PTY attach and detach
:id: TSK_0241
:status: open
:traces: WDR_0012, ADR_0060, BDR_0003, BDR_0004, ADR_0054, SYS_IPC_0001,
  RDM_0013

Add `cmake/tmux.cmake` to download and build tmux for Ring 3 on both `x86-64`
and `arm64`. Link tmux to `libc.so` and `libncurses` with
`--dynamic-linker=/boot/ld.so`. Install `/usr/bin/tmux` into the sysroot and
`boot.tar`. Test attach and detach by passing a PTY slave file descriptor over
`SCM_RIGHTS`. Verify that the pane stays alive after the master closes.
```

### TSK_0242 — Build Neovim with CMake and PUC Lua 5.1

```{task} Build Neovim with CMake and PUC Lua 5.1
:id: TSK_0242
:status: open
:traces: WDR_0012, ADR_0060, BDR_0003, BDR_0004, ADR_0054, SYS_LIBC_0001,
  RDM_0013

Add `cmake/neovim.cmake` to build Neovim with PUC Lua 5.1 for Ring 3 on both
`x86-64` and `arm64`. Build `libuv` and `liblua` as CMake ports and link Neovim
to them. Install `/usr/bin/neovim` into the sysroot and `boot.tar`. Do not use
LuaJIT because the kernel rejects `WRITE|EXEC` pages.
```

### TSK_0243 — Verify Vim, tmux, and Neovim over SSH and nested PTYs

```{task} Verify Vim, tmux, and Neovim over SSH and nested PTYs
:id: TSK_0243
:status: open
:traces: WDR_0012, ADR_0060, BDR_0003, BDR_0004, SYS_IPC_0001, RDM_0013

Run Vim, tmux, and Neovim in QEMU on both `x86-64` and `arm64` over SSH and a
nested PTY. Check that SIGWINCH delivers when the window size changes and that
SIGHUP fires when the PTY master closes. Verify that a tmux pane stays alive
after detach. Add a CTest case that starts a tmux session and reads the pane
output.
```

## Phase 7 — Formal verification soundness and scaling

### TSK_0278 — Harden formal soundness, coverage, halt, and hygiene

```{task} Harden formal soundness, coverage gates, halt semantics, and hygiene
:id: TSK_0278
:status: open
:traces: RDM_0014, WDR_0017, ADR_0063, ADR_0065, COMP_DOCS_0005,
  COMP_DOCS_0006, COMP_BOOT_0011, VER_DOCS_0010, VER_BOOT_0013, VER_BOOT_0015

Close the soundness, coverage-dashboard, halt-semantics, and exporter loopholes
in the Lean 4 formal pipeline ({need}`WDR_0017`, {need}`ADR_0063`,
{need}`ADR_0065`). Replace manual assurance checks with fail-closed automated
gates. Reviewers then do not audit proofs for hidden axioms, unproved functions,
or silent fallback vectors.

1. **Automated axiom allowlist:** Extend `formal/ExportCoverage.lean` to call
   `Lean.collectAxioms` on every exported theorem in `Design.*Proof` and
   `Design.*IRProof`. Emit a `theorem_axioms` map in
   `build/formal/coverage-lean.json`. Update `tools/formal/check_formal.py`
   (`formal.coverage`) to reject any axiom outside `propext`,
   `Classical.choice`, and `Quot.sound`. Reject `sorryAx`, `Lean.ofReduceBool`,
   `Lean.trustCompiler`, and custom axioms across all transitive imports,
   including generated `build/formal/lake-ws/Extracted/` modules.
2. **Fail-closed IR coverage and theorem shape:** Update `formal.coverage` in
   `tools/formal/check_formal.py` to fail when any `extracted_functions` entry
   is absent from `ir_proved_extracted_functions`. Tighten
   `formal/ExportCoverage.lean` to require a real equivalence or refinement
   conclusion. Each counted theorem must link an `Extracted.*` symbol with a
   `Design.*Model` or `Design.*Spec` symbol, never a self-equality.
3. **Explicit `wfi` halt event:** Add a terminal `.haltWfi` constructor to
   `Common.MemEvent` in `formal/Common/MemEvent.lean`. Emit `.haltWfi` in
   `tools/llvm-lean/llvm_lean.cpp` when `isCanonicalWfiHaltBlock` matches the
   second basic block. Require `.haltWfi` in `WatchdogModel.rebootNow`,
   `WatchdogSpec.specValidRebootTrace`, `WatchdogProof.lean`, and
   `WatchdogIRProof.lean`. Confirm that removing `for (;;) { wfi; }` from
   `kernel/arch/arm64/watchdog.c` breaks `WatchdogIRProof`.
4. **Non-vacuity witness theorems:** Add a witness theorem in
   `formal/Design/Kernel/Arch/Arm64/WatchdogProof.lean` proving `∃ initRstc,
   validRstcReadback initRstc ∧ initRstc = 0x20#32`. Link this witness to
   `ARM64_WATCHDOG_LEAN_INIT_RSTC` (`0x20`) observed in
   `tests/kernel/arch/arm64/test_watchdog_lean.c`. Update
   `formal/ExportCoverage.lean` so witness theorems do not remove
   `validRstcReadback` from `assumed_canonical_predicates` (keep
   `tests/formal/test_check_formal.py` green or add a dedicated witness field).
   Document witness theorems as a standard per-module requirement for every
   assumed precondition.
5. **Exporter, lifter, and spec hygiene:** Change `WatchdogModel.kickObservable`
   to return `Option` or `Except`, and exit non-zero in
   `WatchdogExportVectors.lean` on unexpected trace shapes instead of emitting
   `0#32`. Read `config/PROJECT_VERSION` for `current_version` and the matching
   `versions` key in `Common.renderNeedsJson` (`formal/Common/Trace.lean`,
   `formal/ExportNeeds.lean`), keeping `created` constant for reproducible
   `copy_if_different` builds. Emit a generated `Extracted/*.lean` header
   comment explaining the trailing `r0, r1, ...` volatile-read parameters.
   Document the `+0x1000` counter-decrement window in the generated
   `watchdog_vectors.h` header comment. Refactor
   `WatchdogSpec.specValidKickTrace` to assert register properties instead of
   copying the exact `expectedRstc` formula from `WatchdogModel.kick`.

Add falsifiable unit tests in `tests/formal/test_check_formal.py` for axiom
rejection, unproved extracted functions, and tautology rejection. Update
`docs/00-overview/formal-verification.md` and
`docs/60-verification/formal-verification.md`.
```

### TSK_0279 — Enforce compilation parity between formal IR and kernel objects

```{task} Enforce compilation parity between formal IR lifts and kernel objects
:id: TSK_0279
:status: open
:traces: RDM_0014, WDR_0017, ADR_0063, ADR_0066, COMP_DOCS_0005,
  COMP_DOCS_0006, COMP_BOOT_0011

Eliminate the compilation-flag divergence between
`formal/cmake/FormalHelpers.cmake` and the shipped Ring 0 kernel build in
`cmake/KernelTargets.cmake` and `cmake/arch/arm64.cmake` ({need}`ADR_0063`,
{need}`ADR_0066`). Today `FormalHelpers.cmake` hand-duplicates `-O3 -DNDEBUG`
flags and omits `-DMICROKERNEL_ARCH`, `-DMICROKERNEL_CONSOLE_BACKEND`,
`-DARCH_ELF_MACHINE`, sysroot includes, and active `CMAKE_BUILD_TYPE` flags. The
aim is to prove the exact compiled IR that ships inside `kernel.elf` and
`kernel-test.elf`.

Account for the existing build-order dependency in `scripts/build-agent.sh`,
where `build/formal` runs before `build/arm64` because
`tests/kernel/arch/arm64/test_watchdog.c` and `test_watchdog_lean.c` include
headers from `build/formal/vectors/`. Do not break that dependency or downgrade
IR lifting to `-O1` while shipping `-O3`.

1. **Single source of truth for flags:** Extract shared Ring 0 architecture
   compile flags and include paths into one CMake helper consumed by
   `cmake/KernelTargets.cmake`, `cmake/arch/arm64.cmake`, and
   `formal/cmake/FormalHelpers.cmake`. Remove duplicated flag lists from
   `FormalHelpers.cmake`.
2. **Unify the proven and shipped artifact:** Implement one cycle-free build
   pipeline. Option A compiles each verified C file to LLVM bitcode (`.bc`) once
   with the shared flags. It then lifts that `.bc` in `formal/` and lowers the
   same `.bc` to `.o` inside `kernel_objs` (`kernel/CMakeLists.txt`). Option B
   splits `build/formal` into a pre-arch `formal-vectors` target and a post-arch
   `formal-ir` target lifting `build/<arch>` bitcode. Record an `ADR_` if
   `scripts/build-agent.sh` or `scripts/env.sh` build stages change.
3. **Automated parity CTest (`formal.flags_parity`):** Add a check in
   `tools/formal/check_formal.py` wired into CTest that inspects
   `build/<arch>/compile_commands.json` (or the shared bitcode rule) for every
   registered lift in `formal-meta.json`. Fail when any macro, include path,
   target triple, or optimization flag diverges between lifted IR and the
   production object.

Add unit tests in `tests/formal/test_check_formal.py` confirming flag drift
fails `formal.flags_parity`. Update `docs/00-overview/codebase-map.md`,
`docs/00-overview/formal-verification.md`, and
`docs/60-verification/formal-verification.md`.
```

### TSK_0280 — Add positive semantics and determinism tests for llvm-lean

```{task} Add positive semantics and determinism tests for tools/llvm-lean
:id: TSK_0280
:status: open
:traces: RDM_0014, WDR_0017, ADR_0063, COMP_DOCS_0006, VER_DOCS_0010,
  VER_DOCS_0011

Close the largest unverified TCB gap in `tools/llvm-lean/llvm_lean.cpp`
({need}`ADR_0063`). Today `formal.llvm_lean_fail_closed` checks only that
unsupported LLVM IR fails closed, while positive opcode semantics rely on manual
audit. The aim is to test every supported translation against an independent
execution oracle and pin subtle Lean bitvector mappings with proofs.

1. **Positive differential semantics CTest (`formal.llvm_lean_semantics`):** Add
   a test suite in `tools/formal/check_formal.py` and `formal/CMakeLists.txt`
   across widths `i8`, `i16`, `i32`, and `i64`. Cover `add`, `sub`, `mul`,
   `and`, `or`, `xor`, `shl`, `lshr`, and `ashr` with wrap-around and signed
   edge cases. Cover `zext`, `trunc`, `sext`, `select`, and all ten `icmp`
   predicates (`eq`, `ne`, `ult`, `ule`, `ugt`, `uge`, `slt`, `sle`, `sgt`,
   `sge`). Cover volatile `i32` `load` and `store` through 64-bit `inttoptr`,
   all three barriers (`dsb sy`, `dsb ishst`, `isb`), and `wfi` halt blocks.
2. **Independent execution oracle:** Compile each pure bitvector, cast, `icmp`,
   and `select` `.ll` snippet into a thin host test harness. Avoid cross-target
   `lli` errors on `aarch64` inline assembly. Compare host outputs against Lean
   `#eval` of the lifted `Extracted` function on nominal, boundary, and wrap
   inputs. For volatile MMIO and barrier cases, assert the exact lifted
   `Common.MemEvent` trace.
3. **Lifter determinism check:** Add a check in `tools/formal/check_formal.py`
   that re-runs `llvm-lean` on each registered `.ll` file into a temp path.
   Assert byte-for-byte equality with
   `build/formal/lake-ws/Extracted/**/*.lean`.
4. **Lean semantic pinning theorems:** Add `formal/Common/LLVMSemantics.lean`
   with kernel-checked unit theorems against `toNat` and `toInt` LLVM LangRef
   rules. Pin `BitVec.sshiftRight'`, `<<<`, `>>>`, `decide (a < b)`, `decide (a
   ≤ b)`, `BitVec.slt`, `BitVec.sle`, and `!=`. Also pin `BitVec.signExtend`,
   `BitVec.zeroExtend`, and `BitVec.truncate`.
5. **Audit-surface cleanup:** Where it improves clarity without weakening error
   messages, replace repetitive opcode switch branches in
   `tools/llvm-lean/llvm_lean.cpp` with declarative lookup tables.

Add unit tests in `tests/formal/test_check_formal.py` and update
`docs/00-overview/formal-verification.md` and
`docs/60-verification/formal-verification.md`.
```

### TSK_0281 — Add automated IR-proof and QEMU vector mutation testing

```{task} Add automated IR-proof and QEMU vector mutation testing
:id: TSK_0281
:status: open
:traces: RDM_0014, WDR_0017, ADR_0063, COMP_DOCS_0005, VER_BOOT_0014,
  VER_BOOT_0015

Automate falsifiability checks for formally verified C sources and Lean
differential test vectors ({need}`WDR_0017`, {need}`ADR_0063`). Today reviewers
must verify manually that C defects break either `IRProof` or QEMU assertions.
The aim is to fail the build if any cataloged defect survives undetected.

1. **Fast IR-proof mutation CTest (`formal.mutation`):** Add a mutation runner
   in `tools/formal/` registered in `formal/CMakeLists.txt`. Apply single-defect
   mutations to temporary copies of verified C files under `build/formal/`
   without editing tracked sources. On `kernel/arch/arm64/watchdog.c`, mutate
   `PM_PASSWORD`, swap `|` and `&`, change `0xFFFFFFCF` to `0xFFFFFFDF`, and
   remove `dsb sy`. Also swap `PM_WDOG` and `PM_RSTC` write order, break the
   timeout clamp by one, and remove the `wfi` halt loop. Run `clang -emit-llvm`,
   `llvm-lean`, and `lake build` on each mutant and assert failure.
2. **Targeted QEMU vector mutation check:** Add a fast targeted workflow such as
   `./scripts/env.sh --arch arm64 formal-mutate-qemu` or an opt-in CTest label
   `mutation-qemu`. Build and boot only `kernel-test.elf` with `test_watchdog.c`
   to avoid the full userland boot suite. Record which mutants QEMU register
   readback kills (`PM_PASSWORD`, `WRCFG` mask, tick clamp). Record which
   mutants only `IRProof` kills under QEMU TCG (`dsb sy`, reordered MMIO
   writes).
3. **Self-test and docs:** Add a unit test in
   `tests/formal/test_check_formal.py` confirming that a no-op surviving mutant
   makes the mutation runner exit non-zero. Update
   `docs/00-overview/formal-verification.md` and
   `docs/60-verification/formal-verification.md` to record automated mutation
   coverage and its limits under QEMU TCG.
```

### TSK_0282 — Scale formal proofs with -O3 tactics, scaffolding, and ADR

```{task} Scale formal proofs with -O3 tactics, scaffolding, and scoping ADR
:id: TSK_0282
:status: open
:traces: RDM_0014, WDR_0017, ADR_0063, ADR_0064, ADR_0065, COMP_DOCS_0005,
  COMP_DOCS_0006

Reduce per-module formal verification cost and define a realistic scaling
architecture beyond single-block MMIO drivers ({need}`RDM_0014`,
{need}`ADR_0063`, {need}`ADR_0065`). Keep human review surface small as formal
verification grows. Preserve `-O3` compilation parity and avoid turning
`tools/llvm-lean/` into a large unverified compiler.

1. **Reusable `-O3` bitfield library (`formal/Common/BitField.lean`):** Extract
   generic mask-preservation, OR-of-disjoint-fields, password-framing, and
   shift-wrap lemmas from `WatchdogProof.lean` and `WatchdogIRProof.lean` into
   `formal/Common/BitField.lean`. Use Lean `v4.36.0` kernel-checked automation
   (`grind`, `omega`, and reusable `BitVec` `simp` lemmas) to shorten `-O3`
   re-association proofs in `WatchdogIRProof.lean` while keeping `-O3` parity.
   Do not downgrade lifting to `-O1` while shipping `-O3`. Keep `bv_decide`
   (`Lean.ofReduceBool`) out of the default axiom allowlist without an `ADR_`.
   Document that authors must repair compiler-upgrade IR breakages in
   `*IRProof.lean`, never by bending `*Spec.lean` or `*Model.lean`.
2. **Module scaffolding tool:** Add `tools/formal/new_module.py` with unit tests
   in `tests/formal/`. Generate uniform `<Module>Spec.lean`,
   `<Module>Model.lean`, `<Module>Proof.lean`, `<Module>IRProof.lean`, and
   `<Module>ExportVectors.lean` stubs. Also generate the leaf `CMakeLists.txt`
   and `need::` markers so every module follows one reviewable layout.
3. **Verified-scope drift policy:** Extend `formal.coverage` in
   `tools/formal/check_formal.py` with a manifest of formally adopted modules
   and explicit waivers. Fail the build when an adopted C file loses its lift,
   proof, or vector consumer.
4. **Strategic scaling and `x86-64` ADR:** Record an accepted `ADR_` defining
   the verification boundary across the codebase. First, state which
   straight-line hardware drivers stay on `tools/llvm-lean/`. Decide whether to
   add `x86-64` port I/O and barrier (`mfence`, `cli`, `hlt`) lifting or narrow
   `ADR_0063` until `x86-64` lifting exists. Second, state which stateful Ring 0
   core, Ring 3 server, and `libc` modules use Layers 1 through 3 without IR
   lifting. Third, compare generating freestanding C17 from verified Lean or
   isolating pure cores (page-table, capability, ELF, DTB, USB parsers). Avoid
   expanding `llvm-lean` to loops, pointers, and memory aliasing.
```

