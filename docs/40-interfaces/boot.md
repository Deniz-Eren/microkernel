# Interfaces — BOOT

The `BOOT` domain includes boot information interfaces between the kernel and
PID 1.

```{icd} Boot information interface
:id: ICD_BOOT_0001
:status: active
:refines: ARC_BOOT_0001
:satisfies: SWR_BOOT_0002, SWR_BOOT_0005

`libc/include/sys/bootinfo.h` gives `boot_info_t`, `BOOTINFO_MAGIC`,
`BOOTINFO_VA` (`0x10000000`), `AT_MICROKERNEL_BOOTINFO`, and `BOOT_CPU_*` flags.
It gives `bootfs`, ACPI, and CPU flag metadata to Ring 3 ({need}`ARC_BOOT_0001`,
{need}`SWR_BOOT_0002`, {need}`SWR_BOOT_0005`).
```

```{icd} Kernel and user-space Hardware Abstraction Layer (HAL) interfaces
:id: ICD_BOOT_0002
:status: active
:refines: ARC_BOOT_0001
:satisfies: SWR_BOOT_0004, SWR_BOOT_0005

`kernel/include/kernel/arch.h` and `kernel/arch/x86-64/arch_trapframe.h` give
standard kernel HAL functions (dynamic `XSAVE`/`XRSTOR` state length, CPU flag
queries, and the `arch_boot_mem_map` boot physical memory map) and trapframe
accessors. `libc/arch/x86-64/include/sys/arch/{syscall,cpu}.h` gives
architecture syscall, TLS, relax, and port I/O primitives.
`libc/arch/arm64/include/sys/arch/cpu.h` gives the arm64 TLS and relax
primitives ({need}`ARC_BOOT_0001`, {need}`SWR_BOOT_0004`,
{need}`SWR_BOOT_0005`).
```

```{icd} Kernel console backend interface
:id: ICD_BOOT_0003
:status: active
:refines: ARC_BOOT_0001
:satisfies: SWR_BOOT_0006

`kernel/include/kernel/console.h` gives the `console_backend_t` interface with
`init`, `putc`, `write`, and `write_raw` operations and the compile-time
`MICROKERNEL_CONSOLE_BACKEND` selection. `kernel/lib/console.c` binds the
selected backend to the `arch_console_*` HAL entry points. Each
`cmake/arch/<arch>.cmake` sets the backend symbol ({need}`ARC_BOOT_0001`,
{need}`SWR_BOOT_0006`).
```
