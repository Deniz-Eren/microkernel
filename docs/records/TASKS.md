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

```{needtable} All tasks
:types: task
:filter: docname == 'records/TASKS'
:columns: id; title; status; traces as "Traces to"; traces_back as "Traced by"
```

### TSK_0244 — Add arm64 DTB RAM discovery, PMM, and kernel heap

```{task} Add arm64 DTB RAM discovery, PMM, and kernel heap
:id: TSK_0244
:status: open
:traces: ADR_0024, WDR_0011, SYS_BOOT_0001, SYS_MEM_0001

Parse the DTB `/memory` node and reserved ranges in `kernel/arch/arm64/` to
supply physical RAM to `kernel/core/pmm.c`. Compile `kernel/core/pmm.c` and
`kernel/core/kheap.c` in `cmake/arch/arm64.cmake`. Use skill `arm64-bcm2711-hw`
to examine BCM2711 RAM limits and MMIO windows, and start `--audit-repo`. Add
QEMU `-M raspi4b` tests (`boot.arm64`) for DTB discovery, 4 KiB frames, and
`kheap` ({need}`ADR_0024`, {need}`WDR_0011`, {need}`SYS_BOOT_0001`,
{need}`SYS_MEM_0001`).
```

### TSK_0247 — Add arm64 4 KiB VMSAv8-64 W^X VMM and higher-half tables

```{task} Add arm64 4 KiB VMSAv8-64 W^X VMM and higher-half tables
:id: TSK_0247
:status: open
:traces: ADR_0024, WDR_0011, SYS_MEM_0001

Isolate page-table bits behind the VMM HAL and add 4 KiB `VMSAv8-64` L0 to L3
tables for `arm64`. Map the kernel and HHDM in `TTBR1_EL1` and user space in
`TTBR0_EL1` with `MAIR_EL1`, `Device-nGnRnE`, and W^X (`PXN`, `UXN`, `AP`). Add
`TTBR0_EL1` lifecycle, `TLBI` invalidation, and `ESR_EL1`/`FAR_EL1` COW
data-abort logic. Use skill `arm64-bcm2711-hw` (`ARM_ARM` D5) to examine
`TCR_EL1`, `MAIR_EL1`, descriptors, and barriers, and start `--audit-repo`. Add
QEMU `-M raspi4b` tests for higher-half boot, W^X maps, `TTBR0_EL1`, and COW
faults ({need}`ADR_0024`, {need}`WDR_0011`, {need}`SYS_MEM_0001`).
```

### TSK_0248 — Add arm64 trapframe, context switch, NEON/FP, and scheduler

```{task} Add arm64 trapframe, context switch, NEON/FP, and scheduler
:id: TSK_0248
:status: open
:traces: ADR_0024, WDR_0011, SYS_PROC_0001

Add `kernel/arch/arm64/arch_trapframe.h`, full register save in `vectors.S`, and
callee-saved context switch code in `switch.S`. Add `TPIDR_EL1` CPU state,
`TPIDR_EL0` TLS switch code, `CPACR_EL1` NEON/FP save/restore, and
`arch_entropy_hw_sample`. Compile `kernel/core/sched.c`, `time.c`, and
`entropy.c` with Generic Timer (`CNTP_*_EL0`, PPI `30`) ticks. Use skill
`arm64-bcm2711-hw` (`ARM_ARM` D1/D11, `AAPCS64`) to examine vectors, alignment,
and timers, and start `--audit-repo`. Add QEMU `-M raspi4b` tests for
preemption, `sched_yield`, monotonic time, and NEON/FP isolation
({need}`ADR_0024`, {need}`WDR_0011`, {need}`SYS_PROC_0001`).
```

### TSK_0249 — Add arm64 synchronous IPC, scatter-gather, and futexes

```{task} Add arm64 synchronous IPC, scatter-gather, and futexes
:id: TSK_0249
:status: open
:traces: ADR_0024, WDR_0011, SYS_IPC_0001

Compile `kernel/core/ipc.c` and connect futex wait and wake paths to the `arm64`
scheduler and user-copy helpers. Add `MsgSend`, `MsgReceive`, `MsgReply`,
scatter-gather IOV copy, priority inheritance, and pulse wakeups on `arm64`. Use
skill `arm64-bcm2711-hw` (`ARM_ARM`) to examine `dmb ish` barriers, atomic
sequence rules, and exceptions, and start `--audit-repo`. Add QEMU `-M raspi4b`
tests for synchronous IPC, scatter-gather IOVs, pulses, and futex wakeups
({need}`ADR_0024`, {need}`WDR_0011`, {need}`SYS_IPC_0001`).
```

### TSK_0250 — Add arm64 EL0 entry, svc #0 syscalls, and ELF64 loader

