# Verification — BOOT

Domain `BOOT`: Verification items for kernel boot, platform tables, and PID 1
start.

```{ver} Test of higher-half boot and PID 1 start
:id: VER_BOOT_0001
:status: active
:tags: integration
:verifies: SYS_BOOT_0001, SWR_BOOT_0001, SWR_BOOT_0002

The QEMU test harness `tests/test_runner.py` makes sure that the kernel boots in
the higher half and initializes the PMM, VMM, and APIC. This test also makes
sure that the kernel gives `bootinfo` to PID 1 (`sysproc`) on entry into Ring 3
({need}`SYS_BOOT_0001`, {need}`SWR_BOOT_0001`, {need}`SWR_BOOT_0002`).
```

```{ver} Test of ACPI MADT scan, argument-configured drivers, and OPOST TX
:id: VER_BOOT_0002
:status: active
:tags: integration
:verifies: SWR_BOOT_0003

The QEMU test harness `tests/test_runner.py` makes sure that the kernel finds
`ACPI MADT` IOAPIC and ISO entries. This test also does a check of `ttyserv`
(`-p 0x3f8 -i 4`) with `OPOST` and `ECHO` TX control, and `rtcdrv` (`-p 0x70 -i
8`) ({need}`SWR_BOOT_0003`).
```

```{ver} Test of x86-64 HAL boundaries across build, QEMU, and header checks
:id: VER_BOOT_0003
:status: active
:tags: integration
:verifies: SWR_BOOT_0004

This test compiles the project with `-DMICROKERNEL_ARCH=x86-64` and starts
`tests/test_runner.py --arch x86-64`. CTest `posix.headers` and
`posix.symbol_diff` also do checks with `--target x86_64-unknown-none-elf`
({need}`SWR_BOOT_0004`).
```

```{ver} Test of x86-64-v3 boot, XSAVE/XRSTOR protection, and scalar Ring 0
:id: VER_BOOT_0004
:status: active
:tags: integration
:verifies: SWR_BOOT_0005

The QEMU test harness starts `tests/simdtest/arch/x86-64/test_simd.c` to do a
test of `AVX2`, `FMA`, `BMI1`, `BMI2`, and `boot_info_t` indicators. This test
makes sure that the kernel isolates `YMM` and `MXCSR` state across threads and
keeps it across `fork`. CTest `boot.x86_64_v3` (`tests/boot/test_x86_64_v3.py`)
does a check of older CPU boot stop, scalar Ring 0 code, and Ring 3 `AVX2` and
`FMA` instructions ({need}`SWR_BOOT_0005`).
```

```{ver} Test of arm64 raspi4b boot and PL011 serial output
:id: VER_BOOT_0005
:status: active
:tags: integration
:verifies: SWR_BOOT_0006

CTest `boot.arm64` (`tests/test_runner.py --arch arm64`) converts the arm64
kernel to a raw `kernel8.img`, builds a device tree blob, and boots both in QEMU
`-M raspi4b` over `-serial stdio`. It matches the boot banner and the PL011
console marker on the serial line and fails on kernel faults or timeouts
({need}`SWR_BOOT_0006`).
```

```{ver} Test of the arm64 EL1 boot, MMU, GIC-400, and timer tick
:id: VER_BOOT_0006
:status: active
:tags: integration
:verifies: SWR_BOOT_0007, SWR_MEM_0007, SWR_IPC_0017

CTest `boot.arm64` (`tests/test_runner.py --arch arm64`) boots the arm64 kernel
in QEMU `-M raspi4b` over `-serial stdio`. It matches the armed PM watchdog
marker, the IPC channel round trip, the third timer tick, and the final serial
marker. It fails on kernel faults or timeouts ({need}`SWR_BOOT_0007`).
```

```{ver} Test of the host HIL runner with fake hardware backends
:id: VER_BOOT_0007
:status: active
:tags: integration
:verifies: SWR_BOOT_0008

CTest `hil.runner` (`tests/hil/test_hil.py`) loads `boards/rpi400.yaml` and
validates the configuration rules for both `watchdog` and `uhubctl` reboot
modes. Fake backends record the reboot (`watchdog` or `uhubctl`) and `rpiboot`
operations, and canned outputs drive the `dmesg`, `usbmon`, `lsusb -v`, and
console collectors. The test checks the boot package assembly, the milestone
evaluation, the failure reports, and the `tools/hil/hil.py` exit codes
({need}`SWR_BOOT_0008`).
```

