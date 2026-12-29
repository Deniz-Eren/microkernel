# QEMU Test Harness and Verification Architecture

This document shows how QEMU tests boot Microkernel, start Ring 3 test suites,
do checks of serial output, and isolate errors. For debug commands, refer to the
`qemu-debug` skill (`docs/skills/qemu-debug/SKILL.md`).

## Testbed Architecture

`scripts/env.sh test` starts `tests/test_runner.py` in the `microkernel-dev`
Podman container. The unified runner boots either
`build/x86-64/microkernel-test.iso` or `build/arm64/kernel-test.elf` with
`--arch`. It reads serial output and checks the selected regexes in
`scripts/qemu-expects.txt`. The manifest uses optional `@x86-64` and `@arm64`
line tags. Untagged lines apply to both architectures.

```mermaid
flowchart TD
    ENV["scripts/env.sh test (Podman microkernel-dev)"]
    RUNNER["tests/test_runner.py (Python harness)"]
    QEMU["qemu-system-x86_64 or qemu-system-aarch64"]
    ISO["build/x86-64/microkernel-test.iso or
    build/arm64/kernel-test.elf + boot.tar"]
    BLK["Fresh temporary 2 MiB test-blk.img"]
    RING0["Ring 0 kernel (ACPI, LAPIC, IOAPIC, SMP, proc_spawn_init)"]
    RING3["Ring 3 servers and test executables (COM1 serial output)"]
    EXPECT["Regex checks on scripts/qemu-expects.txt"]
    COV["Optional LLVM coverage decoder (--cov-out --wait-cov)"]

    ENV --> RUNNER
    RUNNER --> QEMU
    ISO --> QEMU
    BLK --> QEMU
    QEMU --> RING0
    RING0 --> RING3
    RING3 -->|"COM1 serial lines"| RUNNER
    RUNNER --> EXPECT
    RUNNER --> COV
```

## Machine Configuration and Boot Modes

`tests/test_runner.py` selects the `x86-64` configuration by default (`-machine
q35`, `-m 256M`, `-smp 2`, `-cpu max`, `-display none`, `-no-reboot`,
`-no-shutdown`, `-monitor none`, `-serial stdio`). With `--arch arm64`, it
converts `kernel-test.elf` to a raw image in a temporary directory. It builds
the `raspi4b` DTB and attaches `boot.tar` with `-initrd` and `usb-net` on port
1. When `--blk-img` is omitted, the runner creates a fresh 2 MiB `test-blk.img`
   in
the run temporary directory. An explicit `--blk-img PATH` keeps the file across
QEMU restarts for persistence tests. `--blk-img none` boots without a disk.

The project has three QEMU boot modes:

- **Automatic tests (`./scripts/env.sh test`):** This mode boots
  `build/x86-64/microkernel-test.iso` (`kernel-test.elf`) with an empty command
  line. Ring 0 checks run first, and `proc_spawn_init()` then starts all Ring 3
  servers and test executables.
- **Interactive shell (`./scripts/env.sh run`):** This mode boots
  `build/x86-64/microkernel-shell.iso` (production `kernel.elf`) with `init=sh`
  on `-serial mon:stdio`. The kernel starts core servers and `/boot/sh`. For
  `arm64`, the mode boots production `build/arm64/kernel8.img` (`kernel.elf`)
  with a `raspi4b` DTB that carries `init=sh` in `/chosen/bootargs` and `-initrd
  build/arm64/boot.tar`. The container `qemu-system-aarch64` build ships no HMP
  monitor, so a mux `stdio` chardev carries the `Ctrl-A X` escape.
- **Coverage mode (`./scripts/env.sh coverage`):** This mode boots
  `build/x86-64-cov/microkernel-test.iso` or `build/arm64-cov/kernel-test.elf`
  with `--cov-out` and `--wait-cov`. The harness parses base64 `.profraw` frames
  until `@@COV_COMPLETE@@`. For `arm64`, the mode boots on `-M raspi4b` and runs
  the full instrumented Ring 3 suite under TCG. The stresstest `COV_OP_DUMP_ALL`
  flush emits every Ring 3 profile and the kernel profile. The instrumented
  `arm64` boot takes roughly two to three hours.

## Server and Test Priority Scheduling