```{task} Add arm64 EL0 entry, svc #0 syscalls, and ELF64 loader
:id: TSK_0250
:status: open
:traces: ADR_0024, WDR_0011, SYS_BOOT_0001, SYS_PROC_0001

Add `Lower EL AArch64` sync and IRQ vectors in `vectors.S` and dispatch
`ESR_EL1` `EC == 0x15` (`svc #0`). Parse DTB `/chosen` initrd (`boot.tar`) and
compile `ustar.c`, `elf.c` (`EM_AARCH64`), `syscall.c`, and `proc.c`. Use skill
`arm64-bcm2711-hw` (`ARM_ARM` D1, `AAPCS64`, `AAELF64`) to examine `EL0t`, `svc
#0`, and alignment, and start `--audit-repo`. Add QEMU `-M raspi4b` tests for a
static `EL0` binary from `boot.tar` ({need}`ADR_0024`, {need}`WDR_0011`,
{need}`SYS_BOOT_0001`, {need}`SYS_PROC_0001`).
```

### TSK_0251 — Add arm64 libc runtime (crt0, setjmp, fenv, and libc.a)

```{task} Add arm64 libc runtime (crt0, setjmp, fenv, and libc.a)
:id: TSK_0251
:status: open
:traces: ADR_0024, WDR_0011, SYS_LIBC_0001

Add `libc/arch/arm64/crt0.S` (`_start` and `__sigreturn_trampoline`),
`setjmp.S`, `fenv.c` (`FPCR`/`FPSR`), `user.ld`, and `user-dyn.ld`. Turn on
static `libc.a` builds in `cmake/arch/arm64.cmake` and `CMakeLists.txt`. Use
skill `arm64-bcm2711-hw` (`AAPCS64`, `AAELF64`) to examine registers, `"+r"`
syscall assembly, and alignment, and start `--audit-repo`. Add QEMU `-M raspi4b`
tests (`heaptest`, `mathtest`, `simdtest`) with NEON/FP checks
({need}`ADR_0024`, {need}`WDR_0011`, {need}`SYS_LIBC_0001`).
```

### TSK_0254 — Add arm64 Ring 3 IRQ/MMIO/DMA, PL011 ttyserv, rtcdrv, and servers

```{task} Add arm64 Ring 3 IRQ/MMIO/DMA, PL011 ttyserv, rtcdrv, and servers
:id: TSK_0254
:status: open
:traces: ADR_0024, WDR_0011, SYS_IPC_0001, SYS_BOOT_0001

Connect `kernel/core/intr.c` to GIC-400 SPIs (`INTID = 32 + SPI`),
`CAP_SYS_INTR`, `SYS_VM_MAP_MMIO`, and `SYS_DMA_ALLOC` on `arm64`. Add
`servers/ttyserv/arch/arm64/uart_pl011.c` and `servers/rtcdrv/arch/arm64/`, and
build `sysproc`, `vfsserv`, `pipeserv`, `sockserv`, `ipcserv`, and `usbserv`
under `CNV_0007`. Use skill `arm64-bcm2711-hw` (`GICV2_ARCH`, `GIC400_TRM`,
`PL011_TRM`, `BCM2711_PERIPH`) to examine SPIs and registers, and start
`--audit-repo`. Add QEMU `-M raspi4b` tests for `drvtest`, `vfstest`, `ttytest`,
`socktest`, `ipccli`, and `usbtest` ({need}`ADR_0024`, {need}`WDR_0011`,
{need}`SYS_IPC_0001`, {need}`SYS_BOOT_0001`).
```

### TSK_0252 — Add arm64 fork, execve, COW, signals, SHM, and pthreads

```{task} Add arm64 fork, execve, COW, signals, SHM, and pthreads
:id: TSK_0252
:status: open
:traces: ADR_0024, WDR_0011, SYS_PROC_0001, SYS_SIG_0001, SYS_MEM_0001

Connect `kernel/core/signal.c`, `kernel/core/shm.c`, `fork` COW, `execve`,
`aio`, cancellation, timers, and `pthreads` (`TPIDR_EL0`) on `arm64`. Keep
`SYS_VM_MAP`, `SYS_VM_UNMAP`, `SYS_VM_PROTECT`, and `SYS_SHM_OP` operational
with `VMSAv8-64` W^X tables. Use skill `arm64-bcm2711-hw` (`ARM_ARM` D1/D5,
`AAPCS64`) to examine signal stacks and TLB barriers, and start `--audit-repo`.
Add QEMU `-M raspi4b` tests for `proctest`, `sigtest`, `shmtest`, `pthreadtest`,
and `forkpipetest`. Also start `timetest`, `aiotest`, `canceltest`, `stdiotest`,
and `libctest` ({need}`ADR_0024`, {need}`WDR_0011`, {need}`SYS_PROC_0001`,
{need}`SYS_SIG_0001`, {need}`SYS_MEM_0001`).
```

### TSK_0253 — Add arm64 dynamic linker (ld.so), libc.so, and dlfcn

```{task} Add arm64 dynamic linker (ld.so), libc.so, and dlfcn
:id: TSK_0253
:status: open
:traces: ADR_0024, WDR_0011, SYS_LIBC_0001, SYS_PROC_0001

