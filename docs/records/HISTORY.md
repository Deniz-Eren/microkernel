# History

## Purpose

This file keeps completed and canceled task and roadmap entries (`task`,
`roadmap`) moved from [TASKS.md](TASKS.md) and [ROADMAP.md](ROADMAP.md).

## Structure

This file keeps entries with newest items first and does not change their
initial IDs or links.

## Format Rules

- Set the status of each archived item to `done` or `cancelled`.
- Do not use IDs from archived entries again.
- When a matching `docs/records/tasks/<TSK_ID>.md` file exists, update its YAML
  frontmatter `status` (`done` or `cancelled`) and `updated` date (`YYYY-MM-DD`)
  to match the archived entry.

```{needtable} Completed tasks and roadmap items
:types: task, roadmap
:filter: docname == 'records/HISTORY' and status in ['done', 'cancelled']
:columns: id; title; status; traces as "Traces to"; traces_back as "Traced by"
```

### TSK_0283 — Unify QEMU test harness and register x86-64 boot suite in CTest

```{task} Unify QEMU test harness and register x86-64 boot suite in CTest
:id: TSK_0283
:status: done
:traces: ADR_0066, WDR_0008, RDM_0016

Merge the arm64 boot test into one parameterized QEMU runner. Use one shared
expectation manifest. Fix crash diagnostics and enable fail-on-fail by default.
Isolate block images and register `boot.x86_64` in CTest ({need}`ADR_0066`,
{need}`RDM_0016`).
```

### RDM_0011 — Post-POSIX runtime utilities and third-party user-space tools

```{roadmap} Post-POSIX runtime utilities and third-party user-space tools
---
id: RDM_0011
status: done
traces: >
  WDR_0012, BDR_0003, BDR_0004, ADR_0002, ADR_0054, SYS_LIBC_0001
---

Add post-POSIX runtime utilities in two groups. Make OS-native Ring 3 utilities
in the repository: `ldd` through `/boot/ld.so`, `ldconfig` in `bin/`, `getent`
in `bin/`, and built-in `C.UTF-8` locale data in `libc` ({need}`WDR_0012`,
{need}`BDR_0003`). Make out-of-tree CMake ports for third-party user-space
tools: `zic`, `zdump`, and `tzselect` from IANA `tzcode`, and `tar` from
`libarchive` (`bsdtar`). CMake downloads their archives during the build and
does not keep upstream source in git ({need}`WDR_0012`, {need}`BDR_0004`,
{need}`ADR_0054`).
```

### TSK_0277 — UAPI `include/` split, versioned libs, and `microkernel-dev` SDK

```{task} UAPI include/ split, versioned libs, and microkernel-dev Debian SDK
:id: TSK_0277
:status: done
:traces: ADR_0067, ADR_0024, ADR_0059, SYS_LIBC_0001

Read the project version from `config/PROJECT_VERSION` across root CMake,
`docs/CMakeLists.txt`, `libc/src/utsname.c`, and CPack. Split the 15 native ABI
and server IPC headers plus `sys/arch/{cpu,syscall}.h` into top-level
`include/`. Remove the Clang internal header copy from
`${SYSROOT_DIR}/usr/include`. Version all built static and shared libraries
(`libc`, `libz`, `libcrypto`, `libssl`, and versioned user shared libraries) as
`<name>.<ext>.<M>.<m>.<p>` with relative minor, major, and raw symlinks
(`libc.so` uses SONAME `libc.so.<M>`). Add `sdk/` CMake/CPack rules producing
per-target `Architecture: all` Debian installers
(`microkernel-dev-<arch>_<ver>_all.deb` with core SDK, CMake toolchain/config,
`microkernel-<arch>-cc`, `pkg-config`, standalone Ring 3 server example, and
user's manual under `/usr/share/doc/`, plus optional
`microkernel-ports-dev-<arch>_<ver>_all.deb` for `zlib` and OpenSSL). Verify
`.deb` contents, zero Clang-header leakage, versioned symlink chains, and
out-of-tree Ring 3 server builds on `x86-64` and `arm64` in CTest
({need}`ADR_0067`).
```

### TSK_0276 — Implement multi-layer formal coverage and unified coverage docs

```{task} Implement multi-layer formal coverage and unified coverage docs
:id: TSK_0276
:status: done
:traces: RDM_0014, WDR_0017, COMP_DOCS_0005, VER_DOCS_0004, VER_DOCS_0010

Add compiler-verified Lean 4 environment inspection in
`formal/ExportCoverage.lean` (`build/formal/coverage-lean.json`) and CMake
metadata emission (`build/formal/formal-meta.json`) in
`formal/cmake/FormalHelpers.cmake`. Implement `check_formal_coverage`
(`tools/formal/check_formal.py coverage`) and CTest `formal.coverage`
(`build/formal/formal-coverage.txt`) covering all six formal boundaries (`.tsv`
manifests to `Canonical/`, `Canonical/` and `Spec` predicates to `Proof`,
production C files to `Design/` module matrix, `Model` to `Extracted/` LLVM IR
to `IRProof`, exported vector headers to `tests/` QEMU consumers, and hybrid
`SWR_` plus optional `llvm-cov` cross-reference). Add falsifiable unit tests in
`tests/formal/test_check_formal.py`. Author the unified coverage reference in
`docs/60-verification/coverage.md` covering formal coverage,
`posix.symbol_diff`, LLVM C coverage, and Sphinx-Needs traceability.
```

### TSK_0275 — Modularize root CMakeLists.txt into subdirectories

```{task} Modularize root CMakeLists.txt into subdirectories
:id: TSK_0275
:status: done
:traces: ADR_0024, ADR_0066, COMP_DOCS_0001

Replace the monolithic root `CMakeLists.txt` with modular component and test
CMake files (`cmake/UserTargets.cmake`, `cmake/KernelTargets.cmake`,
`cmake/Ports.cmake`, `cmake/BootImages.cmake`, `libc/CMakeLists.txt`,
`libc/ldso/CMakeLists.txt`, `kernel/CMakeLists.txt`, `servers/CMakeLists.txt`,
`tests/CMakeLists.txt`, `tests/kernel/CMakeLists.txt`,
`tests/boot/CMakeLists.txt`, `tests/posix/CMakeLists.txt`,
`tests/arch/CMakeLists.txt`, `tests/coverage/CMakeLists.txt`, and
`tests/hil/CMakeLists.txt`). Colocate host and port CTest registrations inside
`tests/{usbtest,sshtest,zlibtest,openssltest,tztest,tartest}/CMakeLists.txt`.
Update `docs/skills/cmake/SKILL.md`, `docs/00-overview/codebase-map.md`, and
`docs/60-verification/formal-verification.md` to document the modular CMake
layout, formal vector build order, and Lean `MemEvent` QEMU trace replay.
```

### TSK_0274 — Symmetric kernel-test.elf and Ring 3 test parity

```{task} Symmetric kernel-test.elf and Ring 3 test parity
:id: TSK_0274
:status: done
:traces: RDM_0014, ADR_0066, VER_BOOT_0008, VER_BOOT_0014, VER_MEM_0001,
  VER_MEM_0002, VER_MEM_0005, VER_PROC_0012, VER_IPC_0017

Split Ring 0 compilation into shared `kernel_objs`, production
`build/<arch>/kernel.elf`, and verification `build/<arch>/kernel-test.elf` on
both `x86-64` and `arm64` (`ADR_0066`). Place all test `.c` files under `tests/`
and architecture-specific tests under `arch/<arch>/`. Add shared Ring 3 parity
tests (`tests/proctest/test_pmm_kheap.c`, `tests/ipccli/test_ipc_edge.c`,
`tests/smptest/test_sched_prio.c`). Retire eight redundant bring-up tests from
`kernel/arch/arm64/main.c` and remove `kernel/arch/arm64/selftest.S`. Add
`tests/kernel/arch/x86-64/test_wx.c` and fix huge-page splits and PTE walks in
`kernel/arch/x86-64/vmm.c`. Move `arm64` `W^X` and watchdog tests into
`tests/kernel/arch/arm64/` and replay Lean `Common.MemEvent` traces in QEMU
(`test_watchdog_lean.c`).
```

### TSK_0273 — Restructure docs/formal indexes and split formal/ libraries

```{task} Restructure docs/formal indexes and split formal/ libraries
:id: TSK_0273
:status: done
:traces: RDM_0014, WDR_0017, ADR_0064, ADR_0065, COMP_DOCS_0005, COMP_DOCS_0006

Move `docs/README.md` to `docs/00-overview/authoring.md` and remove
`"README.md"` from `config/sphinx/conf.py` exclusions. Rename `formal/README.md`
to `formal/index.md` so root `README.md` is the only `README.md`. Split
`formal/` into `formal/Common/` (`MemEvent`, `Trace`, `TraceProof`),
`formal/Canonical/` (external skill-derived specs), `formal/Design/` (mirrored
OS trees with colocated `<Module>Spec.lean` internal specifications), and
top-level `formal/ExportNeeds.lean` (`ADR_0065`, `CNV_0008`). Split Pilot 1 into
canonical hardware rules in `formal/Canonical/BCM2711/PMWatchdog.lean`
(`SWR_BOOT_0013`) and internal microkernel driver policy in
`formal/Design/Kernel/Arch/Arm64/WatchdogSpec.lean` (`SWR_BOOT_0012`,
`SWR_BOOT_0014`, `SWR_BOOT_0015`). Update `tools/llvm-lean`,
`tools/formal/check_formal.py` multi-root `SWR_` checks, unit tests, and docs.
```

### TSK_0272 — Refactor formal/ layout, acronyms, CMake, and tools/llvm-lean

```{task} Refactor formal/ layout, acronyms, CMake, and tools/llvm-lean
:id: TSK_0272
:status: done
:traces: RDM_0014, WDR_0017, ADR_0063, ADR_0064, COMP_DOCS_0005, COMP_DOCS_0006

Refactor `formal/` from layer folders (`Models/`, `Proofs/`, `Tools/`) to
mirrored module directories (`formal/Kernel/Arch/Arm64/`,
`formal/Specs/BCM2711/`) with `<Module><Type>.lean` suffixes and all-caps
acronyms (`WatchdogIRProof.lean`, `PMWatchdog.lean`). Extract reusable helpers
into `formal/cmake/FormalHelpers.cmake` with mirrored leaf `CMakeLists.txt`
files, `copy_if_different` outputs under `build/formal/ir/` and
`build/formal/vectors/`, and zero-link `lake env lean --run` exporters. Rename
`tools/llvm-lifter/` to `tools/llvm-lean/` with its own `CMakeLists.txt`. Move
`check_formal.py` to `tools/formal/` with declarative `-- manifest::` audits and
fail-closed `SWR_` completeness checks. Split unit tests into
`tests/formal/test_check_formal.py` ({need}`ADR_0064`, {need}`CNV_0008`).
```

### TSK_0271 — Build fail-closed LLVM IR lifter and prove watchdog.c equivalence

```{task} Build fail-closed LLVM IR lifter and prove watchdog.c equivalence
:id: TSK_0271
:status: done
:traces: RDM_0014, WDR_0017, ADR_0063, SWR_BOOT_0007, COMP_BOOT_0011

Build a minimal, fail-closed LLVM IR-to-Lean 4 extractor using the container
`llvm-dev` libraries for the freestanding bitvector, MMIO, and memory-barrier IR
subset. Reject any unsupported LLVM IR instruction, type, or memory op with a
non-zero exit code. Lift compiled LLVM IR (`clang -emit-llvm`) of
`kernel/arch/arm64/watchdog.c` into `build/formal/`. Prove equivalence with
`Models.Kernel.Arch.Arm64.Watchdog` with zero `sorry`. Cover `PM_PASSWORD`,
20-bit clamping, `PM_RSTC` bit preservation, write order, and `dsb sy`
({need}`WDR_0017`, {need}`ADR_0063`, {need}`SWR_BOOT_0007`).
```

### TSK_0270 — Formalize arm64 watchdog.c in Lean 4 with QEMU differential tests

```{task} Formalize arm64 watchdog.c in Lean 4 with QEMU differential tests
:id: TSK_0270
:status: done
:traces: RDM_0014, WDR_0017, ADR_0063, SWR_BOOT_0007, COMP_BOOT_0011

Run Pilot 1 on `kernel/arch/arm64/watchdog.c`. Hand-author minimal, clean Lean 4
BCM2711 PM watchdog register and behavior definitions in
`formal/Specs/Bcm2711/PmWatchdog.lean` from `arm64-bcm2711-hw` and add an
automated check against `arm64-bcm2711-manifest.tsv`. Export fine-grained
`SWR_BOOT_*` requirements from Lean 4 that derive from `SWR_BOOT_0007` and tag
both `.lean` and `kernel/arch/arm64/watchdog.c` with `need:: SWR_BOOT_*`. Write
`formal/Models/Kernel/Arch/Arm64/Watchdog.lean` and prove refinement with zero
`sorry` in `formal/Proofs/Kernel/Arch/Arm64/WatchdogProof.lean`. Generate test
vectors from the Lean 4 model and run unmodified `watchdog.c` inside QEMU `-M
raspi4b` to compare observable hardware behavior ({need}`WDR_0017`,
{need}`ADR_0063`, {need}`SWR_BOOT_0007`).
```

### TSK_0269 — Wire Lean 4 toolchain, build/formal, and hybrid SWR traceability