In automatic test mode, `proc_spawn_init()` in `kernel/core/proc.c` loads each
Ring 3 server and test executable from `boot.tar` into isolated address spaces.
Core servers operate at higher priorities (`sysproc` at 110, `ttyserv` at 105,
`blkdrv` at 102) to keep name lookup, serial output, and block I/O responsive.
Most integration tests operate at priority 100 in parallel across the two CPUs.
Storage, SMP, process-group, and resource-check load tests operate at lower
priorities (`98` down to `85`) to start after high-priority tests stop.

## Pattern Checks and Exit Status

`tests/test_runner.py` loads each non-comment line from `--expect` and
`--expect-file` as a regular expression. When neither option is supplied, it
loads `scripts/qemu-expects.txt` for the selected architecture. Manifest lines
can start with `@x86-64` or `@arm64`. Untagged lines apply to both.

Because tests operate at the same time on two SMP cores, lines come in
non-deterministic sequences across processes. The reader thread checks each
serial line against one combined pattern filter first and then against the
unmatched patterns individually. The reader keeps a 200-line tail buffer.

- **`PASS` (exit code 0):** Each pattern matches before `--timeout` expires (and
  `@@COV_COMPLETE@@` comes when `--wait-cov` is active). The harness sends
  `SIGTERM` to QEMU and writes `PASS`.
- **Kernel fault, halt, or idle suite (exit code 1):** When `!!! kernel
  exception`, `!!! system halted`, or `PANIC:` shows unexpectedly, or all
  non-server boot tests exit with missing patterns (unless `--no-fail-fast` is
  set), the harness stops QEMU immediately. An unexpected `[FAIL]` line also
  stops the run by default. Expected negative-test `[FAIL]` lines do not stop
  the run. The harness writes the missing patterns, active and nonzero-exit
  PIDs, `[FAIL]` lines, and `llvm-addr2line` diagnostics.
- **Exit before the end (exit code 1):** QEMU exits before all patterns match.
  The harness writes the exit code, the missing pattern items, process
  diagnostics, and the last 60 serial lines.
- **Timeout (exit code 1):** The timeout expires while unmatched patterns stay.
  The harness writes `FAIL (timeout after Ns)`, the missing pattern items,
  process diagnostics, and the last 60 serial lines.

## Error Diagnosis Model

These symptoms show the first diagnostic step:

- **`!!! kernel exception` or `PANIC:`:** This output shows a Ring 0 fault, an
  incorrect pointer, or a broken rule. `llvm-addr2line` maps `rip` to source
  lines in `build/x86-64/kernel-test.elf` (or `kernel.elf` for production
  boots).
- **`[FAIL]` line from a Ring 3 test:** This output shows a user-space assertion
  error or a syscall interface mismatch. The test source and the related `libc`
  or kernel syscall show the cause.
- **Timeout after high-priority tests exit:** This output shows a stalled
  low-priority test or a missing regex in `scripts/qemu-expects.txt`. The serial
  output compares started PIDs with zombie PIDs.
- **Timeout while timer, `alarm`, or IRQ tests stall:** This output shows that
  CPU 0 (BSP) is stopped with `IF=0` or in a kernel spinlock wait. A QEMU
  monitor socket shows `info registers` on CPU 0 and CPU 1.

## Debug Workflow

When the serial output alone does not show the cause of an error, the
`qemu-debug` skill (`docs/skills/qemu-debug/SKILL.md`) gives the full debug
procedure. That skill shows how to examine live CPU registers through a QEMU
Unix monitor socket. It also shows how to map kernel addresses and ticket
spinlocks to `build/x86-64/kernel-test.elf` (or `kernel.elf`) and add temporary
rule traps safely.

## Boot CTests

CTest `boot.x86_64` and `boot.arm64` both invoke `tests/test_runner.py` with
`--expect-file scripts/qemu-expects.txt`. `boot.x86_64` boots
`build/x86-64/microkernel-test.iso`. `boot.arm64` boots
`build/arm64/kernel-test.elf` on `qemu-system-aarch64 -M raspi4b` from the
symmetric `arm64` CMake tree. Production boots and persistence CTests use
`build/arm64/kernel.elf`. The container image builds a minimal upstream QEMU
`aarch64-softmmu` because the Debian `qemu-system-x86` package lacks the raspi4b
machine. Both tests exit as soon as every selected pattern matches and fail on
kernel faults, unexpected `[FAIL]` lines, or timeouts.