Add `EM_AARCH64` (`183`) and AArch64 relocations (`R_AARCH64_NONE`,
`R_AARCH64_ABS64`, `R_AARCH64_GLOB_DAT`, `R_AARCH64_JUMP_SLOT`,
`R_AARCH64_RELATIVE`) in `ldso.c` and `dlfcn.c`. Build `build/arm64/ld.so`,
`build/arm64/libc.so`, `ldd`, and `ldconfig` in `CMakeLists.txt`. Use skill
`arm64-bcm2711-hw` (`AAELF64`, `AAPCS64`, `ARM_ARM`) to examine relocations and
`ic ivau` barriers, and start `--audit-repo`. Add QEMU `-M raspi4b` tests with
`dlsoctest`, `dynlibctest`, and `lddtest` ({need}`ADR_0024`, {need}`WDR_0011`,
{need}`SYS_LIBC_0001`, {need}`SYS_PROC_0001`).
```

### TSK_0258 — Enable arm64 Ring 3 sh and dynamically linked bin/ utilities

```{task} Enable arm64 Ring 3 sh and dynamically linked bin/ utilities
:id: TSK_0258
:status: open
:traces: ADR_0024, WDR_0011, SYS_LIBC_0001, SYS_PROC_0001

Set `MICROKERNEL_USERLAND_SUPPORTED ON` in `cmake/arch/arm64.cmake` and compile
`sh` and all `bin/` utilities dynamically against `libc.so` for `arm64`.
Assemble `build/arm64/boot.tar` with `ld.so`, `libc.so`, servers, `sh`, and
utilities. Use skill `arm64-bcm2711-hw` (`AAPCS64`, `AAELF64`) to examine ELF
headers and dynamic ABI, and start `--audit-repo`. Add QEMU `-M raspi4b` tests
(`shtest`, `utilstest`, `jobtest`, `stresstest`) ({need}`ADR_0024`,
{need}`WDR_0011`, {need}`SYS_LIBC_0001`, {need}`SYS_PROC_0001`).
```

### TSK_0255 — Add arm64 SMP secondary core startup and GIC-400 SGI IPIs

```{task} Add arm64 SMP secondary core startup and GIC-400 SGI IPIs
:id: TSK_0255
:status: open
:traces: ADR_0024, WDR_0011, SYS_PROC_0001, SYS_MEM_0001

Release secondary Cortex-A72 cores in `kernel/arch/arm64/` and initialize
per-core EL1 MMU, `VBAR_EL1`, `GICC`, and Generic Timer state. Add GIC-400 SGI
IPIs (`GICD_SGIR`) for reschedule and TLB shootdowns, and compile
`kernel/core/smp.c`. Use skill `arm64-bcm2711-hw` (`ARM_ARM`, `GICV2_ARCH`,
`GIC400_TRM`, `BCM2711_PERIPH`) to examine `MPIDR_EL1` and `GICD_SGIR`, and
start `--audit-repo`. Add 4-core QEMU `-M raspi4b` tests (`smptest` and
`proc.smp_cores` CTest) ({need}`ADR_0024`, {need}`WDR_0011`,
{need}`SYS_PROC_0001`, {need}`SYS_MEM_0001`).
```

### TSK_0256 — Add arm64 Ring 3 BCM2711 EMMC2/SDHCI blkdrv and ext2 persistence

```{task} Add arm64 Ring 3 BCM2711 EMMC2/SDHCI blkdrv and ext2 persistence
:id: TSK_0256
:status: open
:traces: ADR_0024, WDR_0011, SYS_IPC_0001, SYS_BOOT_0001

Add a Ring 3 BCM2711 EMMC2/SDHCI backend in `servers/blkdrv/` (`/dev/blk`) over
`SYS_VM_MAP_MMIO`, `SYS_DMA_ALLOC`, and GIC-400 SPIs under `CNV_0007`. Mount the
writable `ext2` filesystem on `/mnt` in `vfsserv` on `arm64`. Use skill
`arm64-bcm2711-hw` (`BCM2711_PERIPH`, `GIC400_TRM`, `ARM_ARM`) to examine
EMMC2/SDHCI MMIO, DMA, and SPIs, and start `--audit-repo`. Add QEMU `-M raspi4b`
(`-drive if=sd`) tests (`blktest`, `ext2test`, `ipc.blk_persist`,
`ipc.vfs_persist`) ({need}`ADR_0024`, {need}`WDR_0011`, {need}`SYS_IPC_0001`,
{need}`SYS_BOOT_0001`).
```

### TSK_0257 — Add arm64 Ring 3 netserv loopback and QEMU network transport

```{task} Add arm64 Ring 3 netserv loopback and QEMU network transport
:id: TSK_0257
:status: open
:traces: ADR_0024, WDR_0011, SYS_IPC_0001, SYS_LIBC_0001

Build Ring 3 `servers/netserv/` (`/dev/net`) with TCP/IP and loopback for
`arm64` under `CNV_0007`. Add an `arm64` QEMU network NIC transport (DWC2
`usb-net` on `raspi4b` or PCIe `virtio-net` on `virt`) for host-to-guest TCP.
Use skill `arm64-bcm2711-hw` (`BCM2711_PERIPH`, `GIC400_TRM`, `ARM_ARM`) to
examine MMIO, DMA, and interrupt rules, and start `--audit-repo`. Add QEMU tests
(`nettest` on `-M raspi4b` and `ipc.net_hostfwd` CTest) ({need}`ADR_0024`,
{need}`WDR_0011`, {need}`SYS_IPC_0001`, {need}`SYS_LIBC_0001`).
```

### TSK_0259 — Cross-compile zlib and OpenSSL shared libraries for arm64

```{task} Cross-compile zlib and OpenSSL shared libraries for arm64
:id: TSK_0259
:status: open
:traces: ADR_0024, WDR_0011, WDR_0012, SYS_LIBC_0001