```{task} Wire Lean 4 toolchain, build/formal, and hybrid SWR traceability
---
id: TSK_0269
status: done
traces: >
  RDM_0014, WDR_0017, ADR_0063, SYS_DOCS_0001, SWR_DOCS_0001, SWR_DOCS_0002
---

Install a pinned Lean 4 release in `Containerfile` with `sha256sum` verification
so `lake` runs offline inside `./scripts/env.sh`. Create the minimal top-level
`formal/` scaffold (`CMakeLists.txt`, `lakefile.toml`, `lean-toolchain`,
`Specs/`, `Models/`, `Proofs/`, `Tools/ExportNeeds.lean`) building strictly
out-of-source into `build/formal/` with zero external Lean packages. Wire
`build/formal/` into `./scripts/env.sh`, `./scripts/build-agent.sh`, and `docs/`
(`needs_external_needs`). Add `formal` to `ver_method_tags` in
`.docs-traceability-setup.yml`. Add `.lean` markers and `SWR_` code tags in
`config/sphinx/needs_model.py`, update `CNV_0001`, and test in
`tests/traceability/` ({need}`WDR_0017`, {need}`ADR_0063`).
```

### TSK_0268 — Document formal verification methodology and governance

```{task} Document formal verification methodology and governance
:id: TSK_0268
:status: done
:traces: RDM_0014, WDR_0017, ADR_0063, SYS_DOCS_0001, SYS_BOOT_0001

Document the big-picture and detailed formal verification methodology before any
Lean 4 or C code changes start. Add `docs/00-overview/formal-verification.md`
with the goal, four verification layers, and vertical Mermaid diagrams. Add
`docs/60-verification/formal-verification.md` with the `formal/` layout, `.tsv`
audits, hybrid `SWR_` traceability, QEMU differential tests, and LLVM IR
lifting. Record `WDR_0017` and `ADR_0063`. Update `docs/20-system/boot.md`,
`CONVENTIONS.md`, `ROADMAP.md`, and `TASKS.md` ({need}`WDR_0017`,
{need}`ADR_0063`).
```

### TSK_0236 — Harden the ttyserv line discipline for raw-mode timing

```{task} Harden the ttyserv line discipline for raw-mode timing
:id: TSK_0236
:status: done
:traces: ADR_0060, BDR_0003, SYS_IPC_0001

Enforce `VTIME` in raw-mode reads in ttyserv so a standalone `Esc` returns
within the configured timeout. Implement `IXON`, `IXOFF`, and `OXTABS` in the
byte path. Verify `ISIG`, `OPOST`, `ICRNL`, and `ONLCR` in raw and cbreak modes.
Add a CTest case that reads a bare `Esc` in raw mode. Then read an escape
sequence and check the returned byte counts.
```

### TSK_0238 — Add wcwidth and wcswidth to libc for UTF-8 width

```{task} Add wcwidth and wcswidth to libc for UTF-8 width
:id: TSK_0238
:status: done
:traces: ADR_0060, BDR_0003, SYS_LIBC_0001

Add `wcwidth` and `wcswidth` to `libc` for UTF-8 width. Use a width table for
ASCII, box-drawing, and wide CJK glyphs. Return 0 for control and zero-width
characters. Add a CTest case that measures a box-drawing line and a CJK string.
```

### TSK_0237 — Add fsync to libc and verify ext2 flush on fsync

```{task} Add fsync to libc and verify ext2 flush on fsync
:id: TSK_0237
:status: done
:traces: ADR_0060, BDR_0003, SYS_LIBC_0001

Add `fsync` to `libc/src/vfs.c` and map it to the ext2 flush path. Verify that a
`write` to an ext2 file followed by `fsync` commits the data block and metadata
to disk. Add a CTest case that writes, syncs, and reads back the data after a
forced remount.
```

### TSK_0151 — Add `logname` and do tests (POSIX.1-2024)

```{task} Add logname and do tests (POSIX.1-2024)
:id: TSK_0151
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `logname` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/logname.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/logname.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0173 — Add `pathchk` and do tests (POSIX.1-2024)

```{task} Add pathchk and do tests (POSIX.1-2024)
:id: TSK_0173
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `pathchk` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/pathchk.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/pathchk.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0160 — Add `mkfifo` and do tests (POSIX.1-2024)

```{task} Add mkfifo and do tests (POSIX.1-2024)
:id: TSK_0160
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `mkfifo` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/mkfifo.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/mkfifo.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0159 — Add `mkdir` and do tests (POSIX.1-2024)

```{task} Add mkdir and do tests (POSIX.1-2024)
:id: TSK_0159
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `mkdir` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/mkdir.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/mkdir.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0186 — Add `rmdir` and do tests (POSIX.1-2024)

```{task} Add rmdir and do tests (POSIX.1-2024)
:id: TSK_0186
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `rmdir` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/rmdir.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/rmdir.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0182 — Add `realpath` and do tests (POSIX.1-2024)

```{task} Add realpath and do tests (POSIX.1-2024)
:id: TSK_0182
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `realpath` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/realpath.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/realpath.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0181 — Add `readlink` and do tests (POSIX.1-2024)

```{task} Add readlink and do tests (POSIX.1-2024)
:id: TSK_0181
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `readlink` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/readlink.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/readlink.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0209 — Add `tty` and do tests (POSIX.1-2024)

```{task} Add tty and do tests (POSIX.1-2024)
:id: TSK_0209
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `tty` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/tty.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/tty.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0207 — Add `true` and do tests (POSIX.1-2024)

```{task} Add true and do tests (POSIX.1-2024)
:id: TSK_0207
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `true` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/true.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/true.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0262 — Enable full arm64 QEMU CTest, POSIX gates, and coverage parity

```{task} Enable full arm64 QEMU CTest, POSIX gates, and coverage parity
:id: TSK_0262
:status: done
:traces: ADR_0024, WDR_0011, SYS_BOOT_0001, SYS_MEM_0001, SYS_PROC_0001,
    SYS_IPC_0001, SYS_LIBC_0001, SYS_SIG_0001

Turn on all `arm64` CTests in `CMakeLists.txt` (`posix.*`, `boot.*`, `ipc.*`,
`proc.*`, `libc.*`) and `tests/test_runner.py` to match `x86-64`. Extend
`./scripts/env.sh --arch arm64 coverage` to collect Ring 3 and Ring 0 coverage
in QEMU `-M raspi4b`. Make sure `arm64-bcm2711-hw` `--audit-repo` succeeds
across the full `arm64` tree. Add full `arm64` QEMU tests to
`./scripts/build-agent.sh` with zero faults ({need}`ADR_0024`, {need}`WDR_0011`,
{need}`SYS_BOOT_0001`, {need}`SYS_MEM_0001`, {need}`SYS_PROC_0001`,
{need}`SYS_IPC_0001`, {need}`SYS_LIBC_0001`, {need}`SYS_SIG_0001`).
```

### TSK_0208 — Add `tsort` and do tests (POSIX.1-2024)

```{task} Add tsort and do tests (POSIX.1-2024)
:id: TSK_0208
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `tsort` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/tsort.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/tsort.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0191 — Add `sleep` and do tests (POSIX.1-2024)

```{task} Add sleep and do tests (POSIX.1-2024)
:id: TSK_0191
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `sleep` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/sleep.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/sleep.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0214 — Add `uname` and do tests (POSIX.1-2024)

```{task} Add uname and do tests (POSIX.1-2024)
:id: TSK_0214
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `uname` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uname.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/uname.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```
### TSK_0261 — Cross-compile OpenSSH (sshd and ssh-keygen) for arm64

```{task} Cross-compile OpenSSH (sshd and ssh-keygen) for arm64
:id: TSK_0261
:status: done
:traces: ADR_0024, WDR_0011, WDR_0012, SYS_LIBC_0001, SYS_IPC_0001

Extend `cmake/openssh.cmake` to cross-compile `sshd` and `ssh-keygen`
dynamically against `libc.so`, `libcrypto.so.3`, and `libz.so.1` for `arm64`.
Install `sshd` and `ssh-keygen` into `build/arm64/sysroot/` and
`build/arm64/boot.tar`. Verify dynamic ELF ABI and runtime alignment against
`AAPCS64` and `AAELF64`. Add QEMU tests (`ssh-keygen` on `-M raspi4b` and
`ipc.sshd_e2e` over `netserv` and PTYs) ({need}`ADR_0024`, {need}`WDR_0011`,
{need}`WDR_0012`, {need}`SYS_LIBC_0001`, {need}`SYS_IPC_0001`).
```

### TSK_0257 — Add arm64 Ring 3 netserv loopback and QEMU network transport

```{task} Add arm64 Ring 3 netserv loopback and QEMU network transport
:id: TSK_0257
:status: done
:traces: ADR_0024, WDR_0011, SYS_IPC_0001, SYS_LIBC_0001

Build Ring 3 `servers/netserv/` (`/dev/net`) with TCP/IP and loopback for
`arm64`. Add the `arm64` QEMU network NIC backend (DWC2 `usb-net` on `raspi4b`
or PCIe `virtio-net` on `virt`) in `servers/netserv/arch/arm64/` for
host-to-guest TCP. Verify MMIO, DMA, and interrupt setup against
`BCM2711_PERIPH`, `GIC400_TRM`, and `ARM_ARM`. Add QEMU tests (`nettest` on `-M
raspi4b` and `ipc.net_hostfwd` CTest) ({need}`ADR_0024`, {need}`WDR_0011`,
{need}`SYS_IPC_0001`, {need}`SYS_LIBC_0001`).
```
### TSK_0206 — Add `tr` and do tests (POSIX.1-2024)

```{task} Add tr and do tests (POSIX.1-2024)
:id: TSK_0206
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `tr` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/tr.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/tr.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0198 — Add `tail` and do tests (POSIX.1-2024)

```{task} Add tail and do tests (POSIX.1-2024)
:id: TSK_0198
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `tail` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/tail.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/tail.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0193 — Add `split` and do tests (POSIX.1-2024)

```{task} Add split and do tests (POSIX.1-2024)
:id: TSK_0193
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `split` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/split.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/split.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0216 — Add `unexpand` and do tests (POSIX.1-2024)

```{task} Add unexpand and do tests (POSIX.1-2024)
:id: TSK_0216
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `unexpand` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/unexpand.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/unexpand.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0228 — Add `wc` and do tests (POSIX.1-2024)

```{task} Add wc and do tests (POSIX.1-2024)
:id: TSK_0228
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `wc` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/wc.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/wc.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```
### TSK_0256 — Add arm64 Ring 3 BCM2711 EMMC2/SDHCI blkdrv and ext2 persistence

```{task} Add arm64 Ring 3 BCM2711 EMMC2/SDHCI blkdrv and ext2 persistence
:id: TSK_0256
:status: done
:traces: ADR_0024, WDR_0011, SYS_IPC_0001, SYS_BOOT_0001

Add a Ring 3 BCM2711 EMMC2/SDHCI backend in `servers/blkdrv/arch/arm64/`
(`/dev/blk`, `0xFE340000`, SPI 126) over `SYS_VM_MAP_MMIO`, `SYS_DMA_ALLOC`, and
GIC-400 SPIs. Mount the writable `ext2` filesystem on `/mnt` in `vfsserv` on
`arm64`. Verify EMMC2/SDHCI MMIO, DMA, and SPIs against `BCM2711_PERIPH`,
`GIC400_TRM`, and `ARM_ARM`. Add QEMU `-M raspi4b` (`-drive if=sd`) tests
(`blktest`, `ext2test`, `ipc.blk_persist`, `ipc.vfs_persist`) ({need}`ADR_0024`,
{need}`WDR_0011`, {need}`SYS_IPC_0001`, {need}`SYS_BOOT_0001`).
```

### TSK_0218 — Add `uniq` and do tests (POSIX.1-2024)

```{task} Add uniq and do tests (POSIX.1-2024)
:id: TSK_0218
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `uniq` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uniq.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/uniq.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0200 — Add `tee` and do tests (POSIX.1-2024)

```{task} Add tee and do tests (POSIX.1-2024)
:id: TSK_0200
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `tee` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/tee.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/tee.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0171 — Add `paste` and do tests (POSIX.1-2024)

```{task} Add paste and do tests (POSIX.1-2024)
:id: TSK_0171
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `paste` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/paste.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/paste.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```
### TSK_0255 — Add arm64 SMP secondary core startup and GIC-400 SGI IPIs

```{task} Add arm64 SMP secondary core startup and GIC-400 SGI IPIs
:id: TSK_0255
:status: done
:traces: ADR_0024, WDR_0011, SYS_PROC_0001, SYS_MEM_0001

Release secondary Cortex-A72 cores in `kernel/arch/arm64/` and initialize
per-core EL1 MMU, `VBAR_EL1`, `GICC`, and Generic Timer state. Add GIC-400 SGI
IPIs (`GICD_SGIR`) for reschedule and TLB shootdowns over the already-linked
`kernel/core/smp.c`. Replace the temporary single-CPU `arch_smp_*` stubs in
`kernel/arch/arm64/smp.c`. Verify `MPIDR_EL1` and `GICD_SGIR` against `ARM_ARM`,
`GICV2_ARCH`, `GIC400_TRM`, and `BCM2711_PERIPH`. Add 4-core QEMU `-M raspi4b`
tests (`smptest` and `proc.smp_cores` CTest) ({need}`ADR_0024`,
{need}`WDR_0011`, {need}`SYS_PROC_0001`, {need}`SYS_MEM_0001`).
```

### TSK_0137 — Add `head` and do tests (POSIX.1-2024)

```{task} Add head and do tests (POSIX.1-2024)
:id: TSK_0137
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `head` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/head.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/head.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0123 — Add `false` and do tests (POSIX.1-2024)

```{task} Add false and do tests (POSIX.1-2024)
:id: TSK_0123
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `false` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/false.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/false.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0121 — Add `expand` and do tests (POSIX.1-2024)

```{task} Add expand and do tests (POSIX.1-2024)
:id: TSK_0121
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `expand` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/expand.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/expand.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0119 — Add `env` and do tests (POSIX.1-2024)

