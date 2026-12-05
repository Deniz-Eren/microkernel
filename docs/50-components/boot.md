# Components — BOOT

The `BOOT` domain includes internal specifications for `x86-64` platform start
and ELF loader components.

```{comp} x86-64 platform initialization
:id: COMP_BOOT_0001
:status: active
:refines: ARC_BOOT_0001
:satisfies: SWR_BOOT_0001

`kernel/arch/x86-64/` (`boot.S`, `main.c`, `multiboot.c`, `gdt.c`, `idt.c`,
`apic.c`, `serial.c`) does 32-to-64-bit entry and parses Multiboot2 records. It
initializes the serial console, GDT, IDT, TSS, and LAPIC timer
({need}`ARC_BOOT_0001`).
```

```{comp} Bootfs ustar reader and ELF loader
:id: COMP_BOOT_0002
:status: active
:refines: ARC_BOOT_0001, ICD_BOOT_0001
:satisfies: SWR_BOOT_0002

`kernel/core/ustar.c`, `kernel/core/elf.c`, and `proc_spawn_init` read
`boot.tar`, map ELF `PT_LOAD` segments with W^X flags, and write `boot_info_t`
({need}`ICD_BOOT_0001`) for the `BOOT` subsystem ({need}`ARC_BOOT_0001`).
```

```{comp} ACPI MADT/SPCR parser and driver parameter start
:id: COMP_BOOT_0003
:status: active
:refines: ARC_BOOT_0001, ICD_BOOT_0001
:satisfies: SWR_BOOT_0003

`kernel/arch/x86-64/acpi.c` parses RSDP, RSDT/XSDT, `MADT` IOAPIC and ISO
entries, and optional `SPCR` tables. `kernel/arch/x86-64/ioapic.c` and
`kernel/core/proc.c` use ISO flags, give `-p` and `-i` options to `ttyserv` and
`rtcdrv`, and give the `init=sh` interactive boot process
({need}`ICD_BOOT_0001`, {need}`SWR_BOOT_0003`).
```

```{comp} x86-64 HAL backend and platform build configuration
:id: COMP_BOOT_0004
:status: active
:refines: ARC_BOOT_0001, ICD_BOOT_0002
:satisfies: SWR_BOOT_0004, SWR_BOOT_0011

`kernel/arch/x86-64/arch.c` gives the standard kernel HAL functions for
`x86-64`. `cmake/arch/x86-64.cmake`, `libc/arch/x86-64/`, and driver `x86-64`
backends isolate platform code with `-DMICROKERNEL_ARCH=x86-64`
({need}`ICD_BOOT_0002`, {need}`SWR_BOOT_0004`).
```

```{comp} x86-64-v3 CPUID check, XSAVE/XRSTOR state change, and AVX2 user space
:id: COMP_BOOT_0005
:status: active
:refines: ARC_BOOT_0001, ICD_BOOT_0001, ICD_BOOT_0002
:satisfies: SWR_BOOT_0005

`kernel/arch/x86-64/arch.c` examines `x86-64-v3` flags with `CPUID` during the
initial boot process, stops older CPUs, sets `CR4.OSXSAVE` and `XCR0` (with
optional `AVX-512`), and gives the `XSAVE` length. `kernel/arch/x86-64/switch.S`
and `kernel/core/sched.c` change 64-byte-aligned `XSAVE` areas. Ring 3 compiles
with `-march=x86-64-v3`, but Ring 0 does not use SIMD instructions
({need}`ICD_BOOT_0001`, {need}`ICD_BOOT_0002`, {need}`SWR_BOOT_0005`).
```

```{comp} Compile-time ConsoleBackend interface and 16550 backend
:id: COMP_BOOT_0006
:status: active
:refines: ARC_BOOT_0001, ICD_BOOT_0003
:satisfies: SWR_BOOT_0006

`kernel/lib/console.c` binds the compile-time `MICROKERNEL_CONSOLE_BACKEND`
symbol to the `arch_console_*` HAL entry points that `printk`, coverage, and
`SYS_DEBUG_LOG` use. `kernel/arch/x86-64/serial.c` gives the
`console_backend_serial16550` backend for `x86-64` builds. The backend selection
stays baseline-safe before the `x86-64-v3` CPUID gate ({need}`ICD_BOOT_0003`,
{need}`SWR_BOOT_0006`).
```