Extend `cmake/zlib.cmake`, `cmake/openssl.cmake`, `cmake/openssl_target.conf`,
and `cmake/build_openssl.sh` to build `libz.so.1`, `libcrypto.so.3`, and
`libssl.so.3` for `arm64`. Install shared libraries into `build/arm64/sysroot/`
and `build/arm64/boot.tar`. Use skill `arm64-bcm2711-hw` (`AAPCS64`, `AAELF64`)
to examine AArch64 target triples and shared ELF ABI, and start `--audit-repo`.
Add QEMU `-M raspi4b` tests (`zlibtest`, `openssltest`) and `llvm-readelf`
checks ({need}`ADR_0024`, {need}`WDR_0011`, {need}`WDR_0012`,
{need}`SYS_LIBC_0001`).
```

### TSK_0260 — Cross-compile tzcode and tar (bsdtar) for arm64

```{task} Cross-compile tzcode and tar (bsdtar) for arm64
:id: TSK_0260
:status: open
:traces: ADR_0024, WDR_0011, WDR_0012, SYS_LIBC_0001

Extend `cmake/tzcode.cmake` and `cmake/tar.cmake` to build `zic`, `zdump`,
`tzselect`, zoneinfo data, and `tar` (`bsdtar`) dynamically for `arm64`. Install
all outputs into `build/arm64/sysroot/` and `build/arm64/boot.tar`. Use skill
`arm64-bcm2711-hw` (`AAPCS64`, `AAELF64`) to examine `PT_INTERP` and `DT_NEEDED`
ABI, and start `--audit-repo`. Add QEMU `-M raspi4b` tests (`tztest`, `tartest`)
and `libc.tzcode` and `libc.tar` CTests ({need}`ADR_0024`, {need}`WDR_0011`,
{need}`WDR_0012`, {need}`SYS_LIBC_0001`).
```

### TSK_0261 — Cross-compile OpenSSH (sshd and ssh-keygen) for arm64

```{task} Cross-compile OpenSSH (sshd and ssh-keygen) for arm64
:id: TSK_0261
:status: open
:traces: ADR_0024, WDR_0011, WDR_0012, SYS_LIBC_0001, SYS_IPC_0001

Extend `cmake/openssh.cmake` to cross-compile `sshd` and `ssh-keygen`
dynamically against `libc.so`, `libcrypto.so.3`, and `libz.so.1` for `arm64`.
Install `sshd` and `ssh-keygen` into `build/arm64/sysroot/` and
`build/arm64/boot.tar`. Use skill `arm64-bcm2711-hw` (`AAPCS64`, `AAELF64`) to
examine dynamic ELF ABI and runtime alignment, and start `--audit-repo`. Add
QEMU tests (`ssh-keygen` on `-M raspi4b` and `ipc.sshd_e2e` over `netserv` and
PTYs) ({need}`ADR_0024`, {need}`WDR_0011`, {need}`WDR_0012`,
{need}`SYS_LIBC_0001`, {need}`SYS_IPC_0001`).
```

### TSK_0262 — Enable full arm64 QEMU CTest, POSIX gates, and coverage parity

```{task} Enable full arm64 QEMU CTest, POSIX gates, and coverage parity
:id: TSK_0262
:status: open
:traces: ADR_0024, WDR_0011, SYS_BOOT_0001, SYS_MEM_0001, SYS_PROC_0001,
    SYS_IPC_0001, SYS_LIBC_0001, SYS_SIG_0001

Turn on all `arm64` CTests in `CMakeLists.txt` (`posix.*`, `boot.*`, `ipc.*`,
`proc.*`, `libc.*`) and `tests/test_runner.py` to match `x86-64`. Extend
`./scripts/env.sh --arch arm64 coverage` to collect Ring 3 and Ring 0 coverage
in QEMU `-M raspi4b`. Use skill `arm64-bcm2711-hw` and make sure
`validate_skill.py --audit-repo` succeeds across the full `arm64` tree. Add full
`arm64` QEMU tests to `./scripts/build-agent.sh` with zero faults
({need}`ADR_0024`, {need}`WDR_0011`, {need}`SYS_BOOT_0001`,
{need}`SYS_MEM_0001`, {need}`SYS_PROC_0001`, {need}`SYS_IPC_0001`,
{need}`SYS_LIBC_0001`, {need}`SYS_SIG_0001`).
```

### TSK_0245 — Arm BCM2711 hardware watchdog in arm64 `_start`

```{task} Arm BCM2711 hardware watchdog in arm64 _start (extends TSK_0068)
:id: TSK_0245
:status: open
:traces: ADR_0024, WDR_0011, SWR_BOOT_0007, SYS_BOOT_0001