```{task} Add env and do tests (POSIX.1-2024)
:id: TSK_0119
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `env` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/env.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/env.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0108 — Add `cut` and do tests (POSIX.1-2024)

```{task} Add cut and do tests (POSIX.1-2024)
:id: TSK_0108
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `cut` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cut.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/cut.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0101 — Add `comm` and do tests (POSIX.1-2024)

```{task} Add comm and do tests (POSIX.1-2024)
:id: TSK_0101
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `comm` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/comm.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/comm.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```
### TSK_0099 — Add `cksum` and do tests (POSIX.1-2024)

```{task} Add cksum and do tests (POSIX.1-2024)
:id: TSK_0099
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `cksum` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cksum.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/cksum.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0260 — Cross-compile tzcode and tar (bsdtar) for arm64

```{task} Cross-compile tzcode and tar (bsdtar) for arm64
:id: TSK_0260
:status: done
:traces: ADR_0024, WDR_0011, WDR_0012, SYS_LIBC_0001

Extend `cmake/tzcode.cmake` and `cmake/tar.cmake` to build `zic`, `zdump`,
`tzselect`, zoneinfo data, and `tar` (`bsdtar`) dynamically for `arm64`. Install
all outputs into `build/arm64/sysroot/` and `build/arm64/boot.tar`. Verify
`PT_INTERP` and `DT_NEEDED` ABI against `AAPCS64` and `AAELF64`. Add QEMU `-M
raspi4b` tests (`tztest`, `tartest`) and `libc.tzcode` and `libc.tar` CTests
({need}`ADR_0024`, {need}`WDR_0011`, {need}`WDR_0012`, {need}`SYS_LIBC_0001`).
```

### TSK_0100 — Add `cmp` and do tests (POSIX.1-2024)

```{task} Add cmp and do tests (POSIX.1-2024)
:id: TSK_0100
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `cmp` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cmp.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/cmp.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0259 — Cross-compile zlib and OpenSSL shared libraries for arm64

```{task} Cross-compile zlib and OpenSSL shared libraries for arm64
:id: TSK_0259
:status: done
:traces: ADR_0024, WDR_0011, WDR_0012, SYS_LIBC_0001

Extend `cmake/zlib.cmake`, `cmake/openssl.cmake`, `cmake/openssl_target.conf`,
and `cmake/build_openssl.sh` to build `libz.so.1`, `libcrypto.so.3`, and
`libssl.so.3` for `arm64`. Install shared libraries into `build/arm64/sysroot/`
and `build/arm64/boot.tar`. Verify AArch64 target triples and shared ELF ABI
against `AAPCS64` and `AAELF64`. Add QEMU `-M raspi4b` tests (`zlibtest`,
`openssltest`) and `llvm-readelf` checks ({need}`ADR_0024`, {need}`WDR_0011`,
{need}`WDR_0012`, {need}`SYS_LIBC_0001`).
```

### TSK_0115 — Add `dirname` and do tests (POSIX.1-2024)

```{task} Add dirname and do tests (POSIX.1-2024)
:id: TSK_0115
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `dirname` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/dirname.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/dirname.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0091 — Add `c17` and do tests (POSIX.1-2024)

```{task} Add c17 and do tests (POSIX.1-2024)
:id: TSK_0091
:status: cancelled
:traces: BDR_0003, BDR_0006, SYS_LIBC_0001, RDM_0012

Add the `c17` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/c17.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/c17.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0087 — Add `basename` and do tests (POSIX.1-2024)

```{task} Add basename and do tests (POSIX.1-2024)
:id: TSK_0087
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `basename` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/basename.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/basename.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```
### TSK_0095 — Add `cflow` and do tests (POSIX.1-2024)

```{task} Add cflow and do tests (POSIX.1-2024)
:id: TSK_0095
:status: cancelled
:traces: BDR_0003, BDR_0006, SYS_LIBC_0001, RDM_0012

Add the `cflow` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cflow.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/cflow.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0234 — Add `yacc` and do tests (POSIX.1-2024)

```{task} Add yacc and do tests (POSIX.1-2024)
:id: TSK_0234
:status: cancelled
:traces: BDR_0003, BDR_0006, SYS_LIBC_0001, RDM_0012

Add the `yacc` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/yacc.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the CD option
group, put it behind the feature macro.

Update `docs/manual/utilities/yacc.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0145 — Add `lex` and do tests (POSIX.1-2024)

```{task} Add lex and do tests (POSIX.1-2024)
:id: TSK_0145
:status: cancelled
:traces: BDR_0003, BDR_0006, SYS_LIBC_0001, RDM_0012

Add the `lex` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/lex.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the CD option
group, put it behind the feature macro.

Update `docs/manual/utilities/lex.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0229 — Add `what` and do tests (POSIX.1-2024)

```{task} Add what and do tests (POSIX.1-2024)
:id: TSK_0229
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `what` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/what.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/what.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0225 — Add `val` and do tests (POSIX.1-2024)

```{task} Add val and do tests (POSIX.1-2024)
:id: TSK_0225
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `val` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/val.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/val.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0224 — Add `uux` and do tests (POSIX.1-2024)

```{task} Add uux and do tests (POSIX.1-2024)
:id: TSK_0224
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `uux` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uux.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UU option
group, put it behind the feature macro.

Update `docs/manual/utilities/uux.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0223 — Add `uustat` and do tests (POSIX.1-2024)

```{task} Add uustat and do tests (POSIX.1-2024)
:id: TSK_0223
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `uustat` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uustat.html`.
Include each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UU option
group, put it behind the feature macro.

Update `docs/manual/utilities/uustat.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0220 — Add `uucp` and do tests (POSIX.1-2024)

```{task} Add uucp and do tests (POSIX.1-2024)
:id: TSK_0220
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `uucp` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/uucp.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UU option
group, put it behind the feature macro.

Update `docs/manual/utilities/uucp.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0217 — Add `unget` and do tests (POSIX.1-2024)

```{task} Add unget and do tests (POSIX.1-2024)
:id: TSK_0217
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `unget` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/unget.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/unget.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0199 — Add `talk` and do tests (POSIX.1-2024)

```{task} Add talk and do tests (POSIX.1-2024)
:id: TSK_0199
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `talk` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/talk.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the UP option
group, put it behind the feature macro.

Update `docs/manual/utilities/talk.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0188 — Add `sccs` and do tests (POSIX.1-2024)

```{task} Add sccs and do tests (POSIX.1-2024)
:id: TSK_0188
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `sccs` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/sccs.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/sccs.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0187 — Add `sact` and do tests (POSIX.1-2024)

```{task} Add sact and do tests (POSIX.1-2024)
:id: TSK_0187
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `sact` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/sact.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/sact.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0185 — Add `rmdel` and do tests (POSIX.1-2024)

```{task} Add rmdel and do tests (POSIX.1-2024)
:id: TSK_0185
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `rmdel` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/rmdel.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/rmdel.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0177 — Add `prs` and do tests (POSIX.1-2024)

```{task} Add prs and do tests (POSIX.1-2024)
:id: TSK_0177
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `prs` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/prs.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/prs.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0131 — Add `get` and do tests (POSIX.1-2024)

```{task} Add get and do tests (POSIX.1-2024)
:id: TSK_0131
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `get` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/get.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/get.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0112 — Add `delta` and do tests (POSIX.1-2024)

```{task} Add delta and do tests (POSIX.1-2024)
:id: TSK_0112
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `delta` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/delta.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/delta.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0109 — Add `cxref` and do tests (POSIX.1-2024)

```{task} Add cxref and do tests (POSIX.1-2024)
:id: TSK_0109
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `cxref` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cxref.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/cxref.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0084 — Add `asa` and do tests (POSIX.1-2024)

```{task} Add asa and do tests (POSIX.1-2024)
:id: TSK_0084
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `asa` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/asa.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the FR option
group, put it behind the feature macro.

Update `docs/manual/utilities/asa.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0081 — Add `admin` and do tests (POSIX.1-2024)

```{task} Add admin and do tests (POSIX.1-2024)
:id: TSK_0081
:status: cancelled
:traces: BDR_0003, BDR_0005, SYS_LIBC_0001, RDM_0012

Add the `admin` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/admin.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition. Because this utility is in the XSI option
group, put it behind the feature macro.

Update `docs/manual/utilities/admin.md` and `docs/manual/utilities/index.md`
using the standard manual template.
```

### TSK_0082 — Add `alias` and do tests (POSIX.1-2024)

```{task} Add alias and do tests (POSIX.1-2024)
:id: TSK_0082
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `alias` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a
test suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/alias.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/builtins/alias.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0080 — Add `:` and do tests (POSIX.1-2024)

```{task} Add : and do tests (POSIX.1-2024)
:id: TSK_0080
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `:` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/colon.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/builtins/colon.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0079 — Add `.` and do tests (POSIX.1-2024)

```{task} Add . and do tests (POSIX.1-2024)
:id: TSK_0079
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `.` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/dot.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/builtins/dot.md` and
`docs/manual/utilities/builtins/index.md` using the standard manual template.
```

### TSK_0246 — Add watchdog and uhubctl reboot backends to `tools/hil/`

```{task} Add watchdog and uhubctl reboot backends to tools/hil/
:id: TSK_0246
:status: done
:traces: WDR_0011, ADR_0061, SWR_BOOT_0008

Add pluggable HIL reboot backends to `tools/hil/` for target hardware watchdog
self-reset (`reboot_mode: watchdog`) and host USB `VBUS` power cycling
(`reboot_mode: uhubctl`). In `uhubctl` mode, toggle both USB 2.0 and USB 3.0
companion hubs on dual-tier hubs. Set `reboot_mode: watchdog` as the active
configuration in `boards/rpi400.yaml` with `uhubctl` documented as an optional
alternative. Cover both reboot modes in `tests/hil/test_hil.py`
({need}`WDR_0011`, {need}`ADR_0061`, {need}`SWR_BOOT_0008`).
```
### TSK_0093 — Add `cat` and do tests (POSIX.1-2024)

```{task} Add cat and do tests (POSIX.1-2024)
:id: TSK_0093
:status: done
:traces: BDR_0003, SYS_LIBC_0001, RDM_0012

Add the `cat` utility for full POSIX.1-2024 (Issue 8) compatibility. Add a test
suite for the full interface in the specification at
`https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cat.html`. Include
each command-line option, operand, and synopsis. Make sure that `stdin`,
`stdout`, `stderr`, input files, output files, and `V1_chap08` environment
parameters operate correctly. Do a check of asynchronous signal operation and
the exit status for each condition.

Update `docs/manual/utilities/cat.md` and `docs/manual/utilities/index.md` using
the standard manual template.
```

### TSK_0245 — Arm BCM2711 hardware watchdog in arm64 `_start`

```{task} Arm BCM2711 hardware watchdog in arm64 _start
:id: TSK_0245
:status: done
:traces: ADR_0024, WDR_0011, SWR_BOOT_0007, SYS_BOOT_0001

Arm the BCM2711 PM hardware watchdog (`PM_BASE = 0xFE100000`, `PM_RSTC =
0xFE10001C`, `PM_WDOG = 0xFE100024`) in the first instructions of
`kernel/arch/arm64/` `_start`. Arm the watchdog before MMU setup,
privilege-level drop, or peripheral initialization. Map `0xFE100000` as
`Device-nGnRnE` once the MMU is active. Expose freestanding C17
`arm64_watchdog_kick(seconds)` and `arm64_watchdog_reboot_now()` helpers and
verify safe execution under QEMU `-M raspi4b` with `-no-reboot`
({need}`ADR_0024`, {need}`WDR_0011`, {need}`SWR_BOOT_0007`,
{need}`SYS_BOOT_0001`).
```
### TSK_0258 — Enable arm64 Ring 3 sh and dynamically linked bin/ utilities

```{task} Enable arm64 Ring 3 sh and dynamically linked bin/ utilities
:id: TSK_0258
:status: done
:traces: ADR_0024, WDR_0011, SYS_LIBC_0001, SYS_PROC_0001

Set `MICROKERNEL_USERLAND_SUPPORTED ON` in `cmake/arch/arm64.cmake` and build
`sh` and all `bin/` utilities dynamically against `libc.so`. Gate unported
`blkdrv`, `netserv`, `smptest`, and Group A ports (`zlib`, `openssl`, `tzcode`,
`tar`, `openssh`) in CMake until their later tasks land. Pack
`build/arm64/boot.tar` with `ld.so`, `libc.so`, core servers, `sh`, and
utilities. Remove the `x86-64` exit in `scripts/env.sh` so `./scripts/env.sh
--arch arm64 run` starts an interactive `arm64` `sh` console. Verify ELF headers
and dynamic ABI against `AAPCS64` and `AAELF64`. Add QEMU `-M raspi4b` tests for
`shtest`, `utilstest`, `jobtest`, and `stresstest` ({need}`ADR_0024`,
{need}`WDR_0011`, {need}`SYS_LIBC_0001`, {need}`SYS_PROC_0001`).
```

### TSK_0253 — Add arm64 dynamic linker (ld.so), libc.so, and dlfcn

```{task} Add arm64 dynamic linker (ld.so), libc.so, and dlfcn
:id: TSK_0253
:status: done
:traces: ADR_0024, WDR_0011, SYS_LIBC_0001, SYS_PROC_0001