```{comp} arm64 BCM2711 QEMU boot path with PL011 console
:id: COMP_BOOT_0007
:status: active
:refines: ARC_BOOT_0001, ICD_BOOT_0002, ICD_BOOT_0003
:satisfies: SWR_BOOT_0006

`cmake/arch/arm64.cmake` and `cmake/clang-arm64.cmake` build the Ring 0 `arm64`
kernel into `build/arm64/` with the `aarch64-unknown-none-elf` triple and
`MICROKERNEL_BUILD_USERLAND=OFF`. `kernel/arch/arm64/boot.S` parks secondary
cores, sets the boot stack, and clears the BSS at `0x80000`.
`kernel/arch/arm64/pl011.c` gives the `console_backend_pl011` backend for the
BCM2711 `PL011` UART at `0xFE201000`. The `arm64` CMake tree produces
`build/arm64/kernel.elf`, and the `boot.arm64` QEMU test boots a raw
`kernel8.img` with a device tree blob ({need}`ICD_BOOT_0002`,
{need}`ICD_BOOT_0003`, {need}`SWR_BOOT_0006`).
```

```{comp} arm64 EL3 and EL2 boot drop and EL1 exception vectors
:id: COMP_BOOT_0008
:status: active
:refines: ARC_BOOT_0001
:satisfies: SWR_BOOT_0007

`kernel/arch/arm64/boot.S` drops from `EL3` or `EL2` to `EL1`, parks the
secondary cores, sets the boot stack, and clears the BSS at `0x80000`. It sets
`SCR_EL3.RW` and `HCR_EL2.RW` so the `EL1` register width stays `AArch64`.
`kernel/arch/arm64/vectors.S` gives the `EL1` vector table with 128-byte slots,
the full `trapframe_t` save in the current-EL entries, and the fatal exception
entries ({need}`ARC_BOOT_0001`, {need}`SWR_BOOT_0007`).
```

```{comp} arm64 GIC-400 interrupt controller and generic timer
:id: COMP_BOOT_0009
:status: active
:refines: ARC_BOOT_0001
:satisfies: SWR_BOOT_0007

`kernel/arch/arm64/gic.c` initializes the BCM2711 `GIC-400` distributor and CPU
interface, and gives the acknowledge and end-of-interrupt primitives.
`kernel/arch/arm64/timer.c` programs the `CNTP` physical timer from `CNTFRQ_EL0`
and re-arms the down-counter in the tick handler ({need}`ARC_BOOT_0001`,
{need}`SWR_BOOT_0007`).
```

```{comp} arm64 device tree memory discovery
:id: COMP_BOOT_0010
:status: active
:refines: ARC_BOOT_0001, ICD_BOOT_0002
:satisfies: SWR_BOOT_0009

`kernel/arch/arm64/dtb.c` validates the flattened device tree header and walks
the structure block for `/memory` nodes and `/reserved-memory` children with
`reg` properties. It reads `/memreserve/` entries to the `{0, 0}` terminator,
subtracts reserved ranges, and gives the usable map through `arch_boot_mem_map`
({need}`ICD_BOOT_0002`, {need}`SWR_BOOT_0009`).
```

```{comp} arm64 BCM2711 PM hardware watchdog
:id: COMP_BOOT_0011
:status: active
:refines: ARC_BOOT_0001
:satisfies: SWR_BOOT_0007

`kernel/arch/arm64/boot.S` arms the BCM2711 PM hardware watchdog (`0xFE10001C`
and `0xFE100024`) in the first `_start` instructions before any privilege drop
or MMU setup. `kernel/arch/arm64/watchdog.c` gives `arm64_watchdog_kick()` and
`arm64_watchdog_reboot_now()`. The boot page tables map `0xFE100000` as
`Device-nGnRnE`, and the arm64 generic timer tick refreshes the window once per
second ({need}`ARC_BOOT_0001`, {need}`SWR_BOOT_0007`).
```