Extend `TSK_0068` (`kernel/arch/arm64/`) to arm the BCM2711 PM hardware watchdog
(`PM_BASE = 0xFE100000`, `PM_RSTC = 0xFE10001C`, `PM_WDOG = 0xFE100024`) in the
first instructions of `_start`. Arm it before MMU setup, privilege-level drop,
or peripheral init. Map `0xFE100000` as `Device-nGnRnE` once the MMU is active.
Expose `watchdog::kick(seconds)` and `watchdog::reboot_now()` helpers and verify
safe execution under QEMU `-M raspi4b` with `-no-reboot` ({need}`ADR_0024`,
{need}`WDR_0011`, {need}`SWR_BOOT_0007`, {need}`SYS_BOOT_0001`).
```

### TSK_0246 — Add watchdog and uhubctl reboot backends to `tools/hil/`

```{task} Add watchdog and uhubctl reboot backends to tools/hil/ (TSK_0071)
:id: TSK_0246
:status: open
:traces: WDR_0011, ADR_0061, SWR_BOOT_0008

Extend `TSK_0071` (`tools/hil/`) to support both pluggable HIL reboot backends:
target hardware watchdog self-reset (`reboot_mode: watchdog`) and host USB
`VBUS` power cycling (`reboot_mode: uhubctl`, toggling both USB 2.0 and USB 3.0
companion hubs on dual-tier hubs). Set `reboot_mode: watchdog` as the active
configuration in `boards/rpi400.yaml` with `uhubctl` settings documented as an
optional alternative. Cover both reboot modes in `tests/hil/test_hil.py`
({need}`WDR_0011`, {need}`ADR_0061`, {need}`SWR_BOOT_0008`).
```

### TSK_0072 — Do one-time Pi 400 setup through SSH

```{task} Do one-time Pi 400 setup through SSH
:id: TSK_0072
:status: open
:traces: WDR_0011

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
:traces: ADR_0061, WDR_0011

Verify DWC2 peripheral `EP0` enumeration on the physical Pi 400 through
`tools/hil/` (`dmesg` PHY handshake, `usbmon` `SETUP` capture, `lsusb -v`
`bcdDevice` and string breadcrumbs). Pass all four manual exit-gate checks
before enabling unattended `TSK_0074` runs. Gate 1 uploads a minimal test image
over the single USB-C cable, captures its banner on `/dev/ttyACM0`, and observes
clean disconnect on `watchdog::reboot_now()`. Gate 2 confirms `0a5c:2711`
reappears automatically in `lsusb` without touching the USB-C cable. Gate 3
uploads an infinite-loop hang image with no watchdog kick and confirms reset to
`0a5c:2711` within the approximate 10-second `_start` window. Gate 4 executes
two consecutive CLI `tools/hil` runs back to back and returns the Pi 400 to
`0a5c:2711` without physical intervention ({need}`ADR_0061`, {need}`WDR_0011`).
```

### TSK_0074 — Autonomous driver development over single-cable USB-C HIL

```{task} Autonomous driver development over single-cable USB-C HIL loop
:id: TSK_0074
:status: open
:traces: ADR_0061, WDR_0011, ADR_0024

After `TSK_0073` exit gates pass, run unattended bare-metal hardware driver
development over the verified single-cable USB-C `/dev/ttyACM0` console and
BCM2711 hardware watchdog reset loop (`reboot_mode: watchdog`). Develop and test
the VideoCore Mailbox HDMI framebuffer, the PCIe root complex, and the VL805
xHCI host controller ({need}`ADR_0061`, {need}`WDR_0011`, {need}`ADR_0024`).
```

### TSK_0079 — Add `.` and do tests (POSIX.1-2024)

```{task} Add . and do tests (POSIX.1-2024)
:id: TSK_0079
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `.` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/dot.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0080 — Add `:` and do tests (POSIX.1-2024)

```{task} Add : and do tests (POSIX.1-2024)
:id: TSK_0080
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `:` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/colon.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0081 — Add `admin` and do tests (POSIX.1-2024)

```{task} Add admin and do tests (POSIX.1-2024)
:id: TSK_0081
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `admin` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/admin.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
```

### TSK_0082 — Add `alias` and do tests (POSIX.1-2024)

```{task} Add alias and do tests (POSIX.1-2024)
:id: TSK_0082
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `alias` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/alias.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0083 — Add `ar` and do tests (POSIX.1-2024)

```{task} Add ar and do tests (POSIX.1-2024)
:id: TSK_0083
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `ar` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/ar.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the SD option
group, put it behind the feature macro.
```

### TSK_0084 — Add `asa` and do tests (POSIX.1-2024)

```{task} Add asa and do tests (POSIX.1-2024)
:id: TSK_0084
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `asa` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/asa.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the FR option
group, put it behind the feature macro.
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
```

### TSK_0086 — Add `awk` and do tests (POSIX.1-2024)