Add `libc/arch/arm64/ldso_start.S` using the existing AArch64 relocation
constants in `libc/arch/arm64/include/sys/arch/reloc.h`. Replace the
`arch_icache_sync_range()` stub with `CTR_EL0` cache-line `dc cvau` and `ic
ivau` maintenance so `libc/ldso/ldso.c` and `libc/src/dlfcn.c` stay portable.
Build `build/arm64/ld.so`, `build/arm64/libc.so` (linked with
`libclang_rt.builtins-aarch64.a`), `ldd`, and `ldconfig`. Verify relocations and
cache barriers against `AAELF64`, `AAPCS64`, and `ARM_ARM`. Add QEMU `-M
raspi4b` tests with `dlsoctest`, `dynlibctest`, and `lddtest` ({need}`ADR_0024`,
{need}`WDR_0011`, {need}`SYS_LIBC_0001`, {need}`SYS_PROC_0001`).
```

### TSK_0252 — Add arm64 fork, execve, COW, signals, SHM, and pthreads

```{task} Add arm64 fork, execve, COW, signals, SHM, and pthreads
:id: TSK_0252
:status: done
:traces: ADR_0024, WDR_0011, SYS_PROC_0001, SYS_SIG_0001, SYS_MEM_0001

Connect portable `kernel/core/signal.c`, `kernel/core/shm.c`, `fork` COW,
`execve`, `aio`, cancellation, timers, and `pthreads` on `arm64`. Keep all
`arm64` signal-frame, TLS (`TPIDR_EL0`), and context-switch code inside
`kernel/arch/arm64/` and `libc/arch/arm64/`. Keep `SYS_VM_MAP`, `SYS_VM_UNMAP`,
`SYS_VM_PROTECT`, and `SYS_SHM_OP` operational with `VMSAv8-64` W^X tables.
Remove the `signal` and `shm` stubs in `kernel/arch/arm64/` and keep the
single-CPU `smp` stub until `TSK_0255`.

Verify signal stacks and TLB barriers against `ARM_ARM` (D1 and D5) and
`AAPCS64`. Add QEMU `-M raspi4b` tests for `proctest`, `sigtest`, `ttytest`,
`shmtest`, `pthreadtest`, and `forkpipetest`. Also run `timetest`, `aiotest`,
`canceltest`, `stdiotest`, and `libctest` ({need}`ADR_0024`, {need}`WDR_0011`,
{need}`SYS_PROC_0001`, {need}`SYS_SIG_0001`, {need}`SYS_MEM_0001`).
```

### TSK_0254 — Add arm64 Ring 3 IRQ/MMIO/DMA, PL011 ttyserv, rtcdrv, and servers

```{task} Add arm64 Ring 3 IRQ/MMIO/DMA, PL011 ttyserv, rtcdrv, and servers
:id: TSK_0254
:status: done
:traces: ADR_0024, WDR_0011, SYS_IPC_0001, SYS_BOOT_0001

Connect portable `kernel/core/intr.c` through the `kernel/arch/arm64/` IRQ HAL
to GIC-400 SPIs (`INTID = 32 + SPI`), `CAP_SYS_INTR`, `SYS_VM_MAP_MMIO`, and
`SYS_DMA_ALLOC` on `arm64`. Add `servers/ttyserv/arch/arm64/uart_pl011.c`
(`0xFE201000`, SPI 121). Add `servers/rtcdrv/arch/arm64/` with the BCM2711
System Timer (`0xFE003000`, `C1` or `C3`, SPI 65 or 67) for real Ring 3 SPI
pulses. Build `sysproc`, `vfsserv`, `pipeserv`, `sockserv`, `ipcserv`, and
`usbserv` statically against `libc.a` under `CNV_0007`.

Compile portable `kernel/core/intr.c`, remove the `intr` stub, and keep
`signal`, `shm`, and `smp` stubs in `kernel/arch/arm64/`. Make sure `sysproc`
owns PID 1 and channel 1 (`OpenConnection(1, 1)`) before other servers start. Do
not let EL1 self-tests claim PID 1, and remove `channel_precreate_sysproc(0u)`
from `kernel/arch/arm64/main.c`. Use skill `arm64-bcm2711-hw` (`GICV2_ARCH`,
`GIC400_TRM`, `PL011_TRM`, `BCM2711_PERIPH`) and start `--audit-repo`. Add QEMU
`-M raspi4b` tests for `drvtest`, `vfstest`, `socktest`, `ipccli`, `usbtest`,
and `/dev/tty` PL011 output (full `ttytest` `SIGWINCH`/`ISIG` checks run in
`TSK_0252`) ({need}`ADR_0024`, {need}`WDR_0011`, {need}`SYS_IPC_0001`,
{need}`SYS_BOOT_0001`).
```

### TSK_0251 — Add arm64 libc runtime (crt0, setjmp, fenv, and libc.a)

```{task} Add arm64 libc runtime (crt0, setjmp, fenv, and libc.a)
:id: TSK_0251
:status: done
:traces: ADR_0024, WDR_0011, SYS_LIBC_0001

Add `libc/arch/arm64/crt0.S` (`_start` and `__sigreturn_trampoline`),
`setjmp.S`, `fenv.c` (`FPCR`/`FPSR`), `user.ld`, `user-dyn.ld`, and `arm64`
implementations for `utsname` and math helpers in `libc/arch/arm64/`. Turn on
static `libc.a` builds in `cmake/arch/arm64.cmake` and `CMakeLists.txt`. Add
`tests/simdtest/arch/arm64/` for NEON/FP checks instead of `#ifdef` blocks in
common test code. Use skill `arm64-bcm2711-hw` (`AAPCS64`, `AAELF64`) to examine
registers, `"+r"` syscall assembly, and alignment, and start `--audit-repo`. Add
QEMU `-M raspi4b` tests (`heaptest`, `mathtest`, `simdtest`) ({need}`ADR_0024`,
{need}`WDR_0011`, {need}`SYS_LIBC_0001`).
```

### TSK_0263 — Isolate all remaining arch-specific code into arch folders

```{task} Isolate all remaining arch-specific code into arch folders
:id: TSK_0263
:status: done
:traces: ADR_0024, CNV_0007, SYS_BOOT_0001, SYS_MEM_0001, SYS_LIBC_0001

Move `kernel/main.c`, `kernel/core/multiboot.c`, `kernel/core/acpi.c`,
`kernel/include/kernel/multiboot.h`, and `kernel/include/kernel/acpi.h` into
`kernel/arch/x86-64/`. Split `x86-64` page-table code out of `kernel/core/vmm.c`
into `kernel/arch/x86-64/vmm.c`, and move IOAPIC code out of
`kernel/core/intr.c` behind an IRQ HAL. Route `proc_spawn_init` boot-module and
platform bootinfo queries through `kernel/include/kernel/arch.h` HAL hooks, and
update `tests/arch/microkernel_allowlist.json` and `CMakeLists.txt`.

Move `libc/ldso/start.S` and `x86-64` relocation code from `libc/ldso/ldso.c`
and `libc/src/dlfcn.c` into `libc/arch/x86-64/`. Remove `#ifdef __x86_64__` and
`#ifdef __aarch64__` from `kernel/include/kernel/vmm.h` (use `arch_vmm.h`),
`kernel/include/kernel/arch.h`, `kernel/lib/console.c`, `libc/src/utsname.c`,
`libc/src/math_basic.c`, and `libc/src/math_round.c`. Split `x86-64` backends
into `arch/x86-64/` for `servers/blkdrv/`, `servers/netserv/`, and
`tests/simdtest/`, and use architecture-selected sources in
`servers/rtcdrv/CMakeLists.txt` and `servers/ttyserv/CMakeLists.txt`.

Add a check in `tests/arch/test_microkernel_boundary.py` that rejects
architecture `#ifdef` blocks outside `arch/`, and pass all `x86-64` and `arm64`
CTests ({need}`ADR_0024`, {need}`CNV_0007`, {need}`SYS_BOOT_0001`,
{need}`SYS_MEM_0001`, {need}`SYS_LIBC_0001`).
```

### TSK_0250 — Add arm64 EL0 entry, svc #0 syscalls, and ELF64 loader

```{task} Add arm64 EL0 entry, svc #0 syscalls, and ELF64 loader
:id: TSK_0250
:status: done
:traces: ADR_0024, WDR_0011, SYS_BOOT_0001, SYS_PROC_0001

Add `Lower EL AArch64` sync and IRQ vectors in `vectors.S` and dispatch
`ESR_EL1` `EC == 0x15` (`svc #0`). Change `kernel/arch/arm64/vmm.c` so
`VMM_USER` maps without `VMM_NX` set `PXN` only and reset `UXN` for `EL0`
execution. Parse DTB `/chosen` initrd (`boot.tar`) and compile `ustar.c`,
`elf.c` (`EM_AARCH64`), `syscall.c`, and `proc.c`.

Keep unported `signal`, `shm`, `intr`, and `smp` hooks as `-ENOSYS` stubs in
`kernel/arch/arm64/` until their tasks. Use skill `arm64-bcm2711-hw` (`ARM_ARM`
D1, `AAPCS64`, `AAELF64`) to examine `EL0t`, `svc #0`, and alignment, and start
`--audit-repo`. Add QEMU `-M raspi4b` tests for a static `EL0` binary from
`boot.tar` ({need}`ADR_0024`, {need}`WDR_0011`, {need}`SYS_BOOT_0001`,
{need}`SYS_PROC_0001`).
```

### TSK_0249 — Add arm64 synchronous IPC, scatter-gather, and futexes

```{task} Add arm64 synchronous IPC, scatter-gather, and futexes
:id: TSK_0249
:status: done
:traces: ADR_0024, WDR_0011, SYS_IPC_0001

Compile `kernel/core/ipc.c` and connect futex wait and wake paths to the `arm64`
scheduler and user-copy helpers. Add `MsgSend`, `MsgReceive`, `MsgReply`,
scatter-gather IOV copy, priority inheritance, and pulse wakeups on `arm64`.
Remove the `ipc` stub and keep unported `proc`, `signal`, and `syscall` hooks as
stubs in `kernel/arch/arm64/`. Use skill `arm64-bcm2711-hw` (`ARM_ARM`) to
examine `dmb ish` barriers, atomic sequence rules, and exceptions, and start
`--audit-repo`. Add QEMU `-M raspi4b` tests for synchronous IPC, scatter-gather
IOVs, pulses, and futex wakeups ({need}`ADR_0024`, {need}`WDR_0011`,
{need}`SYS_IPC_0001`).
```

### TSK_0248 — Add arm64 trapframe, context switch, NEON/FP, and scheduler

```{task} Add arm64 trapframe, context switch, NEON/FP, and scheduler
:id: TSK_0248
:status: done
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

### TSK_0244 — Add arm64 DTB RAM discovery, PMM, and kernel heap

```{task} Add arm64 DTB RAM discovery, PMM, and kernel heap
:id: TSK_0244
:status: done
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
:status: done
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

### RDM_0009 — Ring 3 dynamic ELF loader and shared libraries

```{roadmap} Ring 3 dynamic ELF loader and shared libraries
---
id: RDM_0009
status: done
traces: >
  BDR_0003, BDR_0004, ADR_0002, ADR_0054, ADR_0055, ADR_0056, SYS_BOOT_0001,
  SYS_PROC_0001, SYS_MEM_0001, SYS_IPC_0001, SYS_LIBC_0001
---

Add kernel `PT_INTERP` and SysV `auxv` handoff with no new Ring 0 syscalls. Make
a freestanding Ring 3 `/boot/ld.so` dynamic linker. Compile shared `libc.so`,
`libz.so.1`, `libcrypto.so.3`, and `libssl.so.3` into the sysroot and
`boot.tar`. Link OpenSSH Portable and `bin/` utilities dynamically while boot
servers stay static ({need}`ADR_0002`, {need}`ADR_0054`).
```

### TSK_0071 — Make board-configurable host HIL runner in tools/hil/

```{task} Make board-configurable host HIL runner in tools/hil/
:id: TSK_0071
:status: done
:traces: WDR_0011, ADR_0061

Make the board-configurable host HIL test runner in `tools/hil/`. Add modular
power backends (`uhubctl`), image loaders (`rpiboot`), and telemetry collectors
(`usbmon`, `lsusb`, and the console device). Add the `boards/rpi400.yaml` board
configuration ({need}`WDR_0011`, {need}`ADR_0061`).
```

### TSK_0070 — Add the Ring 3 DWC2 PIO core driver and BCM2711 board code

```{task} Add the Ring 3 DWC2 PIO core driver and BCM2711 board code
:id: TSK_0070
:status: done
:traces: ADR_0061, WDR_0011, ADR_0024

Add the Synopsys DWC2 core register driver in device/PIO mode as a Ring 3
process. The driver uses the `CAP_SYS_INTR` MMIO and IRQ mechanisms. Include
core initialization, FIFO partitions, interrupt dispatch, and PIO packet input
and output. Add the BCM2711 MMIO board interface at `0xFE980000`. The kernel
carries no USB code and records no allowlist entries ({need}`ADR_0061`,
{need}`WDR_0011`, {need}`ADR_0024`).
```

### TSK_0069 — Add platform-agnostic USB CDC-ACM protocol state machine

```{task} Add platform-agnostic USB CDC-ACM protocol state machine
:id: TSK_0069
:status: done
:traces: ADR_0061, WDR_0011

Add the platform-agnostic USB 2.0 and CDC-ACM protocol state machine in Ring 3.
Include device, configuration, and string descriptors, the `EP0` `SETUP` state
machine, and TX/RX ring buffers. Add host and QEMU unit tests for enumeration
state changes. Add USB code for `x86-64` and `arm64`. These two architectures
have no USB driver at this time ({need}`ADR_0061`, {need}`WDR_0011`).
```

### TSK_0068 — Add primary ARM64 BCM2711 architecture operation

```{task} Add primary ARM64 BCM2711 architecture operation
:id: TSK_0068
:status: done
:traces: ADR_0024, WDR_0011, SYS_BOOT_0001, SYS_MEM_0001, SYS_PROC_0001,
    SYS_IPC_0001