```{ver} Test of arm64 DTB RAM discovery, PMM frames, and kernel heap
:id: VER_BOOT_0008
:status: active
:tags: integration
:verifies: SWR_BOOT_0009, SWR_MEM_0008

CTest `boot.arm64` (`tests/test_runner.py --arch arm64`) boots `kernel-test.elf`
(`kernel-test.img`) and a device tree blob in QEMU `-M raspi4b`. It verifies DTB
RAM and initrd discovery plus higher-half W^X PTE maps
(`tests/kernel/arch/arm64/`). Ring 3 `proctest`
(`tests/proctest/test_pmm_kheap.c`) verifies direct PMM frame reclamation, COW
refcounts, and `kheap` reuse ({need}`SWR_BOOT_0009`, {need}`SWR_MEM_0008`).
```

```{ver} Test of the static arm64 libc runtime and Ring 3 tests in QEMU
:id: VER_BOOT_0009
:status: active
:tags: integration
:verifies: SWR_LIBC_0041

CTest `boot.arm64` (`tests/test_runner.py --arch arm64`) spawns the static
`libc.a` images `heaptest`, `mathtest`, and `simdtest` from the `arm64`
`boot.tar` after the `EL0` test and waits for each exit. It matches the slab
reclamation, realloc, thread stress, `fenv` and `math` rounding, `NEON`, and
`FPCR` isolation markers. It fails on a nonzero exit or a fault
({need}`SWR_LIBC_0041`).
```

```{ver} Test of the arm64 Ring 3 server stack and IRQ pulse tests in QEMU
:id: VER_BOOT_0010
:status: active
:tags: integration
:verifies: SWR_IPC_0006

CTest `boot.arm64` (`tests/test_runner.py --arch arm64`) spawns `sysproc` as PID
1 with channel 1. It then spawns `ttyserv`, `pipeserv`, `sockserv`, `vfsserv`,
`ipcserv`, `rtcdrv`, and `blkdrv` from the `arm64` `boot.tar`. It matches the
PL011 UART0 INTID 153 loopback pulse and the BCM2711 System Timer INTID 99
three-pulse burst. It also matches the `/dev/echo` round trips, the unprivileged
`IOPLSet` and `AttachIntrEvent` rejections, and the `/dev/rtc` scatter-gather
round trip. It also matches the EMMC2/SDHCI `/dev/blk` storage verdicts with the
`ext2` `/mnt` mount ({need}`SWR_IPC_0006`, {need}`SWR_IPC_0021`).
```

```{ver} Test of the arm64 signal, SHM, process, and pthreads port tests in QEMU
:id: VER_BOOT_0011
:status: active
:tags: integration
:verifies: SYS_PROC_0001, SYS_SIG_0001, SYS_MEM_0001

CTest `boot.arm64` (`tests/test_runner.py --arch arm64`) spawns the static Ring
3 port tests from the `arm64` `boot.tar` after the server stack tests. The port
tests are `sigtest`, `proctest`, `timetest`, `pthreadtest`, `forkpipetest`,
`aiotest`, `canceltest`, `libctest`, `shmtest`, `ttytest`, and `stdiotest`. The
test matches the signal delivery, `sigreturn`, fork, `execve`, COW isolation,
and POSIX timer markers. It matches the pthreads, `ppoll` sigmask, AIO,
cancellation, `wcsto*`, `SHM`, `PTY`, and buffered stdio markers. The dynamic
`sh`, `true`, `false`, `cat`, and `exechelper` bootfs helpers back the
`system()`, `popen`, and `exec*` probes. The test fails on a nonzero exit or a
fault ({need}`SYS_PROC_0001`, {need}`SYS_SIG_0001`, {need}`SYS_MEM_0001`).
```