```{task} Add awk and do tests (POSIX.1-2024)
:id: TSK_0086
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `awk` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/awk.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0087 — Add `basename` and do tests (POSIX.1-2024)

```{task} Add basename and do tests (POSIX.1-2024)
:id: TSK_0087
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `basename` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/basename.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0091 — Add `c17` and do tests (POSIX.1-2024)

```{task} Add c17 and do tests (POSIX.1-2024)
:id: TSK_0091
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `c17` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/c17.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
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
```

### TSK_0093 — Add `cat` and do tests (POSIX.1-2024)

```{task} Add cat and do tests (POSIX.1-2024)
:id: TSK_0093
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `cat` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cat.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0095 — Add `cflow` and do tests (POSIX.1-2024)

```{task} Add cflow and do tests (POSIX.1-2024)
:id: TSK_0095
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `cflow` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cflow.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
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
```

### TSK_0099 — Add `cksum` and do tests (POSIX.1-2024)

```{task} Add cksum and do tests (POSIX.1-2024)
:id: TSK_0099
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `cksum` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cksum.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0100 — Add `cmp` and do tests (POSIX.1-2024)

```{task} Add cmp and do tests (POSIX.1-2024)
:id: TSK_0100
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `cmp` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cmp.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0101 — Add `comm` and do tests (POSIX.1-2024)

```{task} Add comm and do tests (POSIX.1-2024)
:id: TSK_0101
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `comm` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/comm.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0108 — Add `cut` and do tests (POSIX.1-2024)

```{task} Add cut and do tests (POSIX.1-2024)
:id: TSK_0108
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `cut` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cut.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0109 — Add `cxref` and do tests (POSIX.1-2024)

```{task} Add cxref and do tests (POSIX.1-2024)
:id: TSK_0109
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `cxref` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cxref.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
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
```

### TSK_0112 — Add `delta` and do tests (POSIX.1-2024)

```{task} Add delta and do tests (POSIX.1-2024)
:id: TSK_0112
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `delta` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/delta.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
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
```

### TSK_0115 — Add `dirname` and do tests (POSIX.1-2024)

```{task} Add dirname and do tests (POSIX.1-2024)
:id: TSK_0115
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `dirname` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/dirname.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0119 — Add `env` and do tests (POSIX.1-2024)

```{task} Add env and do tests (POSIX.1-2024)
:id: TSK_0119
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `env` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/env.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0121 — Add `expand` and do tests (POSIX.1-2024)

```{task} Add expand and do tests (POSIX.1-2024)
:id: TSK_0121
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `expand` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/expand.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0123 — Add `false` and do tests (POSIX.1-2024)

```{task} Add false and do tests (POSIX.1-2024)
:id: TSK_0123
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `false` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/false.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0131 — Add `get` and do tests (POSIX.1-2024)

```{task} Add get and do tests (POSIX.1-2024)
:id: TSK_0131
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `get` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/get.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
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
```

### TSK_0137 — Add `head` and do tests (POSIX.1-2024)

```{task} Add head and do tests (POSIX.1-2024)
:id: TSK_0137
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `head` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/head.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0145 — Add `lex` and do tests (POSIX.1-2024)

```{task} Add lex and do tests (POSIX.1-2024)
:id: TSK_0145
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `lex` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/lex.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the CD option
group, put it behind the feature macro.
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
```

### TSK_0151 — Add `logname` and do tests (POSIX.1-2024)

```{task} Add logname and do tests (POSIX.1-2024)
:id: TSK_0151
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `logname` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/logname.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0156 — Add `make` and do tests (POSIX.1-2024)

```{task} Add make and do tests (POSIX.1-2024)
:id: TSK_0156
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `make` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/make.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the SD option
group, put it behind the feature macro.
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
```

### TSK_0159 — Add `mkdir` and do tests (POSIX.1-2024)

```{task} Add mkdir and do tests (POSIX.1-2024)
:id: TSK_0159
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `mkdir` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/mkdir.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0160 — Add `mkfifo` and do tests (POSIX.1-2024)

```{task} Add mkfifo and do tests (POSIX.1-2024)
:id: TSK_0160
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `mkfifo` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/mkfifo.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0168 — Add `nm` and do tests (POSIX.1-2024)

```{task} Add nm and do tests (POSIX.1-2024)
:id: TSK_0168
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `nm` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/nm.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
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
```

### TSK_0171 — Add `paste` and do tests (POSIX.1-2024)

```{task} Add paste and do tests (POSIX.1-2024)
:id: TSK_0171
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `paste` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/paste.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0173 — Add `pathchk` and do tests (POSIX.1-2024)

```{task} Add pathchk and do tests (POSIX.1-2024)
:id: TSK_0173
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `pathchk` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/pathchk.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0177 — Add `prs` and do tests (POSIX.1-2024)

```{task} Add prs and do tests (POSIX.1-2024)
:id: TSK_0177
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `prs` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/prs.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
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
```

### TSK_0181 — Add `readlink` and do tests (POSIX.1-2024)

```{task} Add readlink and do tests (POSIX.1-2024)
:id: TSK_0181
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `readlink` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/readlink.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0182 — Add `realpath` and do tests (POSIX.1-2024)