Add primary ARM64 (BCM2711) architecture code. Include the `EL2` to `EL1` mode
change, MMU page tables, GIC-400 interrupt dispatch, generic timers, the
scheduler, and IPC paths. Do the test suite in QEMU `-M raspi4b`
({need}`ADR_0024`, {need}`WDR_0011`, {need}`SYS_BOOT_0001`,
{need}`SYS_MEM_0001`, {need}`SYS_PROC_0001`, {need}`SYS_IPC_0001`).
```

### TSK_0067 — Add ConsoleBackend and QEMU raspi4b ARM64 boot harness

```{task} Add ConsoleBackend and QEMU raspi4b ARM64 boot harness
:id: TSK_0067
:status: done
:traces: ADR_0058, WDR_0011, ADR_0024, SYS_BOOT_0001

Add a compile-time `ConsoleBackend` interface in the kernel. Send initial
console output through `ConsoleBackend`. Add the `aarch64` QEMU `-M raspi4b`
boot path with the PL011 UART (`0xFE201000`, `-serial stdio`) as the first
backend. Change the QEMU test harness to make sure that ARM64 boots and writes
serial output ({need}`ADR_0058`, {need}`WDR_0011`, {need}`ADR_0024`,
{need}`SYS_BOOT_0001`).
```

### TSK_0078 — Compile tar (libarchive/bsdtar) with CMake and link dynamically

```{task} Compile tar (libarchive/bsdtar) with CMake and link dynamically
:id: TSK_0078
:status: done
:traces: WDR_0012, BDR_0003, BDR_0004, ADR_0054, SYS_LIBC_0001

Add `cmake/tar.cmake` to download and compile `tar` (`libarchive` `bsdtar` or
GNU `tar`) for Ring 3. Link `tar` dynamically to `libc.so` and `libz.so.1` with
`--dynamic-linker=/boot/ld.so`. Do not keep upstream source in git. Change
`docs/THIRD-PARTY-NOTICES.md` to add the license notice. Install `/usr/bin/tar`
into the Ring 3 sysroot and `boot.tar`. Examine `PT_INTERP` and `DT_NEEDED` with
`ldd` and `llvm-readelf`. Do tests of `.tar` and `.tar.gz` archive creation and
extraction in QEMU and CTest ({need}`WDR_0012`, {need}`SYS_LIBC_0001`).
```

### TSK_0077 — Compile IANA tzcode (zic, zdump, tzselect) with CMake

```{task} Compile IANA tzcode (zic, zdump, tzselect) with CMake
:id: TSK_0077
:status: done
:traces: WDR_0012, BDR_0003, BDR_0004, ADR_0054, SYS_LIBC_0001

Add `cmake/tzcode.cmake` to download and compile public-domain IANA `tzcode`
(`zic` and `zdump`) for Ring 3. Link `zic` and `zdump` dynamically to `libc.so`.
Install `tzselect` into the Ring 3 sysroot and `boot.tar`. Do not keep upstream
source in git ({need}`WDR_0012`, {need}`BDR_0003`, {need}`BDR_0004`). Record the
notice in `docs/THIRD-PARTY-NOTICES.md`. Do tests of `TZif` compilation and
`zdump` output in QEMU and CTest ({need}`SYS_LIBC_0001`).
```

### TSK_0076 — Add getent and internal C.UTF-8 locale operation

```{task} Add getent and internal C.UTF-8 locale operation
:id: TSK_0076
:status: done
:traces: WDR_0012, BDR_0003, BDR_0004, SYS_LIBC_0001

Add `/usr/bin/getent` in Ring 3 `bin/`, linked dynamically to `libc.so`. Add
`passwd`, `group`, `hosts`, `services`, and `protocols` lookup with the active
`libc` NSS functions (`getpwnam`, `getgrnam`, `getaddrinfo`, `getservbyname`,
`getprotobyname`). Add full table enumeration for those databases. Use small
`/etc/nsswitch.conf` defaults. Make sure that `libc` (`libc.so` and `libc.a`)
operates with `"C"` and `"C.UTF-8"` in `setlocale()` and `nl_langinfo()`. Do not
make external binary `LC_*` files necessary in `boot.tar`. Do tests in QEMU and
CTest ({need}`WDR_0012`, {need}`SYS_LIBC_0001`).
```

### TSK_0075 — Add native ldd in /boot/ld.so and ldconfig in bin/

```{task} Add native ldd in /boot/ld.so and ldconfig in bin/
:id: TSK_0075
:status: done
:traces: WDR_0012, BDR_0003, BDR_0004, ADR_0002, SYS_LIBC_0001

Change `/boot/ld.so` to find `argv[0]` values that end in `ldd` or
`LD_TRACE_LOADED_OBJECTS=1`. Find `DT_NEEDED` dependencies across
`/etc/ld.so.conf` and the standard library paths. Write `libname => /path
(0xaddr)` and do not give control to `_start`. Install `/usr/bin/ldd` as a
symlink to `/boot/ld.so`. Add native `/usr/sbin/ldconfig` in `bin/`, linked
dynamically to `libc.so`, to keep `DT_SONAME` symlinks. Make sure that
`ldconfig` exits without errors for build scripts. Do tests with `zlibtest`,
`openssltest`, and `sshd` in QEMU ({need}`WDR_0012`, {need}`SYS_LIBC_0001`).
```

### TSK_0066 — Link Ring 3 bin/ shell and utilities dynamically to libc.so

```{task} Link Ring 3 bin/ shell and utilities dynamically to libc.so
:id: TSK_0066
:status: done
:traces: BDR_0003, BDR_0004, ADR_0002, SYS_LIBC_0001, SYS_PROC_0001

Change `bin/` (`sh`, XCU utilities, `nc`, `ping`, `sshd-setup`) to dynamic
executables linked to `ld.so` and `libc.so`. Keep primary Ring 3 boot servers
statically linked. Make sure that the `boot.tar` byte count decreases. Do the
full QEMU and CTest suites. Make sure that all tests complete without errors
({need}`SYS_LIBC_0001`, {need}`SYS_PROC_0001`).
```

### TSK_0065 — Link OpenSSH Portable dynamically to shared libraries

```{task} Link OpenSSH Portable dynamically to shared libraries
:id: TSK_0065
:status: done
:traces: BDR_0003, BDR_0004, ADR_0054, ADR_0055, ADR_0056, SYS_IPC_0001

Change `cmake/openssh.cmake` to link `sshd`, `sshd-session`, and `ssh-keygen`
dynamically with `--dynamic-linker=/boot/ld.so`. Link those executables to
`libcrypto.so.3`, `libz.so.1`, and `libc.so`. Examine `PT_INTERP` and
`DT_NEEDED` headers with `llvm-readelf`. Do tests of RSA, ECDSA, Ed25519,
compressed (`zlib@openssh.com`), password, and PTY sessions in CTest
`ipc.sshd_e2e` ({need}`SYS_IPC_0001`).
```

### TSK_0064 — Make shared libcrypto.so.3 and libssl.so.3 with CMake

```{task} Make shared libcrypto.so.3 and libssl.so.3 with CMake
:id: TSK_0064
:status: done
:traces: BDR_0003, BDR_0004, ADR_0056, SYS_LIBC_0001

Change `cmake/openssl_target.conf`, `cmake/build_openssl.sh`, and
`cmake/openssl.cmake` to compile `-fPIC` shared `libcrypto.so.3` and
`libssl.so.3`. Make the shared libraries with the static archives during the
CMake build. Do not keep upstream source in git. Install the shared libraries
into the sysroot and `boot.tar`. Link `openssltest` dynamically. Do a test of
cryptography and TLS 1.3 in QEMU ({need}`SYS_LIBC_0001`).
```

### TSK_0063 — Make shared libz.so.1 with CMake and link zlibtest dynamically

```{task} Make shared libz.so.1 with CMake and link zlibtest dynamically
:id: TSK_0063
:status: done
:traces: BDR_0003, BDR_0004, ADR_0055, SYS_LIBC_0001

Change `cmake/zlib.cmake` to compile shared `libz.so.1` (with `libz.so` symlink)
with `libz.a` during the CMake build. Do not keep upstream source in git.
Install `libz.so.1` into the Ring 3 sysroot and `boot.tar`. Link `zlibtest`
dynamically to `libz.so.1` and `libc.so`. Do tests in QEMU
({need}`SYS_LIBC_0001`).
```

### TSK_0062 — Make shared libc.so and unify dlopen/dlsym with ld.so

```{task} Make shared libc.so and unify dlopen/dlsym with ld.so
:id: TSK_0062
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, SYS_LIBC_0001, SYS_MEM_0001

Compile `-fPIC` shared `libc.so` with static `libc.a` into the Ring 3 sysroot
and `boot.tar`. Change `crt0.S` and the `__libc_start_main` startup interface.
Add a dynamic executable linker script with `FILEHDR PHDRS`. Send `<dlfcn.h>`
runtime calls to `ld.so` for dynamic executables. Do tests of `stdio`, `malloc`,
pthreads, TLS `errno`, signals, `fork`/`execve`, and `dlopen` in QEMU
({need}`SYS_LIBC_0001`, {need}`SYS_MEM_0001`).
```

### RDM_0003 — Target POSIX.1-2024 (Issue 8) Base compatibility

```{roadmap} Target POSIX.1-2024 (Issue 8) Base compatibility
---
id: RDM_0003
status: done
traces: >
  BDR_0003, ADR_0003, SYS_LIBC_0001, SYS_PROC_0001, SYS_SIG_0001,
  SYS_MEM_0001, SYS_IPC_0001
---

This roadmap item targets compatibility with interfaces from POSIX.1-2024 (IEEE
Std 1003.1-2024 / ISO/IEC/IEEE 9945:2026) across headers, `errno`, signals,
`pthread_*`, `sem_*`, clocks, timers, `mmap`, `pipe2`/`dup3`/`ppoll`, and
`aio_*`. It also includes command shell utilities (`$'...'`, `set -o pipefail`,
`read -d`) with automatic compatibility gates ({need}`BDR_0003`,
{need}`ADR_0003`).
```

### TSK_0061 — Add kernel PT_INTERP, SysV auxv, and Ring 3 ld.so

```{task} Add kernel PT_INTERP, SysV auxv, and Ring 3 ld.so
:id: TSK_0061
:status: done
:traces: BDR_0003, BDR_0004, ADR_0002, SYS_BOOT_0001, SYS_PROC_0001

Change `kernel/core/elf.c` and `kernel/core/proc.c` to load `ET_DYN` and
`PT_INTERP` (`/boot/ld.so`) with no new syscalls. Write SysV `auxv` entries
(`AT_PHDR`, `AT_PHENT`, `AT_PHNUM`, `AT_BASE`, `AT_ENTRY`). Make freestanding
Ring 3 `ld.so` to load `DT_NEEDED` libraries through `/dev/vfs` and apply
`R_X86_64_*` relocations. Make `ld.so` obey W^X, start `DT_INIT_ARRAY`, and jump
to `AT_ENTRY`. Do a dynamic linker test in QEMU ({need}`SYS_BOOT_0001`,
{need}`SYS_PROC_0001`).
```

### TSK_0060 — Add OpenSSL and zlib to OpenSSH Portable

```{task} Add OpenSSL and zlib to OpenSSH Portable
:id: TSK_0060
:status: done
:traces: BDR_0003, BDR_0004, ADR_0054, ADR_0055, ADR_0056, SWR_IPC_0016

Change the CMake OpenSSH Portable build configuration to link to the Ring 3
sysroot OpenSSL and `zlib` libraries. Download all third-party sources during
the CMake build. Do not keep upstream source in the repository. Do tests of RSA,
ECDSA, Ed25519, and compressed SSH sessions in CTest ({need}`SWR_IPC_0016`,
{need}`SYS_IPC_0001`, {need}`SYS_LIBC_0001`).
```

### TSK_0059 — Compile OpenSSL into the Ring 3 sysroot with CMake

```{task} Compile OpenSSL into the Ring 3 sysroot with CMake
:id: TSK_0059
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0056, SWR_LIBC_0031

Keep only CMake build configurations in the repository. Download and compile
OpenSSL (`libcrypto.a`, `libssl.a`, and headers) for Ring 3 during the CMake
build. Do not keep upstream source in git. Do tests of SHA-256, RSA, ECDSA, and
TLS primitives in QEMU. Change `docs/THIRD-PARTY-NOTICES.md`
({need}`SWR_LIBC_0031`, {need}`SYS_LIBC_0001`).
```

### TSK_0058 — Compile zlib into the Ring 3 sysroot with CMake

```{task} Compile zlib into the Ring 3 sysroot with CMake
:id: TSK_0058
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0055, SWR_LIBC_0030

Keep only CMake build configurations in the repository. Download and compile
`zlib` for Ring 3 during the CMake build into the Ring 3 sysroot (`libz.a`,
`<zlib.h>`). Do not keep upstream source in git. Do tests of compression in
QEMU. Change `docs/THIRD-PARTY-NOTICES.md` ({need}`SWR_LIBC_0030`,
{need}`SYS_LIBC_0001`).
```

### TSK_0057 — Compile OpenSSH Portable sshd and ssh-keygen for Ring 3

```{task} Compile OpenSSH Portable sshd and ssh-keygen for Ring 3
:id: TSK_0057
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0054, SWR_IPC_0016

