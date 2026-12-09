# System and Software Requirements — BOOT

The `BOOT` domain includes hardware start, Multiboot2 higher-half entry,
`boot.tar` archive access, and the start of PID 1.

```{sys} Boot 64-bit kernel and start PID 1
:id: SYS_BOOT_0001
:status: active

The system must boot the 64-bit kernel in the higher half. It must initialize
the primary CPU tables and timers, and start PID 1 (`sysproc`) in Ring 3.
```

```{swr} Initialize x86-64 platform tables and timer
:id: SWR_BOOT_0001
:status: active
:derives: SYS_BOOT_0001

The `BOOT` subsystem must parse the Multiboot2 information block. It must
initialize the serial console, GDT, IDT, and TSS, and calibrate the LAPIC timer
with the PIT ({need}`SYS_BOOT_0001`).
```

```{swr} Load ELF executables from boot archive and give boot info
:id: SWR_BOOT_0002
:status: active
:derives: SYS_BOOT_0001

The `BOOT` subsystem must load user ELF executables from the `ustar` `boot.tar`
module with page permissions. It must map a read-only `boot_info_t` page for PID
1 through `AT_MICROKERNEL_BOOTINFO` ({need}`SYS_BOOT_0001`).
```

```{swr} Find IOAPIC and serial resources through ACPI MADT and SPCR
:id: SWR_BOOT_0003
:status: active
:derives: SYS_BOOT_0001
:traces: ADR_0003, ADR_0022

The system must parse ACPI `MADT` IOAPIC addresses, Interrupt Source Overrides
(ISOs), and `SPCR` when available, and use COM1 as an alternative. Ring 3
drivers (`ttyserv`, `rtcdrv`) must accept port and IRQ `argv` values and control
user `OPOST` TX, with an initial console path as an alternative
({need}`SYS_BOOT_0001`).
```

```{swr} Isolate x86-64 platform code behind arch/x86-64 HAL boundaries
:id: SWR_BOOT_0004
:status: active
:derives: SYS_BOOT_0001
:traces: ADR_0024

The build system, kernel, `libc`, and hardware drivers must isolate `x86-64`
code in `x86-64` directories that `-DMICROKERNEL_ARCH=x86-64` selects. The
kernel, `libc`, and Ring 3 servers must use standard HAL interfaces. As a
result, new `arm64` code can connect without changes to general code
({need}`SYS_BOOT_0001`).
```

```{swr} Examine x86-64-v3 CPU flags, change XSAVE state, and find AVX-512
:id: SWR_BOOT_0005
:status: active
:derives: SYS_BOOT_0001
:traces: ADR_0024, ADR_0026

On `x86-64`, the initial boot process must do a check of `x86-64-v3` (`XSAVE`,
`AVX`, `AVX2`, `FMA`, `BMI1`, `BMI2`) with `CPUID` and stop with an error on
older CPUs. The kernel must set `CR4.OSXSAVE` and `XCR0`, include optional
`AVX-512` when available, and change extended CPU state with `XSAVE` and
`XRSTOR`. Ring 3 must compile with `-march=x86-64-v3`, but Ring 0 must not use
SIMD instructions ({need}`SYS_BOOT_0001`).
```

```{swr} Select the console backend at compile time and boot arm64 in QEMU
:id: SWR_BOOT_0006
:status: active
:derives: SYS_BOOT_0001
:traces: ADR_0061, ADR_0024, WDR_0011

The kernel must send initial console output through a compile-time
`ConsoleBackend` interface. Each build must select one backend with
`cmake/arch/<arch>.cmake`. The `x86-64` build must select the 16550 UART
backend, and the `arm64` build must select the BCM2711 `PL011` UART backend
(`0xFE201000`, QEMU `-serial stdio`) as the first backend. The QEMU test harness
must boot the `arm64` kernel in `QEMU -M raspi4b` and do a check of the serial
output ({need}`SYS_BOOT_0001`).
```

```{swr} Bring up the arm64 BCM2711 kernel core at EL1
:id: SWR_BOOT_0007
:status: active
:derives: SYS_BOOT_0001
:traces: ADR_0024, ADR_0063, ADR_0065, WDR_0011, WDR_0017

The `arm64` boot path must arm the BCM2711 hardware watchdog (`0xFE10001C` and
`0xFE100024`) in the first instructions of `_start`. It must expose
`arm64_watchdog_kick()` and `arm64_watchdog_reboot_now()` helpers and stay safe
under QEMU `-M raspi4b` with `-no-reboot`. The boot path must drop from `EL3` or
`EL2` to `EL1` and park the secondary cores. The kernel must install the `EL1`
exception vector table and map `0xFE100000` as `Device-nGnRnE`. It must also
dispatch interrupts through the BCM2711 `GIC-400` and drive the ARM generic
timer tick at `EL1`. Fine-grained BCM2711 hardware and internal driver `SWR_`
requirements derived from this anchor live inside Lean 4 `formal/Canonical/` and
`formal/Design/` ({need}`SYS_BOOT_0001`, {need}`WDR_0017`).
```

```{swr} Give the board-neutral host HIL runner in tools/hil/
:id: SWR_BOOT_0008
:status: active
:derives: SYS_BOOT_0001
:traces: WDR_0011, ADR_0061

The host HIL runner in `tools/hil/` must stay board-neutral and must read one
YAML configuration file for each board. The runner must provide both pluggable
reboot backends: target hardware watchdog self-reset (`reboot_mode: watchdog`)
and host USB `VBUS` power cycling (`reboot_mode: uhubctl`). It must also provide
image loaders with `rpiboot` and telemetry collectors for `dmesg`, `usbmon`,
`lsusb -v`, and the console device. The runner must enter target `RPIBOOT` mode
and load the boot package. It must then evaluate the four feedback milestones
with an automatic `PASS` or error signal ({need}`SYS_BOOT_0001`).
```

```{swr} Discover arm64 physical RAM from the device tree
:id: SWR_BOOT_0009
:status: active
:derives: SYS_BOOT_0001
:traces: ADR_0024, WDR_0011

The `arm64` boot path must parse the flattened device tree `/memory` nodes,
`/memreserve/` entries, and `/reserved-memory` ranges. It must give the usable
physical RAM map to the frame allocator through the boot memory HAL
({need}`SYS_BOOT_0001`).
```

```{swr} Hand the bootfs initrd and command line through the boot HAL
:id: SWR_BOOT_0010
:status: active
:derives: SYS_BOOT_0001
:traces: ADR_0024, WDR_0011

The `arm64` boot path must parse the `/chosen` `linux,initrd-start` and
`linux,initrd-end` properties and the `bootargs` string. It must reserve the
initrd physical window in the frame allocator. It must give the initrd window
and the command line to the portable process module through the boot HAL. The
`x86-64` boot path must give the Multiboot2 `bootfs` module and command line
through the same HAL ({need}`SYS_BOOT_0001`).
```

```{swr} Isolate all architecture-specific code into arch folders
:id: SWR_BOOT_0011
:status: active
:derives: SYS_BOOT_0001
:traces: ADR_0024, CNV_0007

Common kernel, `libc`, server, and test directories must contain portable code
only. All architecture-specific source files, assembly files, page-table
drivers, interrupt controller backends, dynamic-linker relocation headers, and
hardware driver backends must stay inside `arch/<arch>/` folders. Shared files
outside `arch/` must not use architecture `#ifdef` blocks
({need}`SYS_BOOT_0001`, {need}`ADR_0024`, {need}`CNV_0007`).
```