```{task} Add realpath and do tests (POSIX.1-2024)
:id: TSK_0182
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `realpath` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/realpath.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0185 — Add `rmdel` and do tests (POSIX.1-2024)

```{task} Add rmdel and do tests (POSIX.1-2024)
:id: TSK_0185
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `rmdel` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/rmdel.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
```

### TSK_0186 — Add `rmdir` and do tests (POSIX.1-2024)

```{task} Add rmdir and do tests (POSIX.1-2024)
:id: TSK_0186
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `rmdir` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/rmdir.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0187 — Add `sact` and do tests (POSIX.1-2024)

```{task} Add sact and do tests (POSIX.1-2024)
:id: TSK_0187
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `sact` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/sact.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
```

### TSK_0188 — Add `sccs` and do tests (POSIX.1-2024)

```{task} Add sccs and do tests (POSIX.1-2024)
:id: TSK_0188
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `sccs` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/sccs.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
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
```

### TSK_0191 — Add `sleep` and do tests (POSIX.1-2024)

```{task} Add sleep and do tests (POSIX.1-2024)
:id: TSK_0191
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `sleep` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/sleep.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0193 — Add `split` and do tests (POSIX.1-2024)

```{task} Add split and do tests (POSIX.1-2024)
:id: TSK_0193
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `split` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/split.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0195 — Add `strip` and do tests (POSIX.1-2024)

```{task} Add strip and do tests (POSIX.1-2024)
:id: TSK_0195
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `strip` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/strip.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the SD option
group, put it behind the feature macro.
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
```

### TSK_0198 — Add `tail` and do tests (POSIX.1-2024)

```{task} Add tail and do tests (POSIX.1-2024)
:id: TSK_0198
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `tail` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/tail.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0199 — Add `talk` and do tests (POSIX.1-2024)

```{task} Add talk and do tests (POSIX.1-2024)
:id: TSK_0199
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `talk` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/talk.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UP option
group, put it behind the feature macro.
```

### TSK_0200 — Add `tee` and do tests (POSIX.1-2024)

```{task} Add tee and do tests (POSIX.1-2024)
:id: TSK_0200
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `tee` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/tee.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0206 — Add `tr` and do tests (POSIX.1-2024)

```{task} Add tr and do tests (POSIX.1-2024)
:id: TSK_0206
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `tr` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/tr.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0207 — Add `true` and do tests (POSIX.1-2024)

```{task} Add true and do tests (POSIX.1-2024)
:id: TSK_0207
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `true` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/true.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0208 — Add `tsort` and do tests (POSIX.1-2024)

```{task} Add tsort and do tests (POSIX.1-2024)
:id: TSK_0208
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `tsort` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/tsort.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0209 — Add `tty` and do tests (POSIX.1-2024)

```{task} Add tty and do tests (POSIX.1-2024)
:id: TSK_0209
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `tty` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/tty.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0214 — Add `uname` and do tests (POSIX.1-2024)

```{task} Add uname and do tests (POSIX.1-2024)
:id: TSK_0214
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `uname` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uname.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0216 — Add `unexpand` and do tests (POSIX.1-2024)

```{task} Add unexpand and do tests (POSIX.1-2024)
:id: TSK_0216
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `unexpand` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/unexpand.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0217 — Add `unget` and do tests (POSIX.1-2024)

```{task} Add unget and do tests (POSIX.1-2024)
:id: TSK_0217
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `unget` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/unget.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
```

### TSK_0218 — Add `uniq` and do tests (POSIX.1-2024)

```{task} Add uniq and do tests (POSIX.1-2024)
:id: TSK_0218
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `uniq` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uniq.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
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
```

### TSK_0220 — Add `uucp` and do tests (POSIX.1-2024)

```{task} Add uucp and do tests (POSIX.1-2024)
:id: TSK_0220
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `uucp` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uucp.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UU option
group, put it behind the feature macro.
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
```

### TSK_0223 — Add `uustat` and do tests (POSIX.1-2024)

```{task} Add uustat and do tests (POSIX.1-2024)
:id: TSK_0223
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `uustat` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uustat.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UU option
group, put it behind the feature macro.
```

### TSK_0224 — Add `uux` and do tests (POSIX.1-2024)

```{task} Add uux and do tests (POSIX.1-2024)
:id: TSK_0224
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `uux` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uux.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UU option
group, put it behind the feature macro.
```

### TSK_0225 — Add `val` and do tests (POSIX.1-2024)

```{task} Add val and do tests (POSIX.1-2024)
:id: TSK_0225
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `val` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/val.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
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
```

### TSK_0228 — Add `wc` and do tests (POSIX.1-2024)

```{task} Add wc and do tests (POSIX.1-2024)
:id: TSK_0228
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `wc` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/wc.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.
```

### TSK_0229 — Add `what` and do tests (POSIX.1-2024)

```{task} Add what and do tests (POSIX.1-2024)
:id: TSK_0229
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `what` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/what.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.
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
```

### TSK_0234 — Add `yacc` and do tests (POSIX.1-2024)

```{task} Add yacc and do tests (POSIX.1-2024)
:id: TSK_0234
:status: open
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `yacc` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/yacc.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the CD option
group, put it behind the feature macro.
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
```