Compile OpenSSH Portable (`--without-openssl --without-zlib`) for Ring 3 with
Ed25519 `authorized_keys` and dev password login. Keep only CMake build
configurations in the repository. Download and compile OpenSSH during the CMake
build. Do not keep upstream source in the repository. Start `sshd` on
interactive boot. Do tests of OpenSSH client logins in CTest
({need}`SWR_IPC_0016`, {need}`SYS_IPC_0001`, {need}`SYS_LIBC_0001`).
```

### TSK_0056 — Add Ring 3 PTYs, virtual devices, SCM_RIGHTS, and OpenSSH APIs

```{task} Add Ring 3 PTYs, virtual devices, SCM_RIGHTS, and OpenSSH APIs
:id: TSK_0056
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0053, SWR_IPC_0015, SWR_LIBC_0029

Change `servers/ttyserv/` to add Ring 3 PTYs (`/dev/ptmx`, `/dev/pts/N`) and
`ioctl`. Add `/dev/null`, `/dev/urandom`, Ring 3 `SCM_RIGHTS` descriptor send,
`<syslog.h>`, `crypt`, and OpenSSH `libc` APIs with QEMU tests
({need}`SWR_IPC_0015`, {need}`SWR_LIBC_0029`, {need}`SYS_IPC_0001`,
{need}`SYS_LIBC_0001`, {need}`SYS_PROC_0001`).
```

### TSK_0055 — Add host-to-guest network, netserv changes, `nc`, and `ping`

```{task} Add host-to-guest network, netserv changes, nc, and ping
:id: TSK_0055
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0042, ADR_0052, SWR_IPC_0014

Add localhost QEMU and Podman TCP port maps in `scripts/env.sh`. Change
`servers/netserv/` for inbound host TCP traffic. Add Ring 3 `nc` and `ping`
utilities with an automatic host-to-guest TCP test ({need}`ADR_0042`,
{need}`SWR_IPC_0014`, {need}`SYS_IPC_0001`, {need}`SYS_LIBC_0001`).
```

### TSK_0053 — Add XCU batch, print, and mail utilities

```{task} Add XCU batch, print, and mail utilities
:id: TSK_0053
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0051, SWR_LIBC_0028

Add `at`, `batch`, `crontab`, `lp`, and `mailx` to complete the remaining XCU
Base utility set ({need}`BDR_0004`, {need}`SWR_LIBC_0028`,
{need}`SYS_LIBC_0001`).
```

### TSK_0048 — Add XCU data, event, terminal, and user utilities

```{task} Add XCU data, event, terminal, and user utilities
:id: TSK_0048
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0050, SWR_LIBC_0027

Add `uuencode`, `uudecode`, `logger`, `tput`, `tabs`, `mesg`, `write`, and
`newgrp` with QEMU runtime tests ({need}`BDR_0004`, {need}`SWR_LIBC_0027`,
{need}`SYS_LIBC_0001`).
```

### TSK_0052 — Add POSIX.1-2024 XCU bc and m4 language utilities

```{task} Add POSIX.1-2024 XCU bc and m4 language utilities
:id: TSK_0052
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0049, SWR_LIBC_0026

Add the arbitrary-precision calculator `bc` and macro processor `m4` with QEMU
runtime tests ({need}`BDR_0004`, {need}`SWR_LIBC_0026`, {need}`SYS_LIBC_0001`).
```

### TSK_0044 — Add POSIX.1-2024 XCU awk and ed utilities

```{task} Add POSIX.1-2024 XCU awk and ed utilities
:id: TSK_0044
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0048, SWR_LIBC_0025

Add the pattern language `awk` and line editor `ed` with `<regex.h>` and
`<math.h>` and QEMU runtime tests ({need}`BDR_0004`, {need}`SWR_LIBC_0025`,
{need}`SYS_LIBC_0001`).
```

### TSK_0051 — Add POSIX.1-2024 XCU text format and file utilities

```{task} Add POSIX.1-2024 XCU text format and file utilities
:id: TSK_0051
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0047, SWR_LIBC_0024

Add text format utilities `split`, `csplit`, `fold`, `expand`, `unexpand`, and
`pr`. Add `strings`, `tsort`, and `file` with QEMU tests ({need}`BDR_0004`,
{need}`SWR_LIBC_0024`, {need}`SYS_LIBC_0001`).
```

### TSK_0054 — Add POSIX.1-2024 XCU pax archive utility

```{task} Add POSIX.1-2024 XCU pax archive utility
:id: TSK_0054
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0046, SWR_LIBC_0023

Add the portable archive utility `pax` with read, write, and copy modes for
`<tar.h>` `ustar` and `<cpio.h>` formats. Add QEMU runtime tests
({need}`BDR_0004`, {need}`SWR_LIBC_0023`, {need}`SYS_LIBC_0001`).
```

### TSK_0046 — Add POSIX.1-2024 XCU diff, cmp, comm, and patch utilities

```{task} Add POSIX.1-2024 XCU diff, cmp, comm, and patch utilities
:id: TSK_0046
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0045, SWR_LIBC_0022

Add file diff and patch utilities `diff`, `cmp`, `comm`, and `patch` with QEMU
runtime tests ({need}`BDR_0004`, {need}`SWR_LIBC_0022`, {need}`SYS_LIBC_0001`).
```

### TSK_0050 — Add POSIX.1-2024 XCU sort, field, and checksum text utilities

```{task} Add POSIX.1-2024 XCU sort, field, and checksum text utilities
:id: TSK_0050
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0044, SWR_LIBC_0021

Add text pipeline utilities `sort`, `uniq`, `cut`, `tr`, `tail`, `tee`, `paste`,
`join`, and `cksum` with QEMU runtime tests ({need}`BDR_0004`,
{need}`SWR_LIBC_0021`, {need}`SYS_LIBC_0001`).
```

### TSK_0047 — Add 5 network Base headers and socket/resolver libc APIs

```{task} Add 5 network Base headers and socket/resolver libc APIs
:id: TSK_0047
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0043, SWR_LIBC_0020

Connect `AF_INET` and `AF_INET6` into `<sys/socket.h>` and `libc` FD dispatch
(`read`, `write`, `close`, `dup*`, `poll`, `select`) through `/dev/net`. Add
`sendmsg`, `recvmsg`, and `sockatmark`. Add `<netinet/in.h>`, `<netinet/tcp.h>`,
`<arpa/inet.h>`, `<netdb.h>`, and `<net/if.h>` (`htons`/`htonl`/`ntohs`/`ntohl`,
`inet_*`, `if_*`, `getaddrinfo`, `getnameinfo`, `gai_strerror`, `get*ent`) to
get 70 Base headers and 1037 Base interfaces ({need}`BDR_0004`,
{need}`SWR_LIBC_0020`, {need}`SYS_IPC_0001`, {need}`SYS_LIBC_0001`).
```

### TSK_0041 — Add Ring 3 PCI virtio-net driver and TCP/IP/loopback server

```{task} Add Ring 3 PCI virtio-net driver and TCP/IP/loopback server
:id: TSK_0041
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0042, SWR_IPC_0013

Add a Ring 3 PCI `virtio-net` driver with active `CAP_SYS_INTR` MMIO, DMA, and
IOAPIC IRQ pulses. Add a Ring 3 network server with loopback, Ethernet, ARP,
IPv4, IPv6, ICMP, UDP, and TCP. Do tests in QEMU ({need}`BDR_0004`,
{need}`SWR_IPC_0013`, {need}`SYS_IPC_0001`).
```

### TSK_0043 — Add POSIX.1-2024 XCU regex, find, and primary stream utilities

```{task} Add POSIX.1-2024 XCU regex, find, and primary stream utilities
:id: TSK_0043
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0041, SWR_LIBC_0019

Add `grep`, `sed`, `find`, `xargs`, `expr`, and `printf` with `<regex.h>` and
`<fnmatch.h>` and QEMU tests ({need}`BDR_0004`, {need}`SWR_LIBC_0019`,
{need}`SYS_LIBC_0001`).
```

### TSK_0042 — Complete POSIX.1-2024 XCU shell grammar and built-in commands

```{task} Complete POSIX.1-2024 XCU shell grammar and built-in commands
:id: TSK_0042
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0040, SWR_LIBC_0018

Change `/boot/sh` to add compound commands (`if`, `for`, `while`, `until`,
`case`, subshells), functions, `$(...)` command substitution, `$((...))`
arithmetic, parameter expansions, here-documents, `<glob.h>` path expansion, and
`trap`. Add remaining standard built-in commands (`.`, `:`, `alias`, `unalias`,
`command`, `eval`, `exec`, `getopts`, `hash`, `return`, `shift`, `times`)
({need}`BDR_0004`, {need}`SWR_LIBC_0018`, {need}`SYS_LIBC_0001`).
```

### TSK_0040 — Add Ring 3 ELF dynamic symbol lookup and <dlfcn.h>

```{task} Add Ring 3 ELF dynamic symbol lookup and <dlfcn.h>
:id: TSK_0040
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0039, SWR_LIBC_0017

Add Ring 3 ELF dynamic object load (`ET_DYN` with W^X `mmap`/`mprotect`
relocation) for `<dlfcn.h>` (`dlopen`, `dlsym`, `dlclose`, `dlerror`, `dladdr`).
Do tests with Gates 1 and 2 and QEMU runtime tests ({need}`BDR_0004`,
{need}`SWR_LIBC_0017`, {need}`SYS_LIBC_0001`).
```

### TSK_0038 — Add <langinfo.h>, <monetary.h>, <iconv.h>, and <libintl.h>

```{task} Add <langinfo.h>, <monetary.h>, <iconv.h>, and <libintl.h>
:id: TSK_0038
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0038, SWR_LIBC_0016

Add `nl_langinfo`/`nl_langinfo_l`, `strfmon`/`strfmon_l`,
`iconv_open`/`iconv`/`iconv_close`, `<nl_types.h>`
(`catopen`/`catgets`/`catclose`), and Issue 8 Base `<libintl.h>` (`gettext*`,
`ngettext*`, `textdomain`, `bindtextdomain`, `bind_textdomain_codeset`). Add
`locale`, `localedef`, `iconv`, `gencat`, `gettext`, `ngettext`, and `msgfmt`
({need}`BDR_0004`, {need}`SWR_LIBC_0016`, {need}`SYS_LIBC_0001`).
```

### TSK_0039 — Add <regex.h>, <glob.h>, <wordexp.h>, <tar.h>, and <cpio.h>

```{task} Add <regex.h>, <glob.h>, <wordexp.h>, <tar.h>, and <cpio.h>
:id: TSK_0039
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0037, SWR_LIBC_0015

Add POSIX.1-2024 BRE/ERE pattern match (`regcomp`, `regexec`, `regerror`,
`regfree`) and path match (`glob`, `globfree`). Add word expansion (`wordexp`,
`wordfree`) and archive headers `<tar.h>` and `<cpio.h>` ({need}`BDR_0004`,
{need}`SWR_LIBC_0015`, {need}`SYS_LIBC_0001`).
```

### TSK_0045 — Add wide-oriented <stdio.h>/<wchar.h> I/O and open_wmemstream

```{task} Add wide-oriented <stdio.h>/<wchar.h> I/O and open_wmemstream
:id: TSK_0045
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0036, SWR_LIBC_0014

Change Ring 3 `FILE` streams to add wide orientation (`fwide`) and wide
character I/O (`fgetwc`, `fgetws`, `fputwc`, `fputws`, `getwc`, `getwchar`,
`putwc`, `putwchar`, `ungetwc`). Add wide formatted I/O (`fwprintf`, `wprintf`,
`swprintf`, `vfwprintf`, `vwprintf`, `vswprintf`, `fwscanf`, `wscanf`,
`swscanf`, `vfwscanf`, `vwscanf`, `vswscanf`) and `open_wmemstream` with QEMU
tests ({need}`BDR_0004`, {need}`SWR_LIBC_0014`, {need}`SYS_LIBC_0001`).
```

### TSK_0037 — Add <locale.h>, *_l helpers, multibyte, and primary wchar/wctype

```{task} Add <locale.h>, *_l helpers, multibyte, and primary wchar/wctype
:id: TSK_0037
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0035, SWR_LIBC_0013

Add `<locale.h>` (`C` and `C.UTF-8` locales, `setlocale`, `newlocale`,
`duplocale`, `freelocale`, `uselocale`, `localeconv`, `getlocalename_l`). Add
locale helpers `*_l` (`<ctype.h>`, `strcasecmp_l`, `strncasecmp_l`, `strcoll`,
`strcoll_l`, `strxfrm`, `strxfrm_l`, `strerror_l`, `strftime_l`). Add
`<stdlib.h>` `mblen`, `mbtowc`, `wctomb`, `mbstowcs`, and `wcstombs`. Add
`<wctype.h>` (`isw*`, `tow*`, `wctype*`, `wctrans*`) and primary `<wchar.h>`
(`btowc`, `wctob`, `mbr*`, `mbs*`, `wcrtomb`, `wcs*`, `wmem*`, `wcsto*`,
`wcsftime`, plus `<inttypes.h>` `wcstoimax`/`wcstoumax`) ({need}`BDR_0004`,
{need}`SWR_LIBC_0013`, {need}`SYS_LIBC_0001`).
```

### TSK_0049 — Add Base futimens, utimensat, lgamma*, tzset, and tzname

```{task} Add Base futimens, utimensat, lgamma*, tzset, and tzname
:id: TSK_0049
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0034, SWR_LIBC_0012

Add `futimens` and `utimensat` (`UTIME_NOW`, `UTIME_OMIT`) in `<sys/stat.h>` and
Ring 3 `vfsserv`. Add `lgamma`, `lgammaf`, and `lgammal` in `<math.h>` and
`<tgmath.h>`. Add `tzset` and `tzname` in `<time.h>`. Do tests in QEMU and Gates
1 and 2 ({need}`BDR_0004`, {need}`SWR_LIBC_0012`, {need}`SYS_LIBC_0001`,
{need}`SYS_IPC_0001`).
```

### TSK_0036 — Add ISO C17 and POSIX.1-2024 <complex.h> and <tgmath.h>

```{task} Add ISO C17 and POSIX.1-2024 <complex.h> and <tgmath.h>
:id: TSK_0036
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0033, SWR_LIBC_0011