```{ver} Test of the dynamically linked arm64 sh and bin/ utilities in QEMU
:id: VER_BOOT_0012
:status: active
:tags: integration
:verifies: SWR_LIBC_0042, SYS_LIBC_0001, SYS_PROC_0001

CTest `boot.arm64` (`tests/test_runner.py --arch arm64`) spawns the dynamically
linked `shtest`, `utilstest`, `jobtest`, and `stresstest` images from the
`arm64` `boot.tar` after the dynamic loader stage tests. Each image starts as an
`ET_DYN` PIE executable with `PT_INTERP` `/boot/ld.so` and `DT_NEEDED`
`libc.so`. The test matches the shell pipeline, quoting, and compound grammar
markers, the XCU utility markers, and the `dlfcn` loader marker. It also matches
the TTY job control markers and the stress and leak-freedom markers. The test
fails on a nonzero exit or a fault ({need}`SWR_LIBC_0042`,
{need}`SYS_LIBC_0001`, {need}`SYS_PROC_0001`).
```

```{ver} Lean 4 refinement proofs for arm64 BCM2711 PM watchdog
:id: VER_BOOT_0013
:status: active
:tags: formal
:verifies: SWR_BOOT_0012, SWR_BOOT_0013, SWR_BOOT_0014, SWR_BOOT_0015

`formal/Design/Kernel/Arch/Arm64/WatchdogProof.lean` proves with zero `sorry`
that `Design.Kernel.Arch.Arm64.WatchdogModel` refines
`Design.Kernel.Arch.Arm64.WatchdogSpec` and `Canonical.BCM2711.PMWatchdog` for
all 32-bit inputs. CTest `formal.manifest_audit.bcm2711_pm_watchdog` checks
every `-- manifest::` constant against `arm64-bcm2711-manifest.tsv`
({need}`SWR_BOOT_0012`, {need}`SWR_BOOT_0013`, {need}`SWR_BOOT_0014`,
{need}`SWR_BOOT_0015`).
```

```{ver} QEMU raspi4b differential check of arm64 PM watchdog vectors
:id: VER_BOOT_0014
:status: active
:tags: integration
:verifies: SWR_BOOT_0012, SWR_BOOT_0014

`formal/Design/Kernel/Arch/Arm64/WatchdogExportVectors.lean` executes
`Design.Kernel.Arch.Arm64.WatchdogModel` and writes vectors plus
`Common.MemEvent` traces to
`build/formal/vectors/kernel/arch/arm64/watchdog_vectors.h`. During `boot.arm64`
in QEMU `-M raspi4b`, `build/arm64/kernel-test.elf` runs unmodified
`arm64_watchdog_kick()` (`tests/kernel/arch/arm64/test_watchdog.c`) on all 8
vectors. `tests/kernel/arch/arm64/test_watchdog_lean.c` also replays Lean's
`MemEvent` traces and checks `PM_WDOG` and `PM_RSTC` read-back state
({need}`SWR_BOOT_0012`, {need}`SWR_BOOT_0014`).
```

```{ver} Lean 4 LLVM IR equivalence proof for compiled arm64 watchdog.c
:id: VER_BOOT_0015
:status: active
:tags: formal
:verifies: SWR_BOOT_0012, SWR_BOOT_0013, SWR_BOOT_0014, SWR_BOOT_0015

`formal/Design/Kernel/Arch/Arm64/CMakeLists.txt` compiles unmodified
`kernel/arch/arm64/watchdog.c` with `clang -O3 -emit-llvm` and lifts
`build/formal/ir/kernel/arch/arm64/watchdog.ll` through `llvm-lean`.
`formal/Design/Kernel/Arch/Arm64/WatchdogIRProof.lean` proves with zero `sorry`
that the lifted IR equals `Design.Kernel.Arch.Arm64.WatchdogModel` and refines
`Design.Kernel.Arch.Arm64.WatchdogSpec` and `Canonical.BCM2711.PMWatchdog` for
all 32-bit inputs ({need}`SWR_BOOT_0012`, {need}`SWR_BOOT_0013`,
{need}`SWR_BOOT_0014`, {need}`SWR_BOOT_0015`).
```