### TSK_0236 — Harden the ttyserv line discipline for raw-mode timing

```{task} Harden the ttyserv line discipline for raw-mode timing
:id: TSK_0236
:status: open
:traces: ADR_0060, BDR_0003, SYS_IPC_0001

Enforce `VTIME` in raw-mode reads in ttyserv so a standalone `Esc` returns
within the configured timeout. Implement `IXON`, `IXOFF`, and `OXTABS` in the
byte path. Verify `ISIG`, `OPOST`, `ICRNL`, and `ONLCR` in raw and cbreak modes.
Add a CTest case that reads a bare `Esc` in raw mode. Then read an escape
sequence and check the returned byte counts.
```

### TSK_0237 — Add fsync to libc and verify ext2 flush on fsync

```{task} Add fsync to libc and verify ext2 flush on fsync
:id: TSK_0237
:status: open
:traces: ADR_0060, BDR_0003, SYS_LIBC_0001

Add `fsync` to `libc/src/vfs.c` and map it to the ext2 flush path. Verify that a
`write` to an ext2 file followed by `fsync` commits the data block and metadata
to disk. Add a CTest case that writes, syncs, and reads back the data after a
forced remount.
```

### TSK_0238 — Add wcwidth and wcswidth to libc for UTF-8 width

```{task} Add wcwidth and wcswidth to libc for UTF-8 width
:id: TSK_0238
:status: open
:traces: ADR_0060, BDR_0003, SYS_LIBC_0001

Add `wcwidth` and `wcswidth` to `libc` for UTF-8 width. Use a width table for
ASCII, box-drawing, and wide CJK glyphs. Return 0 for control and zero-width
characters. Add a CTest case that measures a box-drawing line and a CJK string.
```

### TSK_0239 — Ship a terminfo database and propagate $TERM over SSH

```{task} Ship a terminfo database and propagate $TERM over SSH
:id: TSK_0239
:status: open
:traces: ADR_0060, BDR_0003, ADR_0054, SYS_LIBC_0001

Add a `terminfo` database to the sysroot. Include `xterm`, `xterm-256color`,
`tmux-256color`, and `screen-256color`. Put the database at
`/usr/share/terminfo`. Verify that OpenSSH passes the client `$TERM` into the
session. Add a CTest case that opens a PTY and reads the active `TERM`.
```

### TSK_0240 — Build ncurses and Vim with CMake

```{task} Build ncurses and Vim with CMake
:id: TSK_0240
:status: open
:traces: WDR_0012, ADR_0060, BDR_0003, BDR_0004, ADR_0054, SYS_LIBC_0001

Add `cmake/ncurses.cmake` and `cmake/vim.cmake` to build `ncurses` and Vim for
Ring 3. Link Vim to `libc.so` and `libncurses` with
`--dynamic-linker=/boot/ld.so`. Install `/usr/bin/vim` and the `ncurses` library
into the sysroot and `boot.tar`. Do not keep upstream source in git. Record the
notices in `docs/THIRD-PARTY-NOTICES.md`.
```

### TSK_0241 — Build tmux with CMake and test PTY attach and detach

```{task} Build tmux with CMake and test PTY attach and detach
:id: TSK_0241
:status: open
:traces: WDR_0012, ADR_0060, BDR_0003, BDR_0004, ADR_0054, SYS_IPC_0001

Add `cmake/tmux.cmake` to download and build tmux for Ring 3. Link tmux to
`libc.so` and `libncurses` with `--dynamic-linker=/boot/ld.so`. Install
`/usr/bin/tmux` into the sysroot and `boot.tar`. Test attach and detach by
passing a PTY slave file descriptor over `SCM_RIGHTS`. Verify that the pane
stays alive after the master closes.
```

### TSK_0242 — Build Neovim with CMake and PUC Lua 5.1

```{task} Build Neovim with CMake and PUC Lua 5.1
:id: TSK_0242
:status: open
:traces: WDR_0012, ADR_0060, BDR_0003, BDR_0004, ADR_0054, SYS_LIBC_0001

Add `cmake/neovim.cmake` to download and build Neovim with PUC Lua 5.1 for Ring
3. Build `libuv` and `liblua` as CMake ports and link Neovim to them. Install
`/usr/bin/neovim` into the sysroot and `boot.tar`. Do not use LuaJIT because the
kernel rejects `WRITE|EXEC` pages. Record the notices in
`docs/THIRD-PARTY-NOTICES.md`.
```

### TSK_0243 — Verify Vim, tmux, and Neovim over SSH and nested PTYs

```{task} Verify Vim, tmux, and Neovim over SSH and nested PTYs
:id: TSK_0243
:status: open
:traces: WDR_0012, ADR_0060, BDR_0003, BDR_0004, SYS_IPC_0001

Run Vim, tmux, and Neovim in QEMU over SSH and a nested PTY. Check that SIGWINCH
delivers when the window size changes and that SIGHUP fires when the PTY master
closes. Verify that a tmux pane stays alive after detach. Add a CTest case that
starts a tmux session and reads the pane output.
```