Add `<complex.h>` (`CMPLX*`, `cabs*`, `carg*`, `cimag*`, `creal*`, `conj*`,
`cproj*`, `csqrt*`, `cexp*`, `clog*`, `cpow*`, and complex trigonometric and
hyperbolic functions). Add `<tgmath.h>` for `<math.h>` with Gates 1 and 2 and
QEMU unit tests ({need}`BDR_0004`, {need}`SWR_LIBC_0011`,
{need}`SYS_LIBC_0001`).
```

### TSK_0035 — Complete Base <stdio.h>, <stdlib.h>, <string.h>, and <time.h>

```{task} Complete Base <stdio.h>, <stdlib.h>, <string.h>, and <time.h>
:id: TSK_0035
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0032, SWR_LIBC_0010

Add Base `<stdio.h>` `scanf*`, `getline`, `getdelim`, `dprintf`, `vdprintf`,
`asprintf`, `vasprintf`, `fmemopen`, `open_memstream`, `freopen`, `fgetpos`, and
`fsetpos`. Add `<stdlib.h>` `strtod`/`strtof`/`strtold`/`atof`, `aligned_alloc`,
`quick_exit`/`at_quick_exit`, `div`/`ldiv`/`lldiv`, `rand`/`srand`, `qsort_r`,
and `getsubopt`. Add `stpcpy`, `stpncpy`, `memmem`, `strerror_r`, `time`,
`difftime`, `gmtime*`, `localtime*`, `mktime`, `asctime*`, `ctime*`, `strftime`,
`clock`, and `timespec_get` ({need}`BDR_0004`, {need}`SWR_LIBC_0010`,
{need}`SYS_LIBC_0001`).
```

### TSK_0034 — Add Base signals, waitid, _Fork, popen/system, and <threads.h>

```{task} Add Base signals, waitid, _Fork, popen/system, and <threads.h>
:id: TSK_0034
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0031, SWR_PROC_0012

Add `_Fork`, `waitid`, `execl`, `execle`, `execlp`, `fexecve`, `popen`,
`pclose`, and `system`. Add `pause`, `sigsuspend`, `sigwait`, `sigwaitinfo`,
`sigtimedwait`, `sigqueue`, `sig2str`, `str2sig`, `strsignal`, `psignal`, and
`psiginfo`. Add C11 `<threads.h>`, remaining Base `pthread_*` and `sched_*`
helpers, and named `sem_open`/`sem_close`/`sem_unlink`. Add `sleep`, `time`,
`timeout`, `nohup`, and `sh` `wait` ({need}`BDR_0004`, {need}`SWR_PROC_0012`,
{need}`SYS_PROC_0001`, {need}`SYS_SIG_0001`).
```

### TSK_0033 — Add VFS links, permissions, FIFOs, and <sys/statvfs.h>

```{task} Add VFS links, permissions, FIFOs, and <sys/statvfs.h>
:id: TSK_0033
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0030, SWR_IPC_0012

Add `chmod*`, `chown*`, `faccessat`, `link*`, `symlink*`, `readlink*`, and
`mkfifo*` in `vfsserv` and `pipeserv`. Add `pread`, `pwrite`, `truncate`,
`posix_close`, `posix_getdents`, `scandir`, `alphasort`, `readdir_r`,
`<sys/statvfs.h>`, `remove`, and temporary-file helpers. Add file utilities
`chmod`, `chown`, `chgrp`, `ln`, `mkfifo`, `readlink`, `realpath`, and `touch`.
Also add `rmdir`, `df`, `du`, `dd`, `basename`, `dirname`, and `pathchk`
({need}`BDR_0004`, {need}`SWR_IPC_0012`).
```

### TSK_0032 — Add credentials, <pwd.h>, <grp.h>, and <sys/resource.h>

```{task} Add credentials, <pwd.h>, <grp.h>, and <sys/resource.h>
:id: TSK_0032
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0029, SWR_PROC_0011

Add process user, group, supplementary group, `nice`, and `rlimit` fields to
`pcb_t` with kernel syscalls. Add `<pwd.h>`, `<grp.h>`, `<sys/resource.h>`
(`getrlimit`, `setrlimit`), `getuid`/`setuid`/`geteuid`/`seteuid`,
`getgid`/`setgid`/`getegid`/`setegid`, `getgroups`, and `getlogin`/`getlogin_r`.
Add `id`, `logname`, `nice`, `renice`, and `sh` built-in commands `umask` and
`ulimit` ({need}`BDR_0004`, {need}`SWR_PROC_0011`).
```

### TSK_0031 — Add POSIX.1-2024 ps, sysconf/confstr/pathconf, and getconf

```{task} Add POSIX.1-2024 ps, sysconf/confstr/pathconf, and getconf
:id: TSK_0031
:status: done
:traces: BDR_0003, BDR_0004, ADR_0003, ADR_0028, SWR_PROC_0010

Add kernel `pcb_t` command metadata and read-only `FD_OP_PROC_LIST` snapshots
for Ring 3 `ps`. Add Base `<unistd.h>` `sysconf`, `confstr`, `pathconf`,
`fpathconf`, `gethostname`, `ctermid`, `ttyname`, `ttyname_r`, `tcgetsid`,
`tcgetwinsize`, and `tcsetwinsize` with no non-POSIX `_SC_*` names. Add `ps`,
`getconf`, `tty`, and `stty`. Change Gate 2 to count standard header macros
({need}`BDR_0004`, {need}`SWR_PROC_0010`).
```

### TSK_0025 — Boot secondary CPUs with ACPI MADT and add SMP spinlocks

```{task} Boot secondary CPUs with ACPI MADT and add SMP spinlocks
:id: TSK_0025
:status: done
:traces: ADR_0003, ADR_0022, ADR_0024, SWR_PROC_0009

Start secondary CPUs with `-smp 2` behind portable HAL interfaces (`INIT`/`SIPI`
and `GS.base` on `x86-64`). Lock `pmm`, `vmm`, `sched`, `ipc`, and `futex` data
in concurrent multi-core QEMU tests ({need}`SWR_PROC_0009`).
```

### TSK_0028 — Mount writable on-disk filesystem in vfsserv on /dev/blk

```{task} Mount writable on-disk filesystem in vfsserv on /dev/blk
:id: TSK_0028
:status: done
:traces: ADR_0003, ADR_0016, SWR_IPC_0011

Mount a writable on-disk filesystem (such as `ext2`) in `vfsserv` on `/dev/blk`.
Make sure that files and directories stay across QEMU boots
({need}`SWR_IPC_0011`).
```

### TSK_0024 — Add MMIO/DMA syscalls and Ring 3 PCI virtio-blk driver

```{task} Add MMIO/DMA syscalls and Ring 3 PCI virtio-blk driver
:id: TSK_0024
:status: done
:traces: ADR_0003, ADR_0008, ADR_0016, SWR_IPC_0010

Add `CAP_SYS_INTR` MMIO device maps, PCI configuration, and DMA buffer syscalls.
Make a Ring 3 PCI `virtio-blk` driver (`/dev/blk`) with IOAPIC IRQ pulses. Do
tests of sector persistence across QEMU boots ({need}`SWR_IPC_0010`).
```

### TSK_0030 — Add POSIX.1-2024 <math.h> and <fenv.h> with AVX2/FMA

```{task} Add POSIX.1-2024 <math.h> and <fenv.h> with AVX2/FMA
:id: TSK_0030
:status: done
:traces: ADR_0003, ADR_0026, SWR_LIBC_0009

Add `<fenv.h>` (`fegetround`, `fesetround`, float flags) and `<math.h>` (`sqrt`,
`fma`, float modes, IEEE-754 class macros, `exp`/`log`/`pow`, and trigonometric
functions such as `sin`/`cos`/`tan`/`asin`/`acos`/`atan`) with `x86-64-v3`
hardware `FMA`. Do tests in Gates 1 to 3 and QEMU ({need}`SWR_LIBC_0009`).
```

### TSK_0029 — Add x86-64-v3 boot gate, XSAVE/XRSTOR, and optional AVX-512

```{task} Add x86-64-v3 boot gate, XSAVE/XRSTOR, and optional AVX-512
:id: TSK_0029
:status: done
:traces: ADR_0024, ADR_0026, SWR_BOOT_0005

Add an initial `CPUID` check for `x86-64-v3` (`XSAVE`, `AVX`, `AVX2`, `FMA`,
`BMI1`/`BMI2`) that stops older CPUs on boot. Change `switch.S` to
`XSAVE`/`XRSTOR` with optional `AVX-512` `XCR0` checks. Compile Ring 3 with
`-march=x86-64-v3`. Add positive and negative QEMU tests
({need}`SWR_BOOT_0005`).
```

### TSK_0022 — Add TTY job control, ISIG (Ctrl-C), process groups, and utilities

```{task} Add TTY job control, ISIG (Ctrl-C), process groups, and utilities
:id: TSK_0022
:status: done
:traces: ADR_0003, ADR_0018, ADR_0021, SWR_PROC_0008

Add `ISIG` (`VINTR` to `SIGINT`) in `ttyserv`, process groups (`setpgid`,
`getpgid`, `setsid`, `tcgetpgrp`, `tcsetpgrp`), `waitpid(0)`/`-pgid`, and
`kill(-pgid)`. Add Ring 3 utilities (`mkdir`, `rm`, `cp`, `mv`, `uname`, `env`,
`wc`, `head`) for the interactive shell ({need}`SWR_PROC_0008`).
```

### TSK_0023 — Add primary libc Base headers and standard C utilities

```{task} Add primary libc Base headers and standard C utilities
:id: TSK_0023
:status: done
:traces: ADR_0003, WDR_0002, SWR_LIBC_0008

Record compiler freestanding headers in Gate 2 and add `<sys/utsname.h>`,
`<endian.h>`, `<sched.h>`, `<setjmp.h>`, `<sys/times.h>`, and `<fnmatch.h>`. Add
`atexit`, `qsort`, `bsearch`, `strtol`, `strtoul`, `getopt`, `alarm`, `rename`,
and `realpath` ({need}`SWR_LIBC_0008`).
```

### TSK_0027 — Add optional automatic LLVM code coverage pipeline

```{task} Add optional automatic LLVM code coverage pipeline
:id: TSK_0027
:status: done
:traces: ADR_0025, SWR_DOCS_0005

Add `-DMICROKERNEL_COVERAGE=ON` LLVM instrumentation, linker `__llvm_prf_*`
symbols, and a freestanding Raw Profile v8 writer. Send base64 records through
`arch_console_write()` with `SYS_COV_WRITE` and `test_runner.py --cov-out`. Add
`tools/coverage/generate_report.py` and `./scripts/env.sh coverage` for HTML,
LCOV, and text reports in `build-cov/` ({need}`SWR_DOCS_0005`).
```

### TSK_0026 — Isolate x86-64 platform code behind x86-64 HAL directories

```{task} Isolate x86-64 platform code behind x86-64 HAL directories
:id: TSK_0026
:status: done
:traces: ADR_0024, SWR_BOOT_0004

Move `x86-64` kernel, `libc`, and UART/RTC platform code into `x86-64`
directories behind a portable HAL. Configure CMake, QEMU, and test scripts with
`-DMICROKERNEL_ARCH=x86-64`. Keep `x86-64` as the only active target
({need}`SWR_BOOT_0004`).
```

### TSK_0020 — Add pselect and multi-subsystem leak checks

```{task} Add pselect and multi-subsystem leak checks
:id: TSK_0020
:status: done
:traces: ADR_0003, WDR_0002, SWR_DOCS_0004

Add `<sys/select.h>` (`select`, `pselect`) through multi-server `ppoll()` with
Gate 1 to Gate 3 checks. Add kernel frame count and server object count checks.
Make sure that no leaks occur across `sh`, VFS, pipes, TTY, `AF_UNIX` sockets,
`SHM`, signals, and pthreads ({need}`SWR_DOCS_0004`).
```

### TSK_0021 — Add ACPI MADT/SPCR discovery and parameterized Ring 3 drivers

```{task} Add ACPI MADT/SPCR discovery and parameterized Ring 3 drivers
:id: TSK_0021
:status: done
:traces: ADR_0003, SWR_BOOT_0003, SWR_IPC_0008

Parse ACPI `MADT` IOAPIC bases, Interrupt Source Overrides (ISOs), and `SPCR` if
available. If `SPCR` is missing, use COM1 `0x3F8`/IRQ 4 as an alternative. Give
discovered `argv` (`-p`/`-i`) to `ttyserv` and `rtcdrv`. Send user
`stdout`/`stderr` TX (`OPOST`/`ONLCR`) through `ttyserv` with a safe
initial-boot alternative ({need}`SWR_BOOT_0003`).
```

### TSK_0017 — Make Ring 3 command shell (sh) and primary utilities

```{task} Make Ring 3 command shell (sh) and primary utilities
:id: TSK_0017
:status: done
:traces: ADR_0003, SWR_LIBC_0006

Add Ring 3 command shell (`sh`) and small primary utilities (`echo`, `cat`,
`ls`, `true`, `false`, `test`) for POSIX.1-2024 XCU. Include pipelines, file
redirections, `$'...'` syntax, `set -o pipefail`, and `read -d`
({need}`SWR_LIBC_0006`).
```

### TSK_0018 — Make Ring 3 AF_UNIX local sockets server and accept4

```{task} Make Ring 3 AF_UNIX local sockets server and accept4
:id: TSK_0018
:status: done
:traces: ADR_0003, SWR_IPC_0009

Add Ring 3 `sockserv` (`/dev/sock`), `<sys/socket.h>`, and `<sys/un.h>`
(`socket`, `socketpair`, `bind`, `listen`, `accept`, `accept4` with
`SOCK_CLOEXEC` and `SOCK_NONBLOCK`, `connect`, `send`, `recv`) with multi-server
`ppoll()` ({need}`SWR_IPC_0009`).
```

### TSK_0019 — Add POSIX buffered stdio, env, execvp, and primary C17 headers

```{task} Add POSIX buffered stdio, env, execvp, and primary C17 headers
:id: TSK_0019
:status: done
:traces: ADR_0003, SWR_LIBC_0007

Add `<ctype.h>`, `<assert.h>`, `<inttypes.h>`, `<strings.h>`, and `<limits.h>`
POSIX limits. Add buffered `FILE` I/O (`fopen`, `fdopen`, `fclose`, `fread`,
`fwrite`, `fgets`, `fseek`, `fileno`), `setenv`, `unsetenv`, `execv`, `execvp`,
`strdup`, `strstr`, and `strerror` ({need}`SWR_LIBC_0007`).
```

### TSK_0016 — Make Ring 3 serial TTY server, termios, and multi-server ppoll

```{task} Make Ring 3 serial TTY server, termios, and multi-server ppoll
:id: TSK_0016
:status: done
:traces: ADR_0003, SWR_IPC_0008

Add Ring 3 `ttyserv` (`/dev/tty`) with COM1 IRQ 4 pulses, `<termios.h>`,
`isatty`, and synchronous `stdin` `read()`. Add multi-server `ppoll()` dispatch
across pipes, VFS, and TTY descriptors ({need}`SWR_IPC_0008`).
```

### TSK_0012 — Add option-gated POSIX memory extensions (SHM, ML, MLR)

```{task} Add option-gated POSIX memory extensions (SHM, ML, MLR)
:id: TSK_0012
:status: done
:traces: ADR_0003, SWR_MEM_0005

Add kernel shared-frame `MAP_SHARED` memory for `shm_open`/`shm_unlink` (`SHM`).
Add `mlock`, `munlock`, `mlockall`, and `munlockall` (`ML`/`MLR`) behind
standard `_POSIX_*` macros with QEMU and Gate 2 tests ({need}`SWR_MEM_0005`).
```

### TSK_0015 — Make Ring 3 VFS server with bootfs, tmpfs, stat, and dirent

```{task} Make Ring 3 VFS server with bootfs, tmpfs, stat, and dirent
:id: TSK_0015
:status: done
:traces: ADR_0003, SWR_IPC_0007

Add Ring 3 `vfsserv` (`/dev/vfs`) that gives read-only `bootfs` and writable
`tmpfs`. Add `<sys/stat.h>`, `<dirent.h>`, `open`/`openat`, `lseek`,
`ftruncate`, `stat`/`fstat`, `mkdir`, `unlink`, `chdir`, and `getcwd`
({need}`SWR_IPC_0007`).
```

### TSK_0014 — Add mmap-backed thread-safe malloc and free allocator

```{task} Add mmap-backed thread-safe malloc and free allocator
:id: TSK_0014
:status: done
:traces: ADR_0003, SWR_MEM_0006

Replace the static 1 MiB linear arena in `libc/src/stdlib.c` with a thread-safe
`mmap`/`munmap` slab allocator. Release memory on `free`, `realloc`, and
`reallocarray` ({need}`SWR_MEM_0006`).
```

### TSK_0013 — Add full 4-gate POSIX.1-2024 compatibility harness

```{task} Add full 4-gate POSIX.1-2024 compatibility harness
:id: TSK_0013
:status: done
:traces: WDR_0002, SWR_DOCS_0003

Connect automatic `issue8-manifest.tsv` symbol diff reports and cancellation
call graph checks into CTest with `posix.headers` and `posix.async_signal_safe`
({need}`SWR_DOCS_0003`).
```

### TSK_0011 — Add POSIX.1-2024 Base target functions and C11/C17 headers

```{task} Add POSIX.1-2024 Base target functions and C11/C17 headers
:id: TSK_0011
:status: done
:traces: ADR_0003, ADR_0014, SWR_LIBC_0005

Add `strlcpy`, `strlcat`, `reallocarray`, `getentropy`, and `secure_getenv` with
`-D_POSIX_C_SOURCE=202405L`, plus `<stdatomic.h>`, `<stdalign.h>`, and
`<uchar.h>` with QEMU and CTest tests ({need}`SWR_LIBC_0005`).
```

### TSK_0010 — Add pthread cancellation points and thread-safe <stdio.h> mutexes

```{task} Add pthread cancellation points and thread-safe <stdio.h> mutexes
:id: TSK_0010
:status: done
:traces: ADR_0003, ADR_0013, SWR_LIBC_0004

Add `pthread_cancel`, `pthread_setcancelstate`, `pthread_setcanceltype`,
`pthread_testcancel`, and `<stdio.h>` stream lock functions (`flockfile`,
`funlockfile`) with QEMU and CTest tests ({need}`SWR_LIBC_0004`).
```

### TSK_0009 — Add POSIX.1-2024 Base target asynchronous I/O (<aio.h>)

```{task} Add POSIX.1-2024 Base target asynchronous I/O (<aio.h>)
:id: TSK_0009
:status: done
:traces: ADR_0003, ADR_0012, SWR_IPC_0005

Add `<aio.h>` (`aio_read`, `aio_write`, `aio_error`, `aio_return`, `aio_cancel`,
`aio_fsync`, `aio_suspend`, `lio_listio`) with Ring 3 worker threads or servers.
Keep `<mqueue.h>` behind `_POSIX_MESSAGE_PASSING` ({need}`SWR_IPC_0005`).
```

### TSK_0007 — Add POSIX.1-2024 target fork, execve, and pipe2/dup3/ppoll

```{task} Add POSIX.1-2024 target fork, execve, and pipe2/dup3/ppoll
:id: TSK_0007
:status: done
:traces: ADR_0003, ADR_0011, SWR_PROC_0004, SWR_IPC_0004

Make `fork` on full-address-space `VMCloneCow` and `execve` from `boot.tar`. Add
process file descriptors and `pipe2`/`dup3`/`ppoll` with QEMU and CTest tests
({need}`SWR_PROC_0004`, {need}`SWR_IPC_0004`).
```

### TSK_0008 — Move older scaffold documents into Sphinx-Needs

```{task} Move older scaffold documents into Sphinx-Needs
:id: TSK_0008
:status: done
:traces: WDR_0009, ADR_0001, CNV_0005, CNV_0006

Move all unique milestones, decisions (`ADR-1` through `ADR-19`), conventions,
vision rules, and context from the five older documents into Sphinx-Needs. Point
governance and skills to the new records, keep `docs/THIRD-PARTY-NOTICES.md`,
and remove the five older files ({need}`WDR_0009`).
```

### TSK_0006 — Add POSIX.1-2024 target pthreads, semaphores, and FS.base TLS

```{task} Add POSIX.1-2024 target pthreads, semaphores, and FS.base TLS
:id: TSK_0006
:status: done
:traces: ADR_0003, ADR_0010, SWR_PROC_0005

Add thread-local `FS.base` TLS, `<pthread.h>` (`pthread_create`, `pthread_join`,
mutexes, `pthread_cond_*`, `pthread_cond_clockwait`), and `<semaphore.h>`
(`sem_*`) on kernel wait queues ({need}`SWR_PROC_0005`).
```

### TSK_0005 — Add POSIX.1-2024 target monotonic clocks and timers

```{task} Add POSIX.1-2024 target monotonic clocks and timers
:id: TSK_0005
:status: done
:traces: ADR_0003, ADR_0009, SWR_PROC_0006

Add kernel monotonic and realtime clock syscalls and `<time.h>`
(`clock_gettime`, `clock_settime`, `clock_nanosleep`, `timer_create`,
`timer_settime`) for `CLOCK_MONOTONIC` and `CLOCK_REALTIME`
({need}`SWR_PROC_0006`).
```

### RDM_0002 — Milestone 6: Interrupts and user-space drivers

```{roadmap} Milestone 6: Interrupts and user-space drivers
:id: RDM_0002
:status: done
:traces: SYS_IPC_0001, SWR_IPC_0004, SWR_IPC_0005, SWR_IPC_0006, ADR_0008

This milestone sends hardware interrupt events as IPC messages
(`AttachIntrEvent`). It adds `IOPLSet` and multi-buffer `ReadMsgV`/`WriteMsgV`
and operates a Ring 3 QEMU device driver ({need}`SYS_IPC_0001`).
```

### TSK_0004 — Add Milestone 6 interrupts, port I/O, and Ring 3 driver

```{task} Add Milestone 6 interrupts, port I/O, and Ring 3 driver
:id: TSK_0004
:status: done
:traces: SYS_IPC_0001, SWR_IPC_0004, SWR_IPC_0006, ADR_0008

Add `AttachIntrEvent`, `IntrUnmask`, `IOPLSet`, and multi-buffer
`ReadMsgV`/`WriteMsgV`. Do tests of a Ring 3 QEMU device driver in headless QEMU
({need}`SYS_IPC_0001`, {need}`SWR_IPC_0004`).
```

### RDM_0001 — Milestone 5: Processes and memory syscalls

```{roadmap} Milestone 5: Processes and memory syscalls
:id: RDM_0001
:status: done
:traces: SYS_PROC_0001, SYS_MEM_0001, SWR_MEM_0004, SWR_PROC_0004, ADR_0007

This milestone adds user-space process creation (`ProcCreate`), virtual memory
maps (`VMMap`, `VMUnmap`), copy-on-write clones (`VMCloneCow`), and parent
exit-code collection ({need}`SYS_PROC_0001`, {need}`SYS_MEM_0001`).
```

### TSK_0002 — Add Milestone 5 process and memory syscalls

```{task} Add Milestone 5 process and memory syscalls
:id: TSK_0002
:status: done
:traces: SYS_PROC_0001, SYS_MEM_0001, SWR_MEM_0004, SWR_PROC_0004, ADR_0007

Add `ProcCreate`, `VMMap`, `VMUnmap`, `VMCloneCow`, child exit-code reports, and
automatic QEMU tests to prepare for POSIX `mmap` and `waitpid`
({need}`SWR_MEM_0004`, {need}`SWR_PROC_0004`).
```

### TSK_0003 — Align signal ABI, masks, and SIGKILL/SIGSTOP rules

```{task} Align signal ABI, masks, and SIGKILL/SIGSTOP rules
:id: TSK_0003
:status: done
:traces: ADR_0003, ADR_0006, SWR_SIG_0003, SWR_SIG_0004

Add `<signal.h>` with POSIX `sigaction` and `kill`, and reject `SIGKILL` and
`SIGSTOP` in `sys_sigaction`. Keep `blocked_signals` in `sig_frame_t` and do a
check of async-signal-safety ({need}`SWR_SIG_0003`, {need}`SWR_SIG_0004`).
```

### TSK_0001 — Align libc headers and thread-local errno to POSIX.1-2024

```{task} Align libc headers and thread-local errno to POSIX.1-2024
---
id: TSK_0001
status: done
traces: >
  BDR_0003, ADR_0003, ADR_0005, SWR_LIBC_0002, SWR_LIBC_0003, SWR_DOCS_0003
---

Remove `<sys/microkernel.h>` leakage from `<unistd.h>` and set `_POSIX_VERSION`
and `_POSIX2_VERSION` to `202405L`. Add `<errno.h>` with thread-local `errno`
and the standalone header gate ({need}`SWR_LIBC_0002`, {need}`SWR_LIBC_0003`,
{need}`SWR_DOCS_0003`).
```

### RDM_0004 — Milestone 4: Threads and signals

```{roadmap} Milestone 4: Threads and signals
:id: RDM_0004
:status: done
:traces: SYS_PROC_0001, SYS_SIG_0001

This milestone adds `NewThread`, `ThreadReset`, `ThreadGetCtx`, and
kernel-allocated user stacks. It sends Ring 3 signal frames, `kill` with `EINTR`
wakeup, and default process stop, and `sigtest` does tests of these interfaces
({need}`SYS_PROC_0001`, {need}`SYS_SIG_0001`).
```

### RDM_0005 — Milestone 3: Messages between processes

```{roadmap} Milestone 3: Messages between processes
:id: RDM_0005
:status: done
:traces: SYS_IPC_0001

This milestone adds priority-ordered channels, `SendMsg`, `ReceiveMsg`,
`ReplyMsg`, and priority inheritance. It adds connections, permission checks on
copies between address spaces, the `sysproc` name registry, and
`ipcserv`/`ipccli` echo tests ({need}`SYS_IPC_0001`).
```

### RDM_0006 — Milestone 2: User processes

```{roadmap} Milestone 2: User processes
:id: RDM_0006
:status: done
:traces: SYS_PROC_0001, SYS_LIBC_0001

This milestone adds the four-step build, small freestanding `libc`, and
`syscall`/`sysret` dispatch. It adds the preemptive scheduler, ELF loader, and
Ring 3 `sysproc` loaded from `boot.tar` ({need}`SYS_PROC_0001`,
{need}`SYS_LIBC_0001`).
```

### RDM_0007 — Milestone 1: Boot and memory

```{roadmap} Milestone 1: Boot and memory
:id: RDM_0007
:status: done
:traces: SYS_BOOT_0001, SYS_MEM_0001

This milestone adds the Podman Clang/CMake build container, GRUB Multiboot2
higher-half boot, and the bitmap physical memory manager. It adds the W^X
virtual memory manager, GDT, IDT, PIT-calibrated LAPIC timer, and QEMU test
harness ({need}`SYS_BOOT_0001`, {need}`SYS_MEM_0001`).
```
