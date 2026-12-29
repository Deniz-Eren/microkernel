## Purpose

This file records the important changes of `microkernel`. The format obeys [Keep
a Changelog](https://keepachangelog.com).

## Structure

- The `## [Unreleased]` section is at the top. Releases follow that section in
  newest-first sequence (git commit sequence).
- Each section uses level 3 category titles: `### Added`, `### Changed`, `###
  Deprecated`, `### Removed`, `### Fixed`, and `### Security`. Put a title into
  this file only when the section has content for that title.

## Format Rules

- Use `## [x.y.z] - YYYY-MM-DD` for each release title.
- Put the entries in each category in newest-first sequence (git commit
  sequence).
- Write each entry as one or more full sentences with a period at the end.

## [Unreleased]

### Added

- Added Doxygen source HTML under `build/docs/doxygen/`, the Doxygen tagfile
  `build/docs/doxygen/doxygen.tag`, and the source link map
  `build/docs/doxygen-links.json`. Sphinx HTML links `need-code-trace` source
  references to the Doxygen pages and exports
  `build/docs/needs/needs-links.json`. The AIR review app uses its native
  external link options for Sphinx-Needs and Doxygen links (`SWR_DOCS_0010`,
  `COMP_DOCS_0007`, `VER_DOCS_0012`).

### Changed

- Unified the QEMU serial harness in `tests/test_runner.py` for `x86-64` and
  `arm64` with one tagged `scripts/qemu-expects.txt` manifest, default
  fail-on-fail, isolated temporary block images, and crash diagnostics.
  Registered `boot.x86_64` in CTest, removed the direct QEMU run from
  `scripts/build-agent.sh`, aligned `usbtest` static linking, and added the
  `arm64-cov` preset (`TSK_0283`).
- Reorganized `docs/records/ROADMAP.md` and `docs/records/TASKS.md` around the
  approved AIR review decisions. Added `RDM_0015` for foundational hardening and
  `RDM_0016` for verification, build, and documentation foundation, moved
  completed `RDM_0011` to `docs/records/HISTORY.md`, and added summarized
  feature tasks `TSK_0283` through `TSK_0304` with detailed plans under
  `docs/records/tasks/`. Added `docs/records/tasks/` support to Sphinx, the
  needs auditor, `scripts/env.sh task`, and `CNV_0009`.
- Added `config/PROJECT_VERSION` as the single project version source across
  root `CMakeLists.txt`, `docs/CMakeLists.txt`, `libc/src/utsname.c` (`uname
  -r`), library versioning, and CPack filenames (`ADR_0067`, `TSK_0277`). Split
  the 15 native microkernel ABI and Ring 3 server IPC headers (`sys/*.h`) plus
  architecture ABI headers (`sys/arch/{cpu,syscall}.h`) into top-level
  `include/`, removed Clang internal resource header copies from
  `${SYSROOT_DIR}/usr/include`, and versioned all static and shared libraries
  (`libc`, `libz`, `libcrypto`, `libssl`) as `<name>.<ext>.<M>.<m>.<p>` with
  relative minor, major, and raw symbolic links (`libc.so` uses SONAME
  `libc.so.<M>`).
- Rewrote `README.md` into a concise, diagram-backed project overview that
  covers real-time, low-latency microkernel architecture, dual-architecture
  `x86-64` and `arm64` parity, Lean 4 and LLVM IR formal verification, the four
  automated coverage suites, and board-neutral HIL, linking to `docs/manual/`
  and specialized verification documents for full technical detail.
- Widened Sphinx HTML documentation pages fluidly up to `1280px` above the
  Alabaster `940px` sidebar breakpoint, added click-to-expand Mermaid lightbox
  viewing and compact flowchart spacing in `config/sphinx/readme_include.py`,
  and updated `AGENTS.md` with the breadth-versus-depth `TD`/`LR` Mermaid
  direction rule. Updated shallow, wide flowcharts (`coverage.md`, `ipc.md`,
  `ADR_0041`, `ADR_0044`, `ADR_0046`, `ADR_0053`) to `flowchart LR` with wrapped
  labels and stacked unconnected subgraph siblings in `ADR_0024` with `~~~`.
- Modularized the build system out of the monolithic root `CMakeLists.txt` into
  dedicated `cmake/` helpers and subdirectory `CMakeLists.txt` files
  (`TSK_0275`). Moved shared Ring 3, Ring 0, port, and packaging rules into
  `cmake/{UserTargets,KernelTargets,Ports,BootImages}.cmake`, moved stage builds
  into `libc/`, `libc/ldso/`, `kernel/`, and `servers/`, and moved all test
  targets and CTest registrations into `tests/` (`tests/kernel/`, `tests/boot/`,
  `tests/posix/`, `tests/arch/`, `tests/coverage/`, `tests/hil/`, and existing
  `tests/<suite>/` files). Updated `docs/skills/cmake/SKILL.md`,
  `docs/00-overview/codebase-map.md`, and
  `docs/60-verification/formal-verification.md` with the modular CMake layout,
  formal vector build order, and Lean `MemEvent` QEMU trace replay rationale.
- Separated production `kernel.elf` from symmetric `kernel-test.elf` across
  `x86-64` and `arm64` and achieved full Ring 3 test parity (`ADR_0066`,
  `TSK_0274`). Compiled unmodified Ring 0 modules into shared `kernel_objs`,
  moved Ring-0-only tests (`test_wx.c`, `test_watchdog.c`, and Lean 4 `MemEvent`
  trace replay `test_watchdog_lean.c`) under `tests/kernel/arch/<arch>/`, and
  retired the eight redundant bring-up self-tests plus
  `kernel/arch/arm64/selftest.S` from production `kernel/arch/arm64/main.c`.
  Added shared Ring 3 parity tests (`tests/proctest/test_pmm_kheap.c`,
  `tests/ipccli/test_ipc_edge.c`, `tests/smptest/test_sched_prio.c`) covering
  PMM reclamation, `kheap` reuse, IPC priority inheritance, IPC `EFAULT`,
  `SendPulse`, `SYS_FUTEX`, and `sched_yield`/priority preemption on both
  architectures, and fixed huge-page splitting and read-only PTE walks in
  `kernel/arch/x86-64/vmm.c`.
- Clarified formal verification methodology, Mermaid diagram rendering, and Lean
  model naming (`CNV_0008`, `RDM_0014`). Expanded
  `docs/00-overview/formal-verification.md` with manual-vs-automated
  verification responsibilities, mandatory human audit boundaries, the
  end-to-end verification gate, and TCB boundaries, linked `Lean 4 IR Proof` to
  `VER_ (formal)`, and moved planned rollout phases into `RDM_0014` in
  `docs/records/ROADMAP.md`. Switched `config/sphinx/readme_include.py` from
  `<pre class="mermaid">` to `<div class="mermaid">` with Alabaster-safe CSS and
  split formal verification Mermaid node labels onto multiple lines. Renamed
  `formal/Design/Kernel/Arch/Arm64/Watchdog.lean` to `WatchdogModel.lean` and
  updated `<Module>Model.lean` references across Lean sources, `CNV_0008`, docs,
  and unit tests.
- Restructured documentation index files and `formal/` libraries (`ADR_0065`,
  `CNV_0008`, `TSK_0273`). Moved `docs/README.md` to
  `docs/00-overview/authoring.md` (included in Sphinx) and renamed
  `formal/README.md` to `formal/index.md` so root `README.md` is the sole
  `README.md`. Separated `formal/` into `formal/Common/`, `formal/Canonical/`,
  `formal/Design/` (moving `formal/Kernel/` to `formal/Design/Kernel/` with
  colocated `<Module>Spec.lean` internal specifications), and top-level
  `formal/ExportNeeds.lean`. Split Pilot 1 across
  `formal/Canonical/BCM2711/PMWatchdog.lean` (`SWR_BOOT_0013`) and
  `formal/Design/Kernel/Arch/Arm64/WatchdogSpec.lean` (`SWR_BOOT_0012`,
  `SWR_BOOT_0014`, `SWR_BOOT_0015`), updated `tools/llvm-lean/llvm_lean.cpp`,
  and extended `tools/formal/check_formal.py` to check `SWR_` completeness
  across both `Canonical/` and `Design/`.
- Refactored the `formal/` workspace to a scalable module-centric layout and
  renamed `tools/llvm-lifter/` to `tools/llvm-lean/` (`ADR_0064`, `CNV_0008`,
  `TSK_0272`). Replaced `formal/Models/`, `formal/Proofs/`, and `formal/Tools/`
  with mirrored directories (`formal/Kernel/Arch/Arm64/`,
  `formal/Specs/BCM2711/`), `<Module><Type>.lean` suffixes, and uppercase
  acronyms (`WatchdogIRProof.lean`, `PMWatchdog.lean`). Added
  `formal/cmake/FormalHelpers.cmake`, mirrored leaf `CMakeLists.txt` files,
  `copy_if_different` outputs under `build/formal/ir/` and
  `build/formal/vectors/`, zero-link `lake env lean --run` exporters,
  declarative `-- manifest::` audits with fail-closed `SWR_` completeness checks
  in `tools/formal/check_formal.py`, `tools/llvm-lean/CMakeLists.txt`, and
  dedicated unit tests in `tests/formal/test_check_formal.py` (`formal.unit`).
- Hardened the `ttyserv` line discipline for raw-mode timing: non-canonical
  reads enforce all four `VMIN` and `VTIME` cases (a bare `Esc` returns within
  the inter-byte timeout and a fast escape sequence returns together), the byte
  path implements `IXON` with `IXANY` and `IXOFF` flow control, and output
  processing expands tabs with the new `TABDLY`, `TAB0`, `TAB3`, and `OXTABS`
  constants in `<termios.h>` while tracking the output column under `OPOST`.
### Added

- Added standalone host-side Debian SDK packaging (`sdk/`, `ADR_0067`,
  `TSK_0277`) with `./scripts/env.sh [--arch <arch>] package` producing
  versioned, co-installable `Architecture: all` installers
  (`microkernel-dev-<arch>_<ver>_all.deb` with clean UAPI and `libc` headers,
  `crt0.o`, versioned libraries, linker scripts, `arm64` bare-metal builtins,
  relocatable `MicrokernelToolchain.cmake` and `MicrokernelConfig.cmake`,
  `microkernel-<arch>-cc`, `pkg-config` metadata, standalone Ring 3 IPC server
  example, and the user manual under `/usr/share/doc/microkernel-dev-<arch>/`,
  plus optional `microkernel-ports-dev-<arch>_<ver>_all.deb` for `zlib` and
  OpenSSL). Added CTest `sdk.deb_build` (`tests/sdk/test_deb_sdk.py`) and manual
  page `docs/manual/getting-started/sdk-development.md`.
- Added multi-layer formal verification coverage reporting (`formal.coverage`,
  `TSK_0276`) and a unified verification coverage guide
  (`docs/60-verification/coverage.md`). Added `formal/ExportCoverage.lean` to
  inspect compiled `Lean.Environment` `.olean` modules into
  `build/formal/coverage-lean.json`, emitted `build/formal/formal-meta.json`
  from `formal/cmake/FormalHelpers.cmake`, and implemented `check_formal.py
  coverage` (`build/formal/formal-coverage.txt`) covering `.tsv` manifests,
  `Canonical/` and `Design/*Spec` predicate proofs, C-to-Design module matrix,
  LLVM IR equivalence proofs, exported vector wiring, and optional `llvm-cov`
  cross-references, with falsifiable unit tests in
  `tests/formal/test_check_formal.py`. Documented formal coverage,
  `posix.symbol_diff`, LLVM C coverage, and Sphinx-Needs traceability in
  `docs/60-verification/coverage.md`.
- Added the fail-closed LLVM 14 IR-to-Lean 4 extractor in
  `tools/llvm-lifter/llvm_to_lean.cpp`, built into `build/formal/llvm-lifter` by
  `formal/CMakeLists.txt` with `formal.lifter_fail_closed` CTest checks under
  `SWR_DOCS_0009`, `COMP_DOCS_0006`, and `VER_DOCS_0011`. Lifted `clang -O3
  -emit-llvm` IR from unmodified `kernel/arch/arm64/watchdog.c` into
  `build/formal/lake-ws/Extracted/` and proved bit-for-bit equivalence with
  `Models.Kernel.Arch.Arm64.Watchdog` and refinement of
  `Specs.Bcm2711.PmWatchdog` with zero `sorry` in
  `formal/Proofs/Kernel/Arch/Arm64/WatchdogIrProof.lean` under `VER_BOOT_0015`
  (`TSK_0271`).
- Completed Pilot 1 formal verification for `kernel/arch/arm64/watchdog.c`:
  added `formal/Specs/Bcm2711/PmWatchdog.lean` with automated `.tsv` manifest
  checks (`formal.manifest_audit`),
  `formal/Models/Kernel/Arch/Arm64/Watchdog.lean`, and zero-`sorry` refinement
  proofs in `formal/Proofs/Kernel/Arch/Arm64/WatchdogProof.lean`. Exported
  fine-grained `SWR_BOOT_0012` through `SWR_BOOT_0015` from Lean 4 into
  Sphinx-Needs and tagged both Lean and C sources. Generated 8 differential test
  vectors in `build/formal/watchdog_vectors.h` and verified unmodified
  `arm64_watchdog_kick()` in QEMU `-M raspi4b` under `VER_BOOT_0013` and
  `VER_BOOT_0014` (`TSK_0270`).
- Added the pinned Lean 4 (`v4.36.0`) toolchain to `Containerfile` and created
  the top-level `formal/` workspace (`Specs/`, `Models/`, `Proofs/`, `Tools/`,
  and `CMakeLists.txt`). CMake builds `formal/` out of source into
  `build/formal/` with a symlinked Lake workspace. Wired `build/formal/` into
  `scripts/env.sh`, `scripts/build-agent.sh`, `scripts/hooks/pre-commit`, and
  Sphinx `needs_external_needs`. Added `.lean` markers, `*Proof.lean` proof-file
  checks, in-code `SWR_` tags, and the `formal` method tag under
  `SWR_DOCS_0008`, `COMP_DOCS_0005`, and `VER_DOCS_0010` (`TSK_0269`).
- Added the formal verification methodology, governance records, and roadmap for
  building a provable `microkernel` implementation: high-level overview in
  `docs/00-overview/formal-verification.md`, detailed workflow specification in
  `docs/60-verification/formal-verification.md`, workflow decision `WDR_0017`,
  architecture decision `ADR_0063`, hybrid `SWR_` traceability notes in
  `CNV_0001` and `SWR_BOOT_0007`, roadmap item `RDM_0014`, and follow-on tasks
  for the Lean 4 toolchain, `kernel/arch/arm64/watchdog.c` Pilot 1, and
  fail-closed LLVM IR lifting (`TSK_0268`).
- Added the POSIX.1-2024 `wcwidth` and `wcswidth` interfaces in `<wchar.h>` with
  sorted Unicode range tables and binary search in `libc/src/wcwidth.c` for
  UTF-8 column widths of combining marks, format characters, narrow printable
  characters, and East Asian wide and fullwidth characters. The `libctest` QEMU
  verdict covers the null, control, surrogate, combining, box drawing, CJK,
  truncation, and non-printable rejection paths under `SWR_LIBC_0078` and
  `VER_LIBC_0076` (`TSK_0238`).
- Added the POSIX.1-2024 `fsync` cancellation point in `<unistd.h>` with the
  `VFS_OP_FSYNC` IPC operation, the vfsserv ext2 flush path that commits the
  file inode, superblock, group descriptor, and bitmaps through `/dev/blk`, and
  the `aio_fsync` wiring to the real `fsync` on the AIO worker thread, and the
  `sysconf(_SC_FSYNC)` support value. The `ext2test` fsync verdicts, the ext2
  flush counter check over `VFS_OP_STATS`, and the two-boot `ipc.vfs_persist`
  marker check cover the error paths and the cross-reboot durability under
  `SWR_LIBC_0077` and `VER_LIBC_0075` (`TSK_0237`).
- Added the POSIX.1-2024 XCU `logname` test suite
  (`tests/utilstest/test_logname.c`) with the default output and `--` form, the
  ignored `LOGNAME` variable, the unknown option, trailing operand, and operand
  after `--` error paths with status `1`, the closed `stdout` diagnostic, the
  unread `stdin` pipe, the `V1_chap08` environment variables, and inherited
  `SIG_IGN` dispositions under `SWR_LIBC_0076` and `VER_LIBC_0074`. The
  `logname` utility now targets full compatibility with the interfaces from the
  XCU specification and prints the `getlogin()` login name (`TSK_0151`).
- Added the POSIX.1-2024 XCU `pathchk` test suite
  (`tests/utilstest/test_pathchk.c`) with default-mode file system checks, `-p`
  portable character set and limit boundaries, `-P` empty pathname and
  leading-hyphen checks, the combined `-pP` and `-Pp` options, the `--`
  end-of-options form, multiple operand processing, the unknown option and
  missing operand error paths with status `1`, the `V1_chap08` environment
  variables, and inherited `SIG_IGN` dispositions under `SWR_LIBC_0075` and
  `VER_LIBC_0073`. The `pathchk` utility now targets full compatibility with the
  interfaces from the XCU specification, checks the underlying file system by
  default, and applies the portable checks independently of the file system
  (`TSK_0173`).
- Added the POSIX.1-2024 XCU `mkfifo` test suite
  (`tests/utilstest/test_mkfifo.c`) with single and multiple FIFO creation, a
  write and read round-trip through a created FIFO, default `umask` application,
  `-m` octal and symbolic modes relative to `a=rw` with repeated `-m` last wins,
  exact modes without `umask` stripping, the `--` end-of-options form with a
  leading-hyphen operand name, the usage, invalid mode, existing file, and
  missing parent error paths with status `1`, the `V1_chap08` environment
  variables, and inherited `SIG_IGN` dispositions under `SWR_LIBC_0074` and
  `VER_LIBC_0072`. The `mkfifo` utility now targets full compatibility with the
  interfaces from the XCU specification, applies `-m` modes exactly without
  `umask` stripping, and masks the default `0666` mode with the process `umask`
  (`TSK_0160`).
- Added the POSIX.1-2024 XCU `mkdir` test suite (`tests/utilstest/test_mkdir.c`)
  with single and multiple directory creation, left-to-right operand order,
  default `umask` application, `-m` octal and symbolic modes with repeated `-m`
  last wins, `-p` nested creation with repeated and trailing slashes, existing
  directory ignoring, restrictive `umask` parent creation, the `--`
  end-of-options form with a leading-hyphen operand name, the usage, invalid
  mode, empty operand, existing file, and missing parent error paths with status
  `1`, the `V1_chap08` environment variables, and inherited `SIG_IGN`
  dispositions under `SWR_LIBC_0073` and `VER_LIBC_0071`. The `mkdir` utility
  now targets full compatibility with the interfaces from the XCU specification,
  applies `-m` modes exactly without `umask` stripping, gives `-p` intermediate
  parents the default mode with `u+wx`, and rejects non-directory path
  components (`TSK_0159`).
- Added the POSIX.1-2024 XCU `rmdir` test suite (`tests/utilstest/test_rmdir.c`)
  with left-to-right operand order, the `-p` parent walk with repeated and
  trailing slashes, the `--` end-of-options form with a leading-hyphen operand
  name, the usage diagnostics and the non-empty parent, regular file, missing
  path, and symlink error paths with status `1`, the `V1_chap08` environment
  variables, and inherited `SIG_IGN` dispositions under `SWR_LIBC_0072` and
  `VER_LIBC_0070`. The `rmdir` utility now targets full compatibility with the
  interfaces from the XCU specification, applies `rmdir()` to the exact operand
  before any slash stripping, and walks parent components with dynamic
  allocation (`TSK_0186`).
- Added the POSIX.1-2024 XCU `realpath` test suite
  (`tests/utilstest/test_realpath.c`) with canonical resolution of existing
  paths and symbolic links, the default `-E` expansion of a missing final
  component and dangling symlinks, the `-e` rejections, the last-option-wins
  precedence, the `--` end-of-options form, the usage and resolution error paths
  with status `1`, the closed `stdout` error path, the `V1_chap08` environment
  variables, and inherited `SIG_IGN` dispositions under `SWR_LIBC_0071` and
  `VER_LIBC_0069`. The `realpath` utility now targets full compatibility with
  the interfaces from the XCU specification, implements real `-E` and `-e`
  canonicalization with last-option-wins behavior, and reports `stdout` write
  errors with a diagnostic and exit status `1` (`TSK_0182`).
- Added the POSIX.1-2024 XCU `readlink` test suite
  (`tests/utilstest/test_readlink.c`) with absolute, relative, chained, and
  dangling symbolic links, the `-n` option in repeated forms, the `--`
  end-of-options form with a leading-hyphen link name, the usage diagnostics and
  link read error paths with status `1`, the closed `stdout` error path, the
  `V1_chap08` environment variables, and inherited `SIG_IGN` dispositions under
  `SWR_LIBC_0070` and `VER_LIBC_0068`. The `readlink` utility now targets full
  compatibility with the interfaces from the XCU specification, grows its link
  buffer dynamically without truncation, and reports `stdout` write errors with
  a diagnostic and exit status `1` (`TSK_0181`).
- Added the POSIX.1-2024 XCU `tty` test suite (`tests/utilstest/test_tty.c`)
  with a real PTY slave on `stdin`, the `--` end-of-options form, pipe and
  `/dev/null` `stdin` with the `not a tty` message and status `1`, unread
  `stdin` data, the unknown option, operand, and `--` operand usage diagnostics
  with status `2`, the closed `stdout` error path, the `V1_chap08` environment
  variables, and inherited `SIG_IGN` dispositions under `SWR_LIBC_0069` and
  `VER_LIBC_0067`. The `tty` utility now targets full compatibility with the
  interfaces from the XCU specification and reports `stdout` write errors with a
  diagnostic and exit status `2` (`TSK_0209`).
- Added full arm64 QEMU CTest parity with x86-64: the `posix.*`, `boot.*`,
  `ipc.*` (including `ipc.openssh_abi`, `ipc.sshd_e2e_arm64`, and
  `ipc.net_hostfwd_arm64`), `proc.*`, and `libc.*` suites all run in the
  `build/arm64` tree through `./scripts/build-agent.sh` (`TSK_0262`).
- Added full Ring 3 and Ring 0 coverage collection for arm64 in QEMU `-M
  raspi4b`: `./scripts/env.sh --arch arm64 coverage` boots the whole
  instrumented suite, the stresstest `COV_OP_DUMP_ALL` flush emits every Ring 3
  profile plus the kernel profile, and `el0test` joins the coverage `boot.tar`
  (`TSK_0262`).
- Added the POSIX.1-2024 XCU `true` test suite (`tests/utilstest/test_true.c`)
  with the bare synopsis, ignored operands, `--` and hyphenated operands, unread
  `stdin` data, the zero-byte redirected output file, closed `stdin` and
  `stdout`, the `V1_chap08` environment variables, inherited `SIG_IGN`
  dispositions, and the always-zero exit status with empty `stdout` and `stderr`
  under `SWR_LIBC_0068` and `VER_LIBC_0066`, and confirmed the existing `true`
  implementation against the XCU specification (`TSK_0207`).
- Added the POSIX.1-2024 XCU `tsort` test suite (`tests/utilstest/test_tsort.c`)
  with the DAG ordering, self-pairs, duplicate edges, empty inputs, the `file`
  operand, the `stdin` default and `-` forms, the `--` end-of-options form, the
  odd token count, cycle detection with a deterministic break, the `-w`
  cycle-count exit status with the `124` cap, and option, operand, environment,
  stream, and signal checks under `SWR_LIBC_0067` and `VER_LIBC_0065`, and
  upgraded `tsort` toward full interface compatibility with the XCU
  specification with locale initialization, `getopt()` option parsing, distinct
  token stream states with `SIZE_MAX` overflow guards, and input and output
  error checks (`TSK_0208`).
- Added the POSIX.1-2024 XCU `sleep` test suite (`tests/utilstest/test_sleep.c`)
  with the synopsis and `--` end-of-options forms, immediate and measured
  durations, strict `time` operand rejection, `SIGALRM` exit-status-`0`
  handling, the inherited `SIG_IGN` disposition, default asynchronous signal
  termination, and `V1_chap08` environment checks under `SWR_LIBC_0066` and
  `VER_LIBC_0064`, and upgraded `sleep` toward full interface compatibility with
  the XCU specification with locale initialization, usage diagnostics, strict
  operand parsing, and `nanosleep()` restart and `SIGALRM` handling
  (`TSK_0191`).
- Added the POSIX.1-2024 XCU `uname` test suite (`tests/utilstest/test_uname.c`)
  with the default form, the single `-s`, `-n`, `-r`, `-v`, and `-m` options,
  the `-a` form, grouped, repeated, and reordered options with the fixed print
  order, the `--` end-of-options form, and option, operand, environment, stream,
  and signal checks under `SWR_LIBC_0065` and `VER_LIBC_0063`, and upgraded
  `uname` toward full interface compatibility with the XCU specification with
  locale initialization, usage diagnostics with strict operand rejection, and
  `uname()` and `stdout` write error checks (`TSK_0214`).
- Added the arm64 OpenSSH Portable cross-compilation (`cmake/openssh.cmake`):
  `sshd`, `sshd-session`, and `ssh-keygen` build for x86-64 and arm64 as
  `ET_DYN` PIE images with PT_INTERP `/boot/ld.so` against shared `libc.so`,
  `libcrypto.so.3`, and `libz.so.1`, install into the per-architecture sysroot
  and `boot.tar`, and pass AArch64 `ELF64` dynamic ABI checks with 4 KiB load
  segment alignment under `COMP_IPC_0021` (`TSK_0261`).
- Added the OpenSSH arm64 QEMU tests: the new `sshtest` bootfs test
  (`tests/sshtest/test_ssh.c`) runs `/boot/ssh-keygen` in the guest and verifies
  Ed25519 and RSA-2048 key generation, public key lines, and fingerprint
  decoding on both architectures, and the `ipc.sshd_e2e_arm64` CTest replays the
  full sshd end-to-end client flow (Ed25519, RSA, ECDSA, `zlib@openssh.com`
  compression, password, and PTY) on `-M raspi4b` over the CDC-ECM `usb-net`
  transport and `netserv` under `VER_IPC_0014` (`TSK_0261`).
- Added the `arm64` Ring 3 CDC-ECM `usb-net` network backend for `netserv`
  (`servers/netserv/arch/arm64/usb_net.c` and
  `servers/netserv/arch/arm64/dwc2_host.c`): the new DWC2 host-mode core drives
  the BCM2711 DWC2 controller at `0xFE980000` over `CAP_SYS_INTR` MMIO with
  `SYS_DMA_ALLOC` channel buffers and the GIC-400 SPI 73 (`INTID 105`) pulse
  channel, enumerates the QEMU `usb-net` CDC Ethernet device with chapter 9
  requests, and moves frames over the bulk endpoints with zero-length packet
  framing under `ADR_0062` and `COMP_IPC_0018` (`TSK_0257`).
- Added the `arm64` QEMU network tests: the `raspi4b` boot test now attaches a
  SLIRP-backed `usb-net` on the DWC2 root port and runs `nettest` with real ARP
  and ICMPv4 exchanges against `10.0.2.2` plus loopback, UDP, and TCP verdicts,
  and the new `ipc.net_hostfwd_arm64` CTest
  (`tests/boot/test_net_hostfwd_arm64.py`) sends a multi-segment host-to-guest
  TCP stream to `/boot/nc` over the bulk endpoints under `VER_IPC_0011` and
  `VER_IPC_0012` (`TSK_0257`).
- Added a source-built libslirp `4.9.0` static library to the dev container
  image and linked it into the arm64 QEMU build so the `raspi4b` network tests
  can use SLIRP user networking with `hostfwd` (`TSK_0257`).
- Added the POSIX.1-2024 XCU `tr` test suite (`tests/utilstest/test_tr.c`) with
  all four synopses, escape sequences, character classes, equivalence classes,
  the `string2` repeat notations, the `-d`, `-s`, and `-ds` modes, the `-c` and
  `-C` complements, embedded NUL bytes, and option, operand, set, error,
  environment, and signal checks under `SWR_LIBC_0064` and `VER_LIBC_0062`, and
  upgraded `tr` toward full interface compatibility with the XCU specification
  with locale initialization, strict set expansion with diagnostics,
  repeat-count overflow guards, and read and write error checks (`TSK_0206`).
- Added the POSIX.1-2024 XCU `tail` test suite (`tests/utilstest/test_tail.c`)
  with default and `-n` and `-c` counts, the `+N`, `N`, and `-N` forms, zero
  counts, overflow rejection, embedded NUL bytes, operand, follow mode, error,
  environment, and signal checks under `SWR_LIBC_0063` and `VER_LIBC_0061`, and
  upgraded `tail` toward full interface compatibility with the XCU specification
  with locale initialization, the standard usage diagnostic, strict count
  validation with overflow checks, descriptor-based streaming I/O, `-f` follow
  mode on regular files and named FIFOs, and read and write error checks
  (`TSK_0198`).
- Added the POSIX.1-2024 XCU `split` test suite (`tests/utilstest/test_split.c`)
  with default and `-l` line splits, trailing partial lines, `-b` byte splits
  with the `k` multiplier, embedded NUL bytes, `-a` suffix widths, suffix
  exhaustion, empty input, operand, error, environment, and signal checks under
  `SWR_LIBC_0062` and `VER_LIBC_0060`, and upgraded `split` toward full
  interface compatibility with the XCU specification with locale initialization,
  the standard usage diagnostic, strict numeric validation with overflow checks,
  name-length checks, and read and write error checks (`TSK_0193`).
- Added the POSIX.1-2024 XCU `wc` test suite (`tests/utilstest/test_wc.c`) with
  default, `-l`, `-w`, `-c`, and `-m` reports, combined options, empty and NUL
  binary input, UTF-8 character counts, chunk-boundary decoding, operand, error,
  environment, and signal checks under `SWR_LIBC_0061` and `VER_LIBC_0059`, and
  upgraded `wc` toward full interface compatibility with the XCU specification
  with locale initialization, the standard usage diagnostic, the `-m` character
  count option with `mbrtowc()` decoding, the `total` row, and read and write
  error checks (`TSK_0228`).
- Added the POSIX.1-2024 XCU `unexpand` test suite
  (`tests/utilstest/test_unexpand.c`) with leading-only default conversion, `-a`
  all-blanks conversion, `-t` stop lists, single-space preservation, backspace,
  UTF-8, operand, error, environment, and signal checks under `SWR_LIBC_0060`
  and `VER_LIBC_0058`, and upgraded `unexpand` toward full interface
  compatibility with the XCU specification with locale initialization, the
  standard usage diagnostic, strict tablist validation, `mbrtowc()` column
  tracking, and read and write error checks (`TSK_0216`).
- Added the `arm64` Ring 3 BCM2711 EMMC2/SDHCI block driver backend
  (`servers/blkdrv/arch/arm64/emmc2_sdhci.c`): `blkdrv` probes the EMMC2 window
  at `0xFE340000` over `CAP_SYS_INTR` MMIO with a `SYS_DMA_ALLOC` bounce buffer
  and the GIC-400 SPI 126 (`INTID 158`) pulse channel, and falls back to the
  legacy Arasan SDHCI window at `0xFE300000` that carries the SD card in the
  QEMU `raspi4b` model. The `arm64` boot now spawns `blkdrv`, `blktest`, and
  `ext2test`, `vfsserv` mounts the writable `ext2` filesystem on `/mnt`, and the
  `ipc.blk_persist` and `ipc.vfs_persist` CTests run two cold `raspi4b` starts
  with a raw `-drive if=sd` image under `SWR_IPC_0021` and `VER_IPC_0018`
  (`TSK_0256`).
- Added the POSIX.1-2024 XCU `uniq` test suite (`tests/utilstest/test_uniq.c`)
  with deduplication, `-c`, `-d`, `-u`, `-f fields`, `-s char`, UTF-8 skipping,
  operand, environment, and signal checks under `SWR_LIBC_0059` and
  `VER_LIBC_0057`, and upgraded `uniq` toward full interface compatibility with
  the XCU specification with locale initialization, the standard usage
  diagnostic, strict option-argument validation, `mbrtowc()` character skips,
  `strcoll()` key comparison, and read, write, and close error checks
  (`TSK_0218`).
- Added the POSIX.1-2024 XCU `tee` test suite (`tests/utilstest/test_tee.c`)
  with operand, `-a`, `-i`, binary, `--`, literal `-`, partial-failure, `stdin`,
  `stdout`, environment, and signal checks under `SWR_LIBC_0058` and
  `VER_LIBC_0056`, and upgraded `tee` toward full interface compatibility with
  the XCU specification with unbuffered I/O, locale initialization, the standard
  usage diagnostic, `sigaction`-based `-i` handling, and per-file error
  continuation (`TSK_0200`).
- Added the POSIX.1-2024 XCU `paste` test suite (`tests/utilstest/test_paste.c`)
  with parallel merge, `-d list` escape and UTF-8 delimiter, `-s` serial mode,
  circular `stdin`, operand, environment, stream, and signal checks under
  `SWR_LIBC_0057` and `VER_LIBC_0055`, and gave `paste` the full XCU interface
  with locale initialization, the standard usage diagnostic, the required `file`
  operands, multibyte `-d` decoding, empty-file rules, read-error checks, and
  `stdout` write-failure detection (`TSK_0171`).
- Added `arm64` SMP secondary core startup: the `raspi4b` boot releases the
  three parked `Cortex-A72` cores through the `DTB` spin-table
  `cpu-release-addr` hold addresses, brings up `VBAR_EL1`, the banked `GICC`,
  and the banked `CNTP` timer per core, and drives reschedule and `TLB`
  shootdown `IPIs` as `GIC-400` `SGIs` through `GICD_SGIR`. The `smptest` Ring 3
  binary and the `proc.smp_cores` CTest now run on the 4-core `arm64` boot
  (`TSK_0255`).
- Added the POSIX.1-2024 XCU `head` test suite (`tests/utilstest/test_head.c`)
  with default, `-n`, and `-c` count checks, multiple-file header, operand,
  `--`, environment, stream, and signal checks under `SWR_LIBC_0056` and
  `VER_LIBC_0054`, and gave `head` the full XCU interface with locale
  initialization, the standard usage diagnostic, positive count validation,
  read-error checks, and `stdout` write-failure detection (`TSK_0137`).
- Added the POSIX.1-2024 XCU `false` test suite (`tests/utilstest/test_false.c`)
  with synopsis, operand, environment, stream, and signal checks under
  `SWR_LIBC_0055` and `VER_LIBC_0053` (`TSK_0123`).
- Added the POSIX.1-2024 XCU `expand` test suite
  (`tests/utilstest/test_expand.c`) with tab stop, option, operand, `--`,
  environment, stream, and signal checks under `SWR_LIBC_0054` and
  `VER_LIBC_0052`, and gave `expand` the full XCU interface with locale
  initialization, the standard usage diagnostic, strict tablist validation,
  read-error checks, and `stdout` write-failure detection (`TSK_0121`).
- Added the POSIX.1-2024 XCU `env` test suite (`tests/utilstest/test_env.c`)
  with `-i`, `name=value` operand, utility invocation, `PATH` operand search,
  `--`, environment, stream, and signal checks under `SWR_LIBC_0053` and
  `VER_LIBC_0051`, and gave `env` the full XCU interface with locale
  initialization, exec-failure statuses, and `stdout` write-failure detection
  (`TSK_0119`).
- Added the POSIX.1-2024 XCU `cut` test suite (`tests/utilstest/test_cut.c`)
  with byte, character, field, delimiter, `stdin`, `--`, environment, stream,
  and signal checks under `SWR_LIBC_0052` and `VER_LIBC_0050`, and gave `cut`
  the full XCU interface with strict range list validation, option combination
  checks, read-error checks, and `stdout` write-failure detection (`TSK_0108`).
- Added the POSIX.1-2024 XCU `comm` test suite (`tests/utilstest/test_comm.c`)
  with column-format, option, `stdin` operand, `--`, environment, stream, and
  signal checks under `SWR_LIBC_0051` and `VER_LIBC_0049`, and gave `comm` the
  full XCU interface with usage diagnostics, read-error checks, and `stdout`
  write-failure detection (`TSK_0101`).
- Added the POSIX.1-2024 XCU `cksum` test suite (`tests/utilstest/test_cksum.c`)
  with golden-vector, `stdin` operand, `--`, environment, stream, and signal
  checks under `SWR_LIBC_0050` and `VER_LIBC_0048`.
- Added `arm64` builds of the sysroot IANA `tzcode` port (`zic`, `zdump`,
  `tzselect`, and zoneinfo data) and the sysroot libarchive `bsdtar` port
  (`tar`) in `cmake/tzcode.cmake` and `cmake/tar.cmake`, with the `tztest` and
  `tartest` verdicts in the `boot.arm64` QEMU `-M raspi4b` test and the
  `libc.tzcode` and `libc.tar` ELF ABI packaging CTests for both architectures
  (`TSK_0260`).
- Added the POSIX.1-2024 XCU `cmp` test suite (`tests/utilstest/test_cmp.c`)
  with option, `stdin` operand, `EOF` diagnostic, `--`, environment, stream, and
  signal checks under `SWR_LIBC_0049` and `VER_LIBC_0047`.
- Added the POSIX.1-2024 XCU `dirname` test suite
  (`tests/utilstest/test_dirname.c`) with operand, slash-only, `--`,
  environment, stream, and signal checks under `SWR_LIBC_0048` and
  `VER_LIBC_0046`.
- Added the POSIX.1-2024 XCU `basename` test suite
  (`tests/utilstest/test_basename.c`) with operand, suffix, slash-only, `--`,
  environment, stream, and signal checks under `SWR_LIBC_0047` and
  `VER_LIBC_0045`.

### Changed

- Changed `tests/test_runner.py` so arm64 runs default to the full boot-suite
  expectations from `tests/boot/test_arm64_boot.py` and use one combined
  alternation pre-filter for serial-line matching (`TSK_0262`).
- Hardened developer scaffolding and review workflow (`scripts/env.sh`,
  `tests/boot/test_arm64_boot.py`, `AGENTS.md`, and `docs/agents/review.md`).
  Made `./scripts/env.sh check-fast` fail fast on format, text, and STE errors
  and filter `arm64` CTest to fast non-QEMU checks (`posix.symbol_diff`). Made
  `test-fast` accept optional `--fail-on-fail`, `--expect`, and `--timeout`
  flags with a 240 s `arm64` default, added `./scripts/env.sh session-model`,
  and included the matched serial line in `boot.arm64` fatal output. Updated
  `AGENTS.md` and `docs/agents/review.md` with `check-ste`, large-file guidance,
  live 2024 specification checks, `getopt()` return checks, and blind re-audit
  rules.
- Updated `AGENTS.md` and `docs/agents/review.md` to require a fresh-context
  read-only `review` subagent (without author rationale) before each commit, and
  added hardware, ABI, and boundary-case checks to `docs/agents/review.md`.
- Enabled automatic `/dev/kvm` passthrough in `scripts/env.sh` (`--device
  /dev/kvm`, `--group-add keep-groups`, overridable via `MICROKERNEL_NO_KVM=1`)
  and `-machine q35,accel=kvm:tcg` in the `x86-64` QEMU harnesses. Fixed 8254
  PIT mode 0 terminal-count polling in `kernel/arch/x86-64/apic.c` and COM1
  edge-triggered RX draining in `servers/ttyserv/main.c` for KVM and hardware
  accuracy.
- Added an exact working-tree hash stamp (`.git/.build-agent-pass`) from
  `scripts/build-agent.sh` to `scripts/hooks/pre-commit` so `pre-commit` skips
  duplicate CTest runs when `git write-tree` and `HEAD` match a fresh
  `build-agent.sh` pass (`MICROKERNEL_PRECOMMIT_FULL=1` forces full CTest).
- Reworked `bin/utils/cksum.c` to complete the POSIX.1-2024 (Issue 8) interface
  with `setlocale`, the `-` stdin operand, `--` operand handling, and `stdout`
  write-error checks (`TSK_0099`).
- Rewrote `docs/manual/utilities/cksum.md` against the verified behavior and
  updated the QEMU expectation lists (`TSK_0099`).
- Reworked `bin/utils/cmp.c` to complete the POSIX.1-2024 (Issue 8) interface
  with `setlocale` and `catopen` usage diagnostics and `stdout` write-error
  checks (`TSK_0100`).
- Rewrote `docs/manual/utilities/cmp.md` against the verified behavior and
  updated the QEMU expectation lists (`TSK_0100`).
- Cross-compiled the shared sysroot zlib (`libz.so.1`) and OpenSSL
  (`libcrypto.so.3`, `libssl.so.3`) libraries for `arm64` with new
  `microkernel-aarch64` OpenSSL Configure targets, installed them into
  `build/arm64/sysroot/` and `build/arm64/boot.tar`, added the `zlibtest` and
  `openssltest` verdicts to the `boot.arm64` QEMU `-M raspi4b` test, and added
  the `libc.zlib` and `libc.openssl` `llvm-readelf` packaging CTests
  (`TSK_0259`).
- Reworked `bin/utils/dirname.c` to follow the POSIX.1-2024 (Issue 8) algorithm
  with in-place pointer steps, `setlocale` and `catopen` usage diagnostics, and
  `stdout` write-error checks (`TSK_0115`).
- Rewrote `docs/manual/utilities/dirname.md` against the verified behavior and
  updated the QEMU expectation lists (`TSK_0115`).
- Extended `BDR_0006` to exclude on-target `c17` (`TSK_0091`) under the host
  cross-compilation workflow and archived `TSK_0091` as cancelled.
- Reworked `bin/utils/basename.c` to follow the POSIX.1-2024 (Issue 8) algorithm
  exactly with in-place pointer steps, removing the `PATH_MAX` buffer limit
  (`TSK_0087`).
- Rewrote `docs/manual/utilities/basename.md` against the verified behavior and
  updated the QEMU expectation lists (`TSK_0087`).
- Recorded `BDR_0006` excluding on-target `lex` (`TSK_0145`), `yacc`
  (`TSK_0234`), and `cflow` (`TSK_0095`) under the host cross-compilation
  workflow and archived all three tasks as cancelled.
- Recorded `WDR_0016` selecting Group A CMake cross-compilation ports
  (`WDR_0012`) for `awk` (`mawk`), `ar`/`nm`/`strip` (GNU `binutils`), and
  `make` (GNU `make`), and updated `TSK_0083`, `TSK_0086`, `TSK_0156`,
  `TSK_0168`, and `TSK_0195`.
- Recorded `BDR_0005` excluding 16 obsolete optional POSIX.1-2024 utilities
  (SCCS `admin`/`delta`/`get`/`prs`/`rmdel`/`sact`/`sccs`/`unget`/`val`/`what`,
  Fortran `asa`, UUCP `uucp`/`uustat`/`uux`, `cxref`, and `talk`) while keeping
  `cflow` in scope, and cancelled their 16 tasks (`TSK_0081`, `TSK_0084`,
  `TSK_0109`, `TSK_0112`, `TSK_0131`, `TSK_0177`, `TSK_0185`, `TSK_0187`,
  `TSK_0188`, `TSK_0199`, `TSK_0217`, `TSK_0220`, `TSK_0223`, `TSK_0224`,
  `TSK_0225`, `TSK_0229`).
- Split per-utility Ring 3 tests out of `tests/utilstest/test_utils.c` and
  `tests/shtest/test_sh.c` into dedicated files (`tests/utilstest/test_cat.c`
  with `test_utils.h`, `tests/shtest/test_dot.c` and `tests/shtest/test_colon.c`
  with `test_sh.h`) and documented the one-file-per-utility test rule in
  `AGENTS.md` and `docs/00-overview/codebase-map.md`.
- Hardened `docs/agents/review.md` with cross-cutting POSIX.1-2024 XCU checks
  and symlinked `.agents/agents` to `docs/agents` for subagent discovery.

### Fixed

- Fixed three SMP signal, IPC, and serial console bugs. On `x86-64`, updated
  `syscall_entry` (`kernel/arch/x86-64/switch.S`) to return from `SYS_SIGRETURN`
  through `iretq` instead of `sysretq` (which overwrote user `RCX` and `R11`
  with `RIP` and `RFLAGS`), fixed the pushed `CS` selector from `0x27` to `0x23`
  (`GDT_UCODE | 3`), added the 128-byte System V ABI Red Zone offset on signal
  delivery, and saved/restored sanitized FPU/AVX/NEON register images across
  signal handlers on both `x86-64` and `arm64`. Closed the SMP lost-signal
  blocking race in `ipc_msg_send` (`kernel/core/ipc.c`) and `FUTEX_WAIT`
  (`kernel/core/sched.c`) by checking deliverable pending signals under
  `g_sched_lock` before sleeping, and expanded `tty_console_write()`
  (`servers/ttyserv/main.c`) from 128 to 1024 bytes so lines longer than 128
  bytes flush atomically under `FD_OP_CONSOLE_TX`. Added regression tests in
  `tests/sigtest/` (`main.c`, `sig_arch.h`, and
  `arch/{x86-64,arm64}/sig_arch.c`).
- Hardened `ttyserv`, `libc` terminal I/O, and `<termios.h>` for `TSK_0236`.
  Woke non-canonical readers on PTY master hangup and freed stranded waiters
  before PTY slot recycling. Added peek-before-pop reads and dry-run FIFO
  writers so `-EINTR` / `-ESRCH` never drops keystrokes or emits ghost writes.
  Fixed `TCOFLUSH`/`TCIOFLUSH` to discard parked writes while preserving
  `TCOOFF`/`IXON` suspension, fixed `O_NONBLOCK` non-canonical reads and
  `min(VMIN, nbyte)` caps, forwarded console `POLLOUT` to `ttyserv` with
  suspension and `OPOST` expansion room checks, batched `wake_waiters()` for
  atomic multi-byte escape sequences, added `ISIG` `VSUSP` (`SIGTSTP`) and
  output flush, hardened `IXOFF` sweep and disable `VSTART`, added PTY master
  write backpressure, raised `PTY_MAX` to 32 with ticker pulse coalescing,
  guarded BSD `OXTABS` and `cfmakeraw()`, added `TAB1`/`TAB2` and
  `_POSIX_VDISABLE`, and expanded falsifiable `ttytest` and header checks.
- Hardened `wcwidth`, `wcswidth`, `iswprint`, and UTF-8 locale parsing for
  `TSK_0238`. Rejected Unicode noncharacters and line/paragraph separators
  consistently in both `wcwidth()` and `iswprint()`. Aligned `zero_width_ranges`
  and `wide_ranges` to Unicode 16.0 (keeping soft hyphen `U+00AD` and the 13
  prepended concatenation marks at width `1`, adding Hangul Jamo Extended-B, and
  excluding East Asian Ambiguous `U+3248..U+324F`). Hoisted locale lookup out of
  the `wcswidth()` loop, added case-insensitive `.utf-8`/`.utf8` and `@modifier`
  parsing in `libc/src/locale.c`, gated `wcwidth`/`wcswidth` in `<wchar.h>`
  under `_XOPEN_SOURCE` or default visibility, and added XSI header hygiene and
  expanded `libctest` checks.
- Hardened `fsync`, `aio_fsync`, `vfsserv`, and `blkdrv` durability for
  `TSK_0237`. Added `BLK_OP_FLUSH` (`VIRTIO_BLK_F_FLUSH` / `VIRTIO_BLK_T_FLUSH`
  on `x86-64` and `CMD13` `SEND_STATUS` `tran` completion on `arm64`) with a
  hardware flush counter in `/dev/blk`. Persisted ext2 `chmod`/`chown` metadata
  to disk and loaded `i_uid`/`i_gid` on mount, committed partial
  `ext2_write_data` allocations without leaking bitmap blocks, added mid-IPC
  `-EINTR` cancellation in `fsync()`, enforced `O_WRONLY`/`O_RDWR` `EBADF` and
  FIFO worker ordering in `aio_fsync()`, added `fsync` to
  `ASYNC_SIGNAL_SAFE_FNS`, and expanded `ext2test` and `aiotest` with hardware
  flush-counter and atomic-save cross-reboot checks.
- Hardened POSIX.1-2024 XCU compatibility, tests, and manuals for `realpath`,
  `rmdir`, `pathchk`, `mkdir`, `mkfifo`, `tty`, `readlink`, `logname`, and
  `true`. Replaced lexical normalization in `realpath` with a
  component-by-component XBD 4.16 resolver that enforces `ENOTDIR` on trailing
  slashes over non-directories and `ENAMETOOLONG` on overflow. Fixed `rmdir -p`
  root slash stopping and parent trailing-slash stripping. Fixed `pathchk`
  `pathconf()` directory tracking, unsearchable final-directory and cwd checks,
  dynamic buffer allocation, and `PATH_MAX` NUL boundaries. Added `permcopy`
  (`u`, `g`, `o`), sticky-bit preservation on `o=`, trailing-comma rejection,
  `mkfifo` conditional `X`, and `mkdir` `errno` preservation. Fixed `tty`
  `errno` preservation and non-`ENOTTY`/`EBADF` `ttyname()` error handling, and
  capped `readlink` buffer growth at `SSIZE_MAX` with `ENOMEM`. Fixed the PTY
  master FD leak in `test_tty.c`, pipe FD leaks in test helpers, the
  `test_logname.c` `waitpid` race, and the `test_mkfifo.c` reader-error
  deadlock, and updated the `logname`, `pathchk`, and `realpath` manual pages
  and verification records.
- Fixed trailing-slash pathname resolution in `servers/vfsserv/main.c` so
  trailing slashes on existing non-directories or symlinks to non-directories
  fail with `ENOTDIR`, trailing-slash non-directory creation and non-directory
  `rename` fail without creating entries, multi-hop symlinks with trailing
  slashes dereference completely, and `mkdir` on an existing file or symlink
  with a trailing slash returns `EEXIST`. Fixed `getlogin_r()` in
  `libc/src/cred.c` to return `ENOENT` when the current UID has no password
  database entry instead of returning `"root"`. Added regression checks in
  `tests/utilstest/test_utils.c`.
- Fixed the arm64 kernel coverage attribution: `kernel/arch/arm64/linker.ld`
  keeps the `__llvm_prf_data`, `__llvm_prf_cnts`, and `__llvm_prf_names`
  sections as separate `KEEP()` output sections after `.data` with `__data_end`
  behind them, so `llvm-cov` matches the kernel profile to `kernel.elf` and the
  W^X remap keeps the counters writable, matching the x86-64 layout
  (`TSK_0262`).
- Fixed the shtest `nc` loopback hang: `test_net_cli_utils()` runs the `ping`
  checks synchronously, spawns `/boot/nc -l` with `/dev/null` stdio, retries the
  client connect (`nc -w 5`, five attempts), and terminates and reaps the
  listener on every path so slow TCG and coverage boots never hang (`TSK_0262`).
- Hardened POSIX.1-2024 XCU compatibility, tests, and manuals for `sleep`,
  `tsort`, and `uname`. Checked `getopt()` return values in `sleep` so unknown
  options with trailing operands fail with exit status `1`, and checked
  `g_got_alrm` before `nanosleep()`. Restricted `tsort` token separators to
  `<blank>` and `<newline>`, skipped visited roots, removed unsigned underflow,
  preserved read `errno`, and listed all cycle nodes in `tsort` diagnostics.
  Fixed the `uname.md` synopsis and `tsort.md` example text, and strengthened
  `test_sleep.c`, `test_tsort.c`, and `test_uname.c`.
- Hardened the `arm64` DWC2 host and CDC-ECM backend
  (`servers/netserv/arch/arm64/dwc2_host.c` and `usb_net.c`), `VMM_DEVICE` unmap
  safety (`kernel/core/vmm.c`), and interactive `arm64` networking
  (`scripts/env.sh`). Prevented `unmap_range_and_free()` from returning
  `VMM_DEVICE` MMIO frames to `pmm_free_frame()`. Added EL0 `dc cvac` and `dc
  civac` DMA cache maintenance, BCM2711 `0xC0000000` bus-alias addressing, DWC2
  FIFO partitioning, `GUSBCFG` `TRDT=9` and `HCFG` init, `HPRT0.PRTPWR`-first 60
  ms reset and recovery delays, `HCCHAR.MC=1`, `HCINT.AHBERR`, `HCTSIZ.PID` and
  `CLEAR_FEATURE(ENDPOINT_HALT)` recovery, `0x000E` CDC packet filter, and
  `VMUnmap` error cleanup. Wired `MICROKERNEL_NET_PORTS` (`2222:22`,
  `8080:8080`) host forwarding and `disk.img` into `./scripts/env.sh --arch
  arm64 run`, added `ipc.openssh_abi`, aligned `networking-and-ssh.md` and
  `devices.md`, and updated `test_net_hostfwd_arm64.py` and `test_sshd_e2e.py`.
- Polished POSIX.1-2024 XCU compatibility, tests, and manuals for `unexpand`,
  `wc`, `split`, `tail`, and `tr`. Reset `skip` in `tail -c +N` multi-chunk
  reads, rejected `tr -ds` with one operand, and aligned `tr` case classes by
  expanded offset. Handled `[c*00]` fillers and allocation guards in `tr`,
  coalesced mixed space-and-tab runs in `unexpand`, and carried incomplete UTF-8
  bytes across `wc` chunks. Raised `split -a` to `NAME_MAX`, added `perror()` on
  `stdout` errors in `unexpand` and `wc`, and added falsifiable regression
  tests.
- Hardened the `arm64` EMMC2/SDHCI backend
  (`servers/blkdrv/arch/arm64/emmc2_sdhci.c`) for real BCM2711 hardware.
  Restored `SDHC_PWRCON_3V3_ON` to `0x0F` (3.3 V), switched peripheral barriers
  to `dsb sy`, and added `CMD`/`DAT` soft resets after errors. Unmasked SPI 126
  only after clearing `SDHC_NORINTSTS`, added `CMD7` `TRSCMP` waits, and limited
  `CMD16` to SDSC cards. Added 10 ms `ACMD41` waits, `CMD8` `0x1AA` checks, CSD
  v3.0 bounds, `wait_host_idle()` timeouts, and clean fallback IRQ setup.
- Polished `paste`, `tee`, and `uniq` compatibility, tests, and manuals. Fixed
  `paste -s` so a read error skips the trailing newline, and bounded `uniq -s`
  `mbrtowc()` skips while advancing one byte on invalid sequences in the `C`
  locale. Guarded zero-byte `write()` loops in `tee`, fixed `/tmp` cleanup leaks
  in `test_tee.c` and `test_uniq.c`, strengthened `-f`/`-s` and `SIGINT` test
  checks, and documented default asynchronous events in `uniq.md`.
- Fixed `arm64` SMP, VMM, and GIC-400 defects in `kernel/arch/arm64/` and
  `servers/ttyserv/arch/arm64/uart_pl011.c`. Removed the shared `g_user_root`
  state from `vmm_set_cr3()` and `vmm_destroy_user_pml4()`, and removed
  `g_vmm_lock` from `vmm_set_cr3()`. Updated `vmm_set_cr3()` to run local `tlbi
  vmalle1` after `TTBR0_EL1` and `isb`, and added `dsb ishst` before `GICD_SGIR`
  writes. Cleared banked PPI enables and pending bits in `arm64_gic_init_ap()`,
  and ignored spurious GIC INTIDs `1020..1023`. Masked DAIF in
  `arch_cpu_halt()`, checked `Aff0` bounds in `arm64_ap_entry`, reset and
  validated `/cpus` entries in `dtb.c`, and emptied the PL011 RX FIFO before
  `IntrUnmask()`.
- Polished POSIX.1-2024 XCU compatibility across `comm`, `cut`, `env`, `expand`,
  `false`, and `head` (`bin/utils/`, `tests/utilstest/`, and
  `docs/manual/utilities/`). Updated `comm` to compare with `strcoll()` and use
  the `[-123]` synopsis, added `-m`, blank-separated lists, UTF-8 `-c`, `-b ...
  -n`, and multibyte `-d` handling to `cut`, switched `env` to `getopt()` with
  unknown-option and `setenv()` error reporting, added multi-blank tab lists and
  UTF-8 column counting to `expand`, aligned `false.md` with the manual
  template, and fixed `head` multi-file `"-"` headers, `stdout` write-error
  reporting, and the missing `NULL` sentinel in `test_head.c`.
- Added `ferror()` input read-error checks and `-l`/`-s` mutual-exclusion
  rejection to `bin/utils/cmp.c`, and added unknown-option, `-l -s`, directory
  error, binary `NUL`, `-- -l -s` filename, and temp fixture cleanup checks in
  `tests/utilstest/test_cmp.c`.
- Appended a trailing newline to `catgets()` usage diagnostics in
  `bin/utils/basename.c`, switched the `%L` `NLSPATH` test in
  `tests/utilstest/test_basename.c` to `LC_MESSAGES=C.UTF-8` overriding
  `LANG=C`, and added a closed-`stdout` write-error test.
- Fixed execution-time and lex-time `alias` expansion bugs in `bin/sh/`: added
  an active alias recursion stack and token-level `from_alias` propagation
  (`sh.h`, `lexer.c`, `parser.c`, `exec.c`) so lex-time and exec-time passes do
  not double-expand self-recursive or mutually recursive aliases, threaded
  `cmd_pos` through `sh_lex_internal` for chained trailing-blank and empty
  aliases, preserved outer redirections and prefix assignments on empty and
  expanded aliases, rejected empty alias names (`=val`) in `builtins.c`, allowed
  non-identifier alias command names such as `-0`, wired `setlocale()` and
  `catopen("alias", NL_CAT_LOCALE)` for `V1_chap08` `NLSPATH` diagnostics, and
  strengthened falsifiable checks in `tests/shtest/test_alias.c`.
- Fixed a use-after-free on special built-in redirection errors in
  `bin/sh/exec.c` (`sh_vec_free(&words)` freed `argv[0]` before
  `sh_is_special_builtin(argv[0])`), fixed empty-file and empty-string `N_LIST`
  exit status (`0`) in `bin/sh/builtins.c` and `bin/sh/exec.c`, hardened `.`
  edge cases (scoped `g_sh.via_command`, trailing `:` `PATH` lookup, readable
  non-directory files), strengthened falsifiable checks in
  `tests/shtest/test_dot.c` and `tests/utilstest/test_cat.c`, and mirrored the
  `dot` and `colon` `[OK]` expectations in `tests/boot/test_arm64_boot.py`.
- Closed the remaining POSIX.1-2024 gaps in the `.` and `:` special built-ins.
  The `.` utility now discards a first `--` argument, finds a readable source
  through `PATH` without an executable bit, skips unreadable results, and does
  no search on an explicitly empty `PATH`. A missing operand, extra operands, a
  missing file, a parse error, or a special built-in redirection error now
  aborts a non-interactive `sh` per XCU 2.8.1, while an interactive shell writes
  a diagnostic and continues. The `command` built-in suppresses the abort. The
  `shtest` QEMU suite covers the new statuses and abort behavior, and the `dot`
  and `colon` manual pages match the verified behavior.

### Added

- Completed the POSIX.1-2024 XCU `alias` regular built-in interface
  (`TSK_0082`). `sh` now discards a first `--` argument, writes displayed
  definitions with single-quote escaping that is suitable for reinput to the
  shell, and applies an alias definition that runs in one command list to the
  command words of later commands in the same list through execution-time
  re-expansion per XCU 2.3.1. The `shtest` QEMU suite covers the operands,
  options, listing, reinput quoting, subshell inheritance, quoted names, the
  `V1_chap08` environment variables, `stdin` and `stderr` handling, exit
  statuses, and the default asynchronous signal disposition under the new
  `SWR_LIBC_0046` and `VER_LIBC_0044` items. The `alias` manual page matches the
  verified behavior.
- Completed the POSIX.1-2024 XCU `:` special built-in interface (`TSK_0080`).
  The `shtest` QEMU suite now checks the colon status, argument expansion with
  assignment side effects, silent output, `stdin` passthrough, `set -e`
  continuation, and the `EXIT` trap interaction. It covers asynchronous `SIGINT`
  delivery under the default disposition. The checks use the new `SWR_LIBC_0045`
  and `VER_LIBC_0043` items. The `colon` manual page now matches the verified
  behavior.
- Completed the POSIX.1-2024 XCU `.` special built-in interface (`TSK_0079`).
  `sh` now rejects extra `.` operands with a usage error, and empty shell input
  reports success instead of status 2. The `shtest` QEMU suite now covers the
  `.` operand and synopsis, `PATH` lookup, `stdin` passthrough, output files,
  and `stderr` diagnostics. It covers the `set -a` export environment and
  asynchronous `SIGINT` delivery with a trap action and the default disposition.
  It checks every exit-status condition under the new `SWR_LIBC_0044` and
  `VER_LIBC_0042` items. The `dot` manual page documents the verified behavior.
- Added the pluggable HIL reboot backends to `tools/hil/` (`TSK_0246`). The new
  `watchdog` backend waits for target hardware watchdog self-reset into
  `RPIBOOT` with `lsusb` re-entry polling, the `uhubctl` backend now toggles
  both USB 2.0 and USB 3.0 companion hubs on dual-tier hubs, the board power
  section selects the backend with `reboot_mode`, and `boards/rpi400.yaml` uses
  `reboot_mode: watchdog` as the active configuration with `uhubctl` documented
  as an optional alternative. CTest `hil.runner` covers both reboot modes with
  fake backends (`VER_BOOT_0007`).
- Added mechanical source-vs-manual option and environment-variable cross-checks
  in `tests/traceability/test_manual_docs.py` (`VER_DOCS_0009`), added the
  read-only adversarial review agent prompt in `docs/agents/review.md`, and
  added the spec-clause falsifiable-test audit gate to `AGENTS.md`.
- Completed the POSIX.1-2024 XCU `cat` interface (`TSK_0093`). `cat` now parses
  the standard synopsis `cat [-u] [file...]` with the `-u` option, the `--`
  option terminator, repeated `-` `stdin` operands, and the `V1_chap08`
  environment variables. It reports open and read failures on `stderr` and
  returns a non-zero exit status while copying the remaining operands. The
  `utilstest` QEMU suite now covers operands, `-u` FIFO writes, error statuses,
  environment variables, and default signal behavior with the new
  `VER_LIBC_0041` item.
- Added the arm64 BCM2711 PM hardware watchdog boot path (`TSK_0245`). The
  `arm64` `_start` now arms the PM watchdog in its first instructions before any
  privilege drop or MMU setup, freestanding `arm64_watchdog_kick()` and
  `arm64_watchdog_reboot_now()` helpers drive the `Device-nGnRnE` window at
  `0xFE100000`, and the generic timer tick refreshes the window once per second.
- Added the arm64 dynamically linked Ring 3 userland (`TSK_0258`). The arm64
  build now links `sh` and every `bin/` utility as `ET_DYN` `PIE` executables
  with `PT_INTERP` `/boot/ld.so` and `DT_NEEDED` `libc.so`, and packs them with
  the loader, `libc.so`, the core servers, and the `shtest`, `utilstest`,
  `jobtest`, and `stresstest` images into `build/arm64/boot.tar`. The unported
  `blkdrv`, `netserv`, `smptest`, and Group A ports stay gated in CMake.
  `./scripts/env.sh --arch arm64 run` now boots an interactive `arm64` `sh`
  console through a `raspi4b` DTB with `init=sh` in `/chosen/bootargs`, and
  CTest `boot.arm64` verifies the four new tests with the new `VER_BOOT_0012`
  item.
- Added the arm64 dynamic loader stage (`TSK_0253`). The arm64 build now links
  `build/arm64/ld.so`, `build/arm64/libc.so` (with the freestanding
  `libclang_rt.builtins-aarch64.a` archive), `ldd`, and `ldconfig`, and packs
  them into `boot.tar` with the `dlsoctest`, `dynlibctest`, and `lddtest`
  dynamic linker tests. `libc/arch/arm64/ldso_start.S` adds the `AAPCS64` loader
  entry, and `arch_icache_sync_range()` now does `CTR_EL0` line-size `dc cvau`
  and `ic ivau` maintenance with `dsb ish` and `isb` barriers.
- Added the arm64 process, signal, SHM, and pthreads Ring 3 port (`TSK_0252`).
  The arm64 kernel compiles the portable `kernel/core/signal.c` and
  `kernel/core/shm.c` core modules, `kernel/arch/arm64/bringup.c` keeps only the
  `-ENOSYS` coverage hooks, and the static `sh`, `true`, `false`, and `cat`
  bootfs helpers back the `system()`, `popen`, and `exec*` probes of the process
  tests. CTest `boot.arm64` now also spawns `sigtest`, `proctest`, `timetest`,
  `pthreadtest`, `forkpipetest`, `aiotest`, `canceltest`, `libctest`, `shmtest`,
  `ttytest`, and `stdiotest` on QEMU `-M raspi4b`.
- Added `--verbose`, `--expect`, `--fail-on-fail`, and `--dump <sec>` options to
  `tests/boot/test_arm64_boot.py`, symmetric `--dump <sec>` and `--verbose`
  options to `tests/test_runner.py`, and `arm64` argument passthrough and
  `test-fast` routing in `scripts/env.sh` so raw QEMU serial logs can be
  inspected cleanly on both architectures without ad-hoc QEMU commands.
- Added current as-is reference pages under `docs/manual/utilities/` and
  `docs/manual/utilities/builtins/` for all 107 shipped Ring 3 utilities and 26
  `sh` built-in commands, documenting their implemented options, operands,
  environment variables, and exit statuses in `docs/manual/utilities/index.md`
  and `docs/manual/utilities/builtins/index.md`. Moved utility page template and
  built-in filename requirements into `SWR_DOCS_0007` (`docs/20-system/`) with
  automated verification in `VER_DOCS_0009`
  (`tests/traceability/test_manual_docs.py`).
- Added the exportable end-user, programmer, and administrator manual under
  `docs/manual/` (`WDR_0015`) with STE-compliant folders and `index.md` hubs for
  Getting Started, System Architecture, System Administration, Device Drivers,
  Programming Guide (`libraries/` and `syscalls/`), Security Guide, and
  Utilities Reference (`builtins/`, `sh.md`, `ldd.md`, `df.md`). Added
  standalone Sphinx configuration (`config/sphinx-manual/conf.py`), the
  `docs-manual` target, the `docs.manual` CTest, and CPack `install()` rules
  (`COMPONENT manual`) in `docs/CMakeLists.txt`. Updated `AGENTS.md`, `CNV_0005`
  in `docs/records/CONVENTIONS.md`, and the 157 POSIX.1-2024 utility tasks
  (`TSK_0079` through `TSK_0235`) in `docs/records/TASKS.md` to keep
  `docs/manual/` up to date.
- Added the arm64 Ring 3 IRQ, MMIO, and DMA path with the static server stack
  (`TSK_0254`). The arm64 kernel compiles portable `kernel/core/intr.c` and
  dispatches GIC-400 SPIs to Ring 3 IPC pulses through the new `arch_irq_*` HAL
  in `kernel/arch/arm64/arch.c` (line slots index raw GIC INTIDs, SGIs and PPIs
  stay kernel-owned). `sysproc` spawns as PID 1 and owns channel 1 before the
  servers start, and the EL1 self tests no longer claim PID 1 or reserve channel
  1. `servers/ttyserv/arch/arm64/uart_pl011.c` maps the BCM2711 UART0 window at
  `0xFE201000` with `VMMapMMIO`, verifies the SPI 121 (INTID 153) pulse path
  with the PL011 loopback mode, and serves TX through the kernel console lock.
  `servers/rtcdrv/arch/arm64/st_rtc.c` maps the BCM2711 System Timer at
  `0xFE003000` and services three real SPI 67 (INTID 99) match pulses.
  `sysproc`, `ttyserv`, `pipeserv`, `sockserv`, `vfsserv`, `ipcserv`, and
  `usbserv` build statically against `libc.a`, and CTest `boot.arm64` runs
  `ipccli`, `drvtest`, `vfstest`, `socktest`, and `usbtest` against that stack
  with test stdout flowing through `/dev/tty` on QEMU `-M raspi4b`.
- Added the arm64 static `libc.a` runtime and Ring 3 test coverage (`TSK_0251`).
  `libc/arch/arm64/` gains `crt0.S`, `setjmp.S` (`AAPCS64` callee-saved state
  including `d8` to `d15`), `fenv.c` (`FPCR`/`FPSR`), `math_arch.c` (scalar
  `FP/SIMD` rounding, `FMA`, `sqrt`, and IEEE-754 binary128 bit layouts), and
  the `user.ld` and `user-dyn.ld` scripts. `libc/include/setjmp.h` and
  `libc/include/fenv.h` move the buffer sizing and `FE_*` encodings into
  `sys/arch/` headers, `sys/_wint_t.h` gives an unsigned `wint_t` for every
  target, and static user executables link the freestanding compiler-rt `fp128`
  builtins archive. `kernel/arch/arm64/vmm.c` joins the portable `VMMap` port
  (`sys_vm_*`, `mprotect`, `mlock`, and `COW` fork helpers), and the arm64 boot
  reserves IPC channel 1 so Ring 3 libc tty probes cannot block against a
  self-test zombie. CTest `boot.arm64` now packs `heaptest`, `mathtest`, and
  `simdtest` into `boot.tar` and verifies all three in QEMU `-M raspi4b`.
- Added arm64 `EL0` entry, `svc #0` syscalls, and the `EM_AARCH64` ELF64 loader
  (`TSK_0250`). `cmake/arch/arm64.cmake` compiles `kernel/core/ustar.c`,
  `elf.c`, `syscall.c`, and `proc.c`. The lower-EL `AArch64` vector slots
  dispatch `ESR_EL1` `EC == 0x15` to the portable syscall handler, and
  `VMM_USER` code mappings set `PXN` only so `EL0` executes. The new
  `vmm_get_flags_to` HAL helper gives `elf.c` and `syscall.c` semantic `VMM_*`
  protection bits on both architectures, and the new `arch_boot_initrd`,
  `arch_boot_cmdline`, and `arch_boot_info_fill` HAL functions move the
  Multiboot2 and DTB `/chosen` bootfs lookup out of `kernel/core/proc.c`. CTest
  `boot.arm64` packs the freestanding `el0test` binary into `boot.tar`, passes
  it with `-initrd`, and verifies `EL0` `SYS_DEBUG_LOG`, `SYS_PROC_GETPID`, and
  `SYS_PROC_EXIT` in QEMU `-M raspi4b`.
- Added arm64 synchronous IPC, scatter-gather, and futex support (`TSK_0249`).
  `cmake/arch/arm64.cmake` compiles `kernel/core/ipc.c`, so `MsgSend`,
  `MsgReceive`, `MsgReply`, `ReadMsgV`, `WriteMsgV`, priority inheritance, and
  pulse wakeups operate on `arm64`. `kernel/arch/arm64/bringup.c` gives the
  user-copy helpers an explicit address-space root with overflow and lower-half
  checks and implements `copy_from_user_pml4` and `copy_to_user_pml4`; the
  `ipc_detach_thread` stub is gone. CTest `boot.arm64` now verifies
  cross-address-space IPC, scatter-gather `IOV` copies, priority inheritance,
  pulses, and `FUTEX_WAIT`/`FUTEX_WAKE` in QEMU `-M raspi4b`, and the scheduler
  startup guards against no-DTB boots.
- Added the arm64 `EL1` trapframe, callee-saved context switch, `TPIDR_EL1`
  per-CPU state, `TPIDR_EL0` TLS switch, eager `NEON/FP` save and restore, and
  the portable scheduler with `kernel/core/sched.c`, `time.c`, and `entropy.c`
  on `CNTP` 1 ms ticks (`TSK_0248`).
- Added the arm64 4 KiB `VMSAv8-64` W^X VMM and higher-half tables (`TSK_0247`).
  `kernel/arch/arm64/boot.S` builds boot page tables and boots the kernel in the
  `TTBR1_EL1` higher half, `kernel/arch/arm64/vmm.c` translates semantic `VMM_`
  flags into `PXN`, `UXN`, and `AP` descriptor bits, gives `TTBR0_EL1` roots to
  user spaces, invalidates with `TLBI`, and resolves copy-on-write data aborts
  through `ESR_EL1` and `FAR_EL1`, and CTest `boot.arm64` now verifies
  higher-half boot, W^X maps, the `TTBR0_EL1` lifecycle, and COW faults in QEMU
  `-M raspi4b`.
- Added arm64 DTB RAM discovery, PMM bring-up, and kernel heap support
  (`TSK_0244`). `kernel/arch/arm64/dtb.c` parses `/memory` nodes, `/memreserve/`
  entries, and `/reserved-memory` ranges into the new `arch_boot_mem_map` boot
  memory HAL, `cmake/arch/arm64.cmake` compiles `kernel/core/pmm.c` and
  `kernel/core/kheap.c`, `kernel/arch/arm64/vmm.c` adds `vmm_map_heap_page`, and
  CTest `boot.arm64` now boots a raw `kernel8.img` with a generated device tree
  blob to verify discovery, 4 KiB frames, and heap allocation.
- Added LLVM `compiler-rt` (`14.0.6`) bare-metal `aarch64` builtins
  (`libclang_rt.builtins-aarch64.a`, compiled with `-fPIC`) to `Containerfile`
  and `docs/THIRD-PARTY-NOTICES.md` so `arm64` `libc` (`fp128` `long double`)
  links cleanly without custom soft-float routines. Updated `scripts/env.sh` so
  `--arch arm64 build-code` builds `boot_tar` when present, and added hardware
  skill-first, single-task dirty-tree, and `arm64` toolchain guidance to
  `AGENTS.md`, `docs/00-overview/codebase-map.md`, and
  `docs/skills/dev-environment/SKILL.md`.
- Added LLVM source-based kernel coverage support for `arm64` QEMU (`raspi4b`)
  via `./scripts/env.sh --arch arm64 coverage`, exporting `__llvm_prf_*`
  sections in `kernel/arch/arm64/linker.ld`, adding kernel-only
  `cov_dump_kernel` and `cov_emit_complete` framing in `kernel/core/cov.c`, and
  emitting coverage reports under `build/arm64-cov/coverage/`.
- Added the `arm64-bcm2711-hw` and `usb-device-host` specification-backed
  hardware skills under `docs/skills/` with canonical root specification maps,
  factual TSV traceability manifests, offline validators (`--audit-repo`), and
  trademark and originality guards.
- Added `./scripts/env.sh lint` and `./scripts/env.sh ctest`, guarded
  `check-text --fix` to explicit Markdown paths, added MyST inline-fence,
  doubled-list-marker, and Doxygen stray-star guards to
  `scripts/hooks/pre-commit`, added nested-need detection to
  `tools/traceability/check_needs_audit.py` and its unit test, added the
  `microkernel_add_host_test` CMake helper, and added architecture naming,
  task-closure, and hardware-verification rules to `AGENTS.md`.
- Added tracked git hooks `scripts/hooks/pre-commit` and
  `scripts/hooks/commit-msg` plus check-before-install
  `scripts/install-git-hooks.sh` (`--check`), recorded `WDR_0014`, bumped
  `.agent-scaffolding.yml` to `skill_version: "0.3.0"`, and aligned `AGENTS.md`,
  `docs/skills/git/SKILL.md`, `README.md`, and `docs/00-overview/context.md`
  with `agent-scaffolding` `0.3.0`.
- Added the board-neutral host HIL runner in `tools/hil/` with modular `uhubctl`
  power backends, `rpiboot` image loaders, `dmesg`, `usbmon`, and `lsusb`
  telemetry collectors, the console collector, the `boards/rpi400.yaml` board
  configuration, and the `hil.runner` CTest with fake hardware backends
  (WDR_0011).
- Added the Ring 3 DWC2 device-mode PIO core with the BCM2711 board adapter and
  the `usbserv` server entry point, with mock-register core checks in `usb.host`
  and `usbtest` (ADR_0061).
- Added the Ring 3 USB 2.0 and CDC-ACM protocol engine in `servers/usbserv` with
  the descriptor tables, the `EP0` `SETUP` state machine, the enumeration state
  changes, and TX/RX ring buffers, with the `usbtest` QEMU test and the
  `usb.host` host CTest (ADR_0061).
- Superseded ADR_0058 with ADR_0061: the USB stack operates in Ring 3, the
  kernel carries no USB code, and the console keeps the UART backends.
- Added the primary `arm64` (BCM2711) architecture operation: the `EL3` and
  `EL2` boot drop to `EL1`, identity MMU page tables with the MMU and caches,
  `GIC-400` interrupt dispatch, the `CNTP` generic timer tick, the `EL1`
  exception vector table, and the portable IPC channel transport in the
  kernel-only build (ADR_0024).
- Added the compile-time kernel `ConsoleBackend` interface with the `x86-64`
  16550 backend and the new `arm64` (BCM2711) QEMU `-M raspi4b` boot path with
  the `PL011` UART (`0xFE201000`) backend. The container image now builds a
  minimal upstream QEMU `aarch64-softmmu` for the new CTest `boot.arm64` harness
  check, which boots `build/arm64/kernel.elf` and verifies serial output
  (ADR_0058, ADR_0024).
- Added `cmake/tar.cmake`, which downloads and cross-compiles `libarchive`
  `bsdtar` 3.8.2 as the Ring 3 `/usr/bin/tar` linked dynamically to `libc.so`
  and `libz.so.1`. Added the QEMU `tartest` round-trip test and the CTest
  `libc.tar` packaging check, and recorded the libarchive license notice in
  `docs/THIRD-PARTY-NOTICES.md`.

### Removed

- Removed `scripts/build-arm64.sh` and the nested `MICROKERNEL_BUILD_ARM64`
  option in favor of symmetric `build/x86-64/` and `build/arm64/` CMake trees.
- Removed `scripts/install-hooks.sh` in favor of `scripts/install-git-hooks.sh`
  (`WDR_0014`).

### Changed

- Enforced `.editorconfig` trailing newlines in `./scripts/env.sh check-text`
  (both check and `--fix` modes), updated `AGENTS.md` to recommend `check-text
  --fix --changed` first, clarified the `docs/agents/` subagent fallback, added
  the `autonomous` `--no-gpg-sign` reminder under Git Protocol, and required
  `docs/manual/` pages to document only environment variables and options
  handled in code. Wrapped SSH steps in `tests/boot/test_sshd_e2e.py` to dump
  guest serial output on `subprocess.TimeoutExpired`.
- Hardened `scripts/hooks/commit-msg` to verify `Assisted-by:` trailers against
  active session model environment variables or `*_SESSION_FILE` JSONL
  transcripts when present (agent-agnostic, overridable via
  `ALLOW_MODEL_MISMATCH=1`). Added AArch64 I-cache call-site, `SCTLR_EL1`
  `UCT`/`UCI`, and `-z max-page-size=4096` guidance to
  `docs/skills/arm64-bcm2711-hw/`, added a `git add` staging reminder in
  `AGENTS.md`, updated `TSK_0255` for the already-linked `kernel/core/smp.c`,
  and documented `./scripts/env.sh --arch arm64 run` in
  `docs/manual/getting-started/first-boot.md`.
- Improved agent scaffolding in `scripts/env.sh`, `AGENTS.md`,
  `docs/skills/arm64-bcm2711-hw/SKILL.md`, and
  `docs/skills/state-management/SKILL.md`: added `TEXT: PASS`/`TEXT: FAIL` and
  `CHECK-FAST: PASS`/`CHECK-FAST: FAIL` summary banners plus `check-text
  --changed` support in `scripts/env.sh`, replaced the stale
  `scripts/check_text.py` path in `AGENTS.md` with `./scripts/env.sh
  check-text`, added an `arm64` HAL ABI side-by-side audit checklist to
  `arm64-bcm2711-hw`, and documented newest-first `CHANGELOG.md` edit anchoring
  in `state-management`.
- Upgraded container `aarch64-softmmu` QEMU in `Containerfile` and
  `docs/THIRD-PARTY-NOTICES.md` from `9.2.4` to `11.2.0-rc2` to get BCM2711
  System Timer GIC-400 SPI routing (`SPI 64`–`67`), PCIe host bridge, and GENET
  Gigabit Ethernet support on `-M raspi4b`. Corrected `BCM2711_SPI_AUX` to
  `SPI=93` / `INTID=125` in `arm64-bcm2711-manifest.tsv`.
- Hardened `crun()` in `scripts/env.sh` with Podman `--timeout` (default 600 s,
  or 60 s for ad-hoc `qemu-system-*` invocations without `timeout`) and
  `INT`/`TERM`/`HUP` container cleanup traps so killed agent commands cannot
  leave orphaned QEMU containers running. Added BCM2711 System Timer GIC SPI
  entries (`SPI=65`/`INTID=97` and `SPI=67`/`INTID=99`) to
  `arm64-bcm2711-manifest.tsv` and documented the QEMU `-M raspi4b` `dumpdtb`
  behavior in `docs/skills/arm64-bcm2711-hw/SKILL.md`.
- Increased Sphinx root `toctree` `:maxdepth:` from `2` to `3` in
  `docs/index.md` and `docs/manual/index.md` so the left navigation sidebar
  displays one additional heading depth in both the full documentation and the
  standalone manual, and cleared `build/docs/manual-doctrees` during
  `./scripts/env.sh docs`.
- Reorganized `docs/records/TASKS.md` into optimal milestone sequence while
  keeping `TSK_0254` unchanged. Placed real Pi 400 bring-up (`TSK_0245`,
  `TSK_0246`, `TSK_0072`, `TSK_0073`) right after `arm64` `sh` (`TSK_0258`), and
  split `TSK_0074` into concrete Ring 3 Pi 400 driver tasks for HDMI framebuffer
  (`TSK_0074`), BCM2711 PCIe and VL805 enumeration (`TSK_0264`), xHCI host
  controller (`TSK_0265`), USB HID keyboard and local HDMI console (`TSK_0266`),
  and BCM54213PE GENET Ethernet (`TSK_0267`). Moved `TSK_0237` (`fsync`) and
  `TSK_0238` (`wcwidth`/`wcswidth`) ahead of `TSK_0079`, updated `TSK_0253` and
  `TSK_0258` for `TSK_0263` relocation headers and CMake gating, trimmed
  repeated scaffolding text, and replaced stale C++ `watchdog::` names with
  freestanding C17 `arm64_watchdog_kick()` and `arm64_watchdog_reboot_now()`
  across `TASKS.md`, `ROADMAP.md`, `docs/20-system/boot.md`,
  `docs/60-verification/hil-rpi400.md`, and
  `docs/60-verification/hil-testing.md`.
- Clarified `TSK_0254` and `TSK_0252` in `docs/records/TASKS.md`: specified the
  BCM2711 System Timer backend for `arm64` `rtcdrv`, the PID 1 `sysproc`
  ownership invariant, and moving full `ttytest` `SIGWINCH`/`ISIG` signal checks
  to `TSK_0252` where `kernel/core/signal.c` joins.
- Added `./scripts/env.sh check-commit-msg [--fix] <file>` to auto-wrap and
  validate draft commit messages, documented CMake joined `-z<opt>` flags,
  AArch64 scalar FP `%d0`/`%s0` operand modifiers, container-only `arm64` CTest
  execution, and the no-`TSK_`/no-`RDM_` code-comment rule across `AGENTS.md`,
  `docs/00-overview/codebase-map.md`, `docs/skills/arm64-bcm2711-hw/SKILL.md`,
  `docs/skills/cmake/SKILL.md`, and `docs/skills/git/SKILL.md`, and updated
  `TSK_0254` to remove the temporary `channel_precreate_sysproc(0u)` workaround
  once PID 1 `sysproc` runs.
- Isolated all remaining architecture-specific code into `arch/<arch>/` folders
  (`TSK_0263`). Moved `kernel/main.c`, `multiboot.{c,h}`, and `acpi.{c,h}` into
  `kernel/arch/x86-64/`, split x86-64 PML4 page tables and IOAPIC logic out of
  `kernel/core/vmm.c` and `kernel/core/intr.c` into `kernel/arch/x86-64/`, and
  removed `acpi.c` and `multiboot.c` from `microkernel_allowlist.json`. Moved
  `ld.so` startup assembly, ELF relocation constants (`sys/arch/reloc.h`),
  `utsname` machine names, x86-64 math builtins
  (`libc/arch/x86-64/math_arch.c`), `blkdrv` VirtIO-blk, `netserv` VirtIO-net,
  `simdtest`, and `test_el0.c` into their `arch/<arch>/` folders, updated
  `rtcdrv` and `ttyserv` CMake selection, and added an automated architecture
  `#ifdef` boundary check (`VER_DOCS_0008`, `SWR_BOOT_0011`).
- Re-packed 32 existing C/header block comments for the updated
  `docs-traceability-setup` `check_text.py` C comment checker, and updated
  `./scripts/env.sh check-text --fix <path...>` and `AGENTS.md` to accept
  explicit source and Markdown paths now that `check_text.py --fix` preserves C
  comment delimiters safely.
- Added `TSK_0263` right after `TSK_0250` in `docs/records/TASKS.md` to move all
  remaining architecture-specific files (`kernel/main.c`, `multiboot.{c,h}`,
  `acpi.{c,h}`, `x86-64` VMM, IOAPIC, `proc_spawn_init` HAL hooks, `ld.so`
  startup and relocations, `blkdrv`, `netserv`, and `simdtest`) and `#ifdef`
  blocks into `arch/<arch>/` folders with a boundary check in
  `tests/arch/test_microkernel_boundary.py`. Aligned `TSK_0251`, `TSK_0252`,
  `TSK_0253`, `TSK_0254`, `TSK_0256`, `TSK_0257`, and `TSK_0074` so future
  `arm64` tasks place all architecture-specific code inside `arch/arm64/`.
- Updated `docs/skills/git/SKILL.md` to pre-validate draft commit messages with
  `./scripts/hooks/commit-msg build/commit-msg.txt` before `git commit` so
  message formatting errors do not repeat the full `pre-commit` CTest run.
- Added incremental `arm64` milestone scope and shift-expression guardrails to
  `AGENTS.md` and explicit stub-boundary rules to `TSK_0249`, `TSK_0250`,
  `TSK_0254`, `TSK_0252`, and `TSK_0255` in `docs/records/TASKS.md` so each task
  adds only its scheduled `kernel/core/*.c` modules.
- Updated `TSK_0250` and `TSK_0258` in `docs/records/TASKS.md` to clear `UXN`
  (keeping `PXN`) for executable `VMM_USER` mappings in
  `kernel/arch/arm64/vmm.c` and to remove the `x86-64` early exit in
  `scripts/env.sh` `run` so `./scripts/env.sh --arch arm64 run` starts an
  interactive `arm64` `sh` console.
- Reordered the 17 `arm64` parity milestones in `docs/records/TASKS.md` into
  dependency-clean execution order (`TSK_0254` static core servers ahead of
  `TSK_0252` and `TSK_0253`, and `TSK_0258` `sh`/`bin/` ahead of `TSK_0257`
  `netserv`) and aligned `stdiotest`, `libctest`, and `forkpipetest` with their
  runtime prerequisites.
- Split `TSK_0244` in `docs/records/TASKS.md` into 17 incremental,
  QEMU-verifiable `arm64` parity milestones (`TSK_0244` and `TSK_0247` through
  `TSK_0262`) at the top of the backlog covering the full `x86-64` kernel,
  `libc`, Ring 3 server, block/network, utility, Group A port (`zlib`,
  `OpenSSL`, `tzcode`, `tar`, `OpenSSH`), and CTest/coverage feature set, with
  explicit `arm64-bcm2711-hw` skill and QEMU test requirements on every ticket.
- Updated HIL architecture, requirements, workflow, roadmap, and task documents
  (`docs/60-verification/hil-testing.md`, `docs/60-verification/hil-rpi400.md`,
  `WDR_0011`, `SWR_BOOT_0007`, `SWR_BOOT_0008`, `VER_BOOT_0007`, `RDM_0010`,
  `TSK_0245`, `TSK_0246`, and `TSK_0072` through `TSK_0074`) to support both
  target hardware watchdog self-reset (`reboot_mode: watchdog`) and host USB
  `VBUS` power cycling (`reboot_mode: uhubctl`), with BCM2711 hardware watchdog
  over a single direct USB-C cable as the active Pi 400 workflow and a four-step
  manual exit gate before autonomous driver runs.
- Unified the CMake build into symmetric `build/x86-64/` and `build/arm64/`
  trees with per-architecture `build/<arch>/sysroot/`, standalone
  architecture-independent Sphinx docs in `build/docs/` (`./scripts/env.sh
  docs`), `CMakePresets.json`, orthogonal options (`MICROKERNEL_BUILD_USERLAND`,
  `MICROKERNEL_BUILD_DOCS`, `MICROKERNEL_BUILD_HOST_TESTS`),
  `DOCS_AUTO_INSTALL=ON` by default, automatic configure on clean builds in
  `scripts/env.sh` and `scripts/build-agent.sh`, per-architecture `clang-tidy`
  and CTest runs, `arm64` support in `tests/test_runner.py`, and immediate QEMU
  exit on match in `tests/boot/test_arm64_boot.py`.

- Updated `./scripts/env.sh` so `check-fast` collects all format, text, STE, and
  fast CTest errors in one pass, `clean` removes container-created `build/`
  trees inside the container, and `libc-exports` lists exported `libc.so`
  symbols. Updated `tests/test_runner.py` to print matched serial lines for
  small `--expect` sets (`test-fast`), added a Group A CMake port checklist to
  `docs/00-overview/codebase-map.md`, clarified short Section 2 summaries in
  `docs/THIRD-PARTY-NOTICES.md` and `docs/skills/state-management/SKILL.md`, and
  refreshed `AGENTS.md`, `docs/skills/dev-environment/SKILL.md`, and
  `docs/skills/cmake/SKILL.md`.
- Updated `./scripts/env.sh test-fast` to anchor expectation patterns to `[OK]`
  lines automatically so test names cannot false-match `[proc] spawned` boot
  messages, and documented Ring 3 `MAIN_STACK_TOP`/`MAIN_STACK_SIZE` (64 KiB)
  overflow diagnostics and third-party port conventions in
  `docs/00-overview/codebase-map.md`.
- Updated `AGENTS.md` and `docs/00-overview/codebase-map.md` with notes on
  `./scripts/env.sh run` TTY requirements, immutable `issue8-manifest.tsv`
  handling for non-POSIX `bin/` utilities, `vfsserv` `ro_data` files, and
  `execve()` symlink resolution.

### Fixed

- Updated `bin/utils/cat.c` to call `setlocale(LC_ALL, "")` and `catopen("cat",
  NL_CAT_LOCALE)`/`catgets()`/`catclose()` so `LANG`, `LC_ALL`, `LC_CTYPE`,
  `LC_MESSAGES`, and `NLSPATH` are honored in code, guarded zero-byte `write()`
  returns, and added binary `NUL`-byte and live `gencat` `NLSPATH` tests in
  `tests/utilstest/test_utils.c` plus `boot.arm64` expectations in
  `tests/boot/test_arm64_boot.py`. Updated `docs/manual/utilities/cat.md` to
  match the implementation.
- Wired `arch_icache_sync_range()` into `libc/ldso/ldso.c` before `W^X`
  `VMProtect` on executable `PT_LOAD` segments, enabled `SCTLR_EL1.UCT` (bit
  15) and `SCTLR_EL1.UCI` (bit 26) in `kernel/arch/arm64/arch.c` so EL0
  `CTR_EL0` reads and `dc cvau`/`ic ivau` do not trap, guarded `len == 0` in
  `libc/arch/arm64/include/sys/arch/reloc.h`, skipped `ATTR_DEVICE` L3
  descriptors in `kernel/arch/arm64/vmm.c` `free_subtree_locked()` so device
  MMIO mappings never return frames to the PMM, and marked `boot_tar` `ALL` in
  `CMakeLists.txt` so clean `arm64` `cmake --build` runs always pack `boot.tar`.
- Fixed subnormal underflow `errno = ERANGE` reporting in
  `libc/src/stdlib_float.c` for 64-bit and 113-bit `long double` significands by
  removing the leftover `prec < 64` guard now that significands use `unsigned
  __int128`.
- Fixed seven latent arm64 bugs in the signal, TLS, float parsing, and scheduler
  paths (`TSK_0252`). `sig_frame_t` moved into each arch `arch_trapframe.h`
  because the shared x86-64 layout overflowed the arm64 frame on delivery and
  restored x86-ordered state on `sigreturn`. The arm64 signal handler entry
  keeps the `AAPCS64` 16-byte `SP` alignment at the frame and passes the
  trampoline in `x30` instead of an x86-64 return-address slot.
  `arm64_irq_handler` and the copy-on-write return path deliver pending signals
  at the return-to-user boundary like the x86-64 `IDT` path. `arch_tls_self_ptr`
  on arm64 reads the self pointer through `TPIDR_EL0` so raw `ThreadSpawn`
  threads get `NULL` instead of a bogus block pointer. `sys_sigreturn` sanitizes
  the restored frame through the new `arch_tf_sanitize_sigreturn` hook so Ring 3
  cannot forge `EL1h`, mask `DAIF`, or re-enter ring 0 through a tampered frame.
  The libc decimal and hex float parsers build the significand in `unsigned
  __int128` and assemble it with exact two-limb `ldexpl` products so `strtold`
  and `wcstold` operate with full `binary128` precision on arm64. The arm64 EL1
  monitor thread runs at priority 80 so its `sched_yield` wait spins never
  starve lower-priority Ring 3 threads such as the `pipeserv` poll ticker.
- Fixed `arm64` VMM and `libc` runtime edge cases from `TSK_0251`: returned
  `-ENOMEM`/`-EACCES` instead of `-1` (`-EPERM`) from `arch_vmm_*` range helpers
  in `kernel/arch/arm64/vmm.c`, normalized binary128 exponents in `sqrtl()` so
  values outside `double` range do not overflow or underflow the Newton seed,
  marked rounding-mode-dependent FP inline assembly `volatile` in
  `libc/arch/arm64/math_arch.c`, switched `longjmp` in
  `libc/arch/arm64/setjmp.S` to `mov w0, w1; ret`, and added `sqrtl(1e400L)` and
  `sqrtl(1e-400L)` checks to `tests/mathtest/test_math.c`.
- Fixed orphaned background QEMU containers in `scripts/env.sh` by passing
  `--init` to `podman run` in `crun()` and `crun_tty()` so container PID 1
  forwards `SIGTERM`/`SIGINT` to child process groups instead of ignoring
  signals, and documented putting `timeout` inside `./scripts/env.sh` for raw
  QEMU invocations in `AGENTS.md`.
- Fixed an SMP startup race in `servers/ttyserv/arch/x86-64/uart_16550.c` where
  concurrent boot `printk()` bytes written during the 16550A loopback self-test
  could remain in the RX FIFO and prepend stale characters to the first shell
  command. Resetting (`FCR = 0x03`) and draining the RX FIFO after exiting
  loopback prevents phantom input without discarding TX bytes.
- Fixed `DWC2_PKTSTS_SETUP_COMP` in `servers/usbserv/dwc2_regs.h` from reserved
  value `7u` to `4u` (`0b0100`, Synopsys DWC2 SETUP completed) after auditing
  against the new `usb-device-host` manifest.
- Fixed documentation and record defects: closed inline MyST fences in
  `docs/60-verification/boot.md` and `docs/60-verification/ipc.md`, removed
  doubled list markers in `CHANGELOG.md` and
  `docs/30-architecture/adr/ADR_0061.md`, restored newest-first order for
  `TSK_0068`/`TSK_0067` in `docs/records/HISTORY.md`, listed `blkdrv`,
  `netserv`, and `usbserv` in `README.md`, and opened `TSK_0244` in
  `docs/records/TASKS.md` for the remaining `arm64` scheduler, PMM/VMM, IPC, and
  Ring 3 deliverables.
- Fixed host HIL runner bugs in `tools/hil/` and `boards/rpi400.yaml`: handled
  bounded streaming timeout capture and concurrent `start()`/`stop()` in
  `UsbmonCollector`, added `termios` raw setup, device polling, and `select`
  timeouts in `ConsoleCollector`, added `dmesg` baseline filtering in
  `DmesgCollector`, added optional `kernel_elf` to `kernel8.img` conversion via
  `llvm-objcopy` in `RpibootDeploy`, fixed direct CLI `sys.path` import,
  temp-dir cleanup, and milestone logging in `tools/hil/hil.py`, and updated
  `boards/rpi400.yaml` to `bootcode4.bin`.
- Fixed Ring 3 USB and DWC2 PIO bugs in `servers/usbserv/`: added multi-packet
  EP0 IN transfers (for the 67-byte CDC-ACM configuration descriptor), enabled
  `GAHBCFG.GINTMSK`, fixed `DWC2_DOEPMSK_SETUP` to bit 3, handled and cleared
  `GINTSTS.ENUMDONE`, armed `DIEPTSIZ0`/`DIEPCTL0` before writing `DFIFO0`,
  checked `GINTSTS.RXFLVL` before reading `GRXSTSP`, waited for `GRSTCTL`
  self-clear bits, removed forced `PHYSEL` for BCM2711 UTMI+ High-Speed, used
  GIC INTID 105 (`32 + 73`) in `board_bcm2711.c`, validated `bmRequestType`
  direction bits, moved EP0 staging buffers into `struct usb_ep0_ctx`, and set
  `iSerialNumber = 3`.
- Fixed critical `arm64` kernel, `libc`, and early console bugs: changed
  `__sys1` through `__sys6` in `libc/arch/arm64/include/sys/arch/syscall.h` to
  read-write `"+r"(_a0)`, fixed `PL011_CR_TXE`/`RXE` bitmasks and 115200 baud
  divisors in `kernel/arch/arm64/pl011.c`, fixed `TCR_EL1` `IRGN1`/`ORGN1`,
  `EPD1`, `IPS`, `PXN`/`UXN`, `tlbi vmalle1`, and 4 KiB linker section alignment
  in `mmu.c`/`vectors.S`/`linker.ld`, initialized `cnthctl_el2` and
  `cntvoff_el2` in the `EL3` boot path and full `MPIDR` affinity masking in
  `boot.S`, queried `GICD_TYPER` in `gic.c`, and added `CONSOLE_EARLY_FN` to
  `arch_console_*` in `kernel/lib/console.c`.
- Fixed `vfsserv` `handle_read()` to fall back from `ro_data` to `data` and
  stored static `/etc/ld.so.conf` directly in `ro_data` so read-only tmpfs files
  return their text instead of NUL bytes. Added an async-signal-safe `readlink`
  fallback to Ring 3 `execve()` for symlinked executables (`/usr/bin/getent`,
  `/usr/bin/ldd`, `/usr/sbin/ldconfig`), added `$<TARGET_OBJECTS:libcso_obj>` to
  the `libc.so` CMake `DEPENDS` list for incremental rebuilds, and fixed
  `tools/posix/audit_lib.py` `_BIN_TARGET_RE` to match dynamic `bin/`
  executables in `posix.symbol_diff`.
- Routed `/boot/ld.so` `ldd` trace output and error diagnostics through generic
  `fd 1`/`fd 2` IPC dispatch (console, PTY, pipe, and VFS files) as an
  alternative to hardcoded `SYS_DEBUG_LOG`, so `ldd` output shows in SSH PTYs,
  non-interactive SSH commands, shell pipes, and file redirection. Verified via
  pipe, file, and PTY capture in `lddtest`, real SSH exec and PTY tests in
  `ipc.sshd_e2e`, and a static `SYS_DEBUG_LOG` guard in
  `arch.microkernel_boundary`.

### Added

- Added `cmake/tzcode.cmake` to download and cross-compile public-domain IANA
  `tzcode` and `tzdata` `2025b` for Ring 3 (`zic` and `zdump` linked dynamically
  to `libc.so` with `-DALL_STATE`, generated `/bin/sh` `tzselect`, and compiled
  slim `TZif` files plus tables in `/usr/share/zoneinfo` and `boot.tar`), with
  QEMU verification of pre-populated zoneinfo, Ring 3 `zic` compilation, DST
  transitions in `tests/tztest`, and CTest packaging checks in `libc.tzcode`
  {need:: SWR_LIBC_0039}.
- Added native `/usr/bin/getent` in `bin/utils/getent.c` (linked dynamically to
  `libc.so`) for `passwd`, `group`, `hosts`, `services`, and `protocols` lookups
  and full table enumeration, `/usr/bin/getent` symlink and `/etc/nsswitch.conf`
  `files` defaults in `vfsserv`, QEMU verification of `C` and `C.UTF-8`
  `setlocale`/`nl_langinfo` in both `libc.a` and `libc.so`, and a `boot.tar`
  check confirming no external `LC_*` files are packed {need:: SWR_LIBC_0038}.

- Added native `ldd` trace mode to `/boot/ld.so` (`argv[0]` ending in `ldd` or
  `LD_TRACE_LOADED_OBJECTS=1`) with `/etc/ld.so.conf` search and `/usr/bin/ldd`
  symlink {need:: SWR_LIBC_0036}.
- Added native `/usr/sbin/ldconfig` in `bin/utils/ldconfig.c` linked dynamically
  to `libc.so` to keep `DT_SONAME` symlinks, verified with `zlibtest`,
  `openssltest`, and `sshd` in QEMU `lddtest` {need:: SWR_LIBC_0037}.
- Added agent workflow guards and fast-stop QEMU diagnostics (`WDR_0013`).
  `tests/test_runner.py` now stops immediately on kernel faults, halts, and
  completed boot suites with missing patterns, with process and `llvm-addr2line`
  diagnostics. `scripts/env.sh` adds `build-code`, `test-fast`, `next-ids`,
  `task`, `check-text`, `check-ste`, and `check-fast` commands with argument
  guards. `docs/00-overview/codebase-map.md` and `AGENTS.md` add compact layout
  and command references.
- The project added the terminal runtime design for full-screen editors and
  multiplexers (`ADR_0060`), roadmap item `RDM_0013`, and tasks `TSK_0236` to
  `TSK_0243` for Vim, tmux, and Neovim over SSH and nested PTYs. It covers
  ttyserv line-discipline hardening, `fsync`, `wcwidth`, `wcswidth`, and a
  `terminfo` database.
- The CMake build makes shared `libcrypto.so.3` and `libssl.so.3` (sonames
  `libcrypto.so.3` and `libssl.so.3`) with `libcrypto.so` and `libssl.so`
  symlinks and the static archives. It installs both shared libraries into the
  Ring 3 sysroot and puts them in the boot image {need:: SWR_LIBC_0035}.
- `openssltest` links as an `ET_DYN` PIE executable to `libssl.so.3`,
  `libcrypto.so.3`, and `libc.so` with `PT_INTERP=/boot/ld.so`. It does tests of
  the `libcrypto` functions and TLS 1.3 in QEMU through `/boot/ld.so` {need::
  SWR_LIBC_0035}.
- The CMake build makes shared `libz.so.1` (soname `libz.so.1`) with a `libz.so`
  symlink and static `libz.a`. It installs `libz.so.1` into the Ring 3 sysroot
  and puts `libz.so.1` in the boot image {need:: SWR_LIBC_0034}.
- `zlibtest` links as an `ET_DYN` PIE executable to `libz.so.1` and `libc.so`
  with `PT_INTERP=/boot/ld.so`. It does tests of `zlib` in QEMU through
  `/boot/ld.so` {need:: SWR_LIBC_0034}.
- Ring 3 compiles shared `-fPIC` `libc.so` (soname `libc.so`) with static
  `libc.a` in the sysroot. The build puts `libc.so` in the boot image {need::
  SWR_LIBC_0033}.
- The new `microkernel_add_user_dynamic_executable` CMake function links
  `ET_DYN` PIE executables with `PT_INTERP=/boot/ld.so` and `DT_NEEDED=libc.so`
  through a `FILEHDR PHDRS` linker script {need:: SWR_LIBC_0033}.
- Dynamic executables send `dlopen`, `dlsym`, `dlclose`, and `dladdr` calls to
  `/boot/ld.so` through weak `ldso_*` exports in shared `libc.so` {need::
  SWR_LIBC_0033}.
- `ADR_0059` records the dynamic `libc` conventions. Those rules include image
  base 0, constructor division between `ld.so` and `__libc_start_main`, no ELF
  TLS in `libc.so`, weak exports, eager aliases, and `dlclose` rules {need::
  ADR_0059}.
- The project added roadmap item `RDM_0012` for full POSIX.1-2024 utility
  compatibility and 157 tasks (`TSK_0079` to `TSK_0235`), one for each utility
  in `tests/posix/issue8-manifest.tsv`. Each task includes command-line options,
  operands, synopsis, `stdin`, `stdout`, `stderr`, input files, output files,
  environment parameters, asynchronous events, and exit status.
- The project added workflow decision `WDR_0012` to classify new user-space
  utilities into native Ring 3 components (`/boot/ld.so`, `libc`, `bin/`) or
  out-of-tree CMake builds (`cmake/<pkg>.cmake`). It also added roadmap item
  `RDM_0011` and tasks `TSK_0075` to `TSK_0078` (`ldd`/`ldconfig`, `getent` with
  internal `C.UTF-8` locale, IANA `tzcode`, and `tar` from
  `libarchive`/`bsdtar`).
- The project added the automatic Hardware-in-the-Loop (HIL) test document and
  the Raspberry Pi 400 USB-C HIL specification in `docs/60-verification/`. It
  also added four-step QEMU-to-HIL workflow decision `WDR_0011`, initial USB
  CDC-ACM console decision `ADR_0058`, roadmap item `RDM_0010`, and tasks
  `TSK_0067` to `TSK_0074`.
- The kernel added `ET_DYN` and `PT_INTERP` executable load code with SysV
  `auxv` entries (`AT_PHDR`, `AT_PHENT`, `AT_PHNUM`, `AT_BASE`, `AT_ENTRY`). The
  project also added freestanding Ring 3 dynamic linker `/boot/ld.so`
  (`ADR_0057`, `TSK_0061`). `/boot/ld.so` applies its own relocations and loads
  `DT_NEEDED` libraries through `/dev/vfs` with `LD_LIBRARY_PATH` before
  `/boot`, `/lib`, and `/usr/lib`. It then applies `R_X86_64_*` relocations,
  obeys W^X protections, starts `DT_INIT_ARRAY` constructors, and jumps to
  `AT_ENTRY`.

### Fixed

- The project changed the `tests/stresstest/test_stress.c` boot-quiescence count
  from 8 to 9 active processes (8 resident servers such as `blkdrv` plus
  `stresstest`). It also added post-test SMP zombie-stack wait loops. As a
  result, `stresstest` waits accurately for previous boot tests in coverage
  builds with no incorrect PMM leak errors.
- The project reclassified six mislabeled option-group entries in
  `tests/posix/issue8-manifest.tsv`. It moved `encrypt` and `setkey` from `BASE`
  to `XSI` and `posix_spawnattr_{get,set}sched{param,policy}` from `BASE` to
  `SPN`. Gate 2 (`posix.symbol_diff`) writes accurate POSIX.1-2024 Base
  interface counts (`751/1041`).
- `kernel/core/cov.c` serialized LLVM coverage output (`cov_dump_proc()`,
  `cov_dump_kernel()`, and `@@COV_COMPLETE@@`) with `g_console_lock` through
  `console_lock_irqsave()` and `console_unlock_irqrestore()`. SMP `printk()` and
  `ttyserv` `FD_OP_CONSOLE_TX` output no longer mix into base64 `.profraw`
  frames or drop `[OK]` test markers during `./scripts/env.sh coverage`.
- `tests/ipccli/main.c` added retry wait loops to `/dev/echo` name lookup. SMP
  boot schedule sequence does not cause incorrect `NAME_MSG_QUERY` errors.

### Changed

- All `bin/` executables (`sh`, the XCU utilities, `nc`, `ping`, and
  `sshd-setup`) link as `ET_DYN` PIE executables with `PT_INTERP=/boot/ld.so`
  and `DT_NEEDED=libc.so`. The primary Ring 3 boot servers stay statically
  linked, and `boot.tar` decreases from 52530688 to 24249352 bytes {need::
  SWR_LIBC_0033}.
- OpenSSH Portable `sshd`, `sshd-session`, and `ssh-keygen` link as `ET_DYN` PIE
  executables with `PT_INTERP=/boot/ld.so` and `DT_NEEDED` entries for shared
  `libcrypto.so.3`, `libz.so.1`, and `libc.so`. The `openssh_libssh` and
  `openssh_compat` archives compile with `-fPIC`, and `/boot/ld.so` resolves the
  shared libraries from the boot image at load time {need:: SWR_IPC_0016}.
- The project manually changed all 150 project documents (`README.md`,
  `AGENTS.md`, `CHANGELOG.md`, and non-immutable files in `docs/`) to obey STE
  rules and use one canonical word for each concept. It also typed all `TN:` and
  `TV:` entries in `technical_terms.txt`, cleaned `allowed_phrases.txt`, and
  changed the `#traceability-documents` anchor in `docs/index.md`,
  `config/sphinx/readme_include.py`, and `tests/traceability/test_tag_scan.py`.
- The project archived completed `RDM_0003` (`70/70` Base headers, `1037/1037`
  Base interfaces, `108/108` Base XCU utilities) into `docs/records/HISTORY.md`.
  It added `RDM_0009` to `docs/records/ROADMAP.md` and six dynamic-link tasks
  (`TSK_0061` to `TSK_0066`) to `docs/records/TASKS.md`. Those tasks include
  kernel `PT_INTERP`/SysV `auxv`, Ring 3 `ld.so`, shared `libc.so`, `libz.so.1`,
  OpenSSL, OpenSSH Portable, and `bin/` utilities.
- The project added Ring 3 sysroot OpenSSL `3.0.15` (`libcrypto.a`) and `zlib
  1.3.1` (`libz.a`) to OpenSSH Portable `9.9p2` (`cmake/openssh.cmake`,
  `cmake/openssh_config.h`, `TSK_0060`). `bin/utils/sshd_setup.c` added Ed25519,
  ECDSA P-256, and RSA-2048 host key creation and `Compression delayed`. CTest
  `ipc.sshd_e2e` added tests for RSA (`aes128-gcm@openssh.com`), ECDSA P-256
  (`ecdh-sha2-nistp256`), Ed25519, and `zlib@openssh.com` compressed SSH
  sessions.
- `tools/check_ste.py`, `scripts/build-agent.sh`, and `scripts/install-hooks.sh`
  switched optional STE checks to `ste-writing-skill` (`STE_WRITING_SKILL`) with
  a clean skip when the tool is missing. The project also simplified document
  rules in `AGENTS.md`, `README.md`, `CNV_0002`, and WDRs to refer to
  `ste-writing-skill`.
- The project added three tasks in `docs/records/TASKS.md` for Ring 3 OpenSSH
  Portable. `TSK_0055` includes host-to-guest network, `netserv` changes, `nc`,
  and `ping`. `TSK_0056` includes Ring 3 PTYs, `/dev/null`, `/dev/urandom`,
  `SCM_RIGHTS`, and OpenSSH `libc` APIs. `TSK_0057` includes OpenSSH Portable
  `sshd` and `ssh-keygen`.
- The project divided `pax` from `TSK_0046` into `TSK_0054` in
  `docs/records/TASKS.md`. File diff and patch utilities (`diff`, `cmp`, `comm`,
  `patch`) and the archive utility (`pax`) complete as focused milestones.
- The project changed `docs/records/TASKS.md` to put Ring 3 TCP/IP network
  (`TSK_0041`) and the five remaining network headers (`TSK_0047`) before XCU
  utility waves. It divided `TSK_0048` into `TSK_0048` (data, event, terminal,
  and user utilities) and `TSK_0053` (batch, print, and mail utilities).
- The project changed `docs/records/TASKS.md` to put i18n headers (`TSK_0038`)
  and `<dlfcn.h>` (`TSK_0040`) before XCU utility waves to complete non-network
  Base C headers first. It also divided large utility waves into
  `TSK_0043`/`TSK_0050`, `TSK_0046`/`TSK_0051`, and `TSK_0044`/`TSK_0052`.
- The project synced `tests/posix/issue8-manifest.tsv` with the new
  `posix-issue8-os-dev` manifest. It activated option groups (`PS`, `SIO`,
  `TSA`, `RPP`) in `libc/include/sys/_posix_opts.h`, `aio.h`, `sys/mman.h`,
  `sched.h`, `pthread.h`, `sysconf.c`, and Gate 2 (`ALT_OPTION_GROUPS` for
  `FSC|SIO` and `XSI|SIO`). It also added `TSK_0049` in `docs/records/TASKS.md`
  for seven new Base interfaces (`futimens`, `utimensat`, `lgamma*`, `tzset`,
  `tzname`).
- The project changed and divided the remaining POSIX.1-2024 Base task backlog
  in `docs/records/TASKS.md`. It recorded `<stdlib.h>` multibyte, `*_l` locale
  helpers, and `wcstoimax`/`wcstoumax` in `TSK_0037`. It divided wide `stdio`
  (`TSK_0045`), diff and archive utilities (`TSK_0046`), network Base headers
  (`TSK_0047`), and remaining batch utilities (`TSK_0048`). It moved
  `<regex.h>`/`<glob.h>` (`TSK_0039`), shell grammar (`TSK_0042`), and text
  utilities (`TSK_0043`, `TSK_0046`) before i18n catalogs (`TSK_0038`) and
  network tasks.
- The project rewrote the `User-space functionality (current support)` section
  of `README.md` from a shell-user, C17-programmer, and Ring 3 server/driver
  viewpoint. That section connects to `build/posix-symbol-diff.txt` for the full
  generated symbol report.

### Added

- The CMake build added `FetchContent` compilation of OpenSSL `3.0.15` LTS into
  the Ring 3 sysroot (`sysroot/usr/lib/libcrypto.a`, `sysroot/usr/lib/libssl.a`,
  `<openssl/*.h>`). The build downloads upstream source at build time with no
  vendored files in git. `tests/openssltest/test_openssl.c` added QEMU tests for
  SHA-256, AES-256-GCM, RSA-2048, ECDSA P-256, Ed25519, X.509, and TLS 1.3
  (`TSK_0059`, `SWR_LIBC_0031`, `ADR_0056`, `COMP_LIBC_0030`, `VER_LIBC_0031`).
- The CMake build added `FetchContent` compilation of `zlib` `1.3.1` into the
  Ring 3 sysroot (`sysroot/usr/lib/libz.a`, `<zlib.h>`, `<zconf.h>`). The build
  downloads upstream source at build time with no vendored files in git.
  `tests/zlibtest/test_zlib.c` added QEMU tests (`TSK_0058`, `SWR_LIBC_0030`,
  `ADR_0055`, `COMP_LIBC_0029`, `VER_LIBC_0030`).
- The CMake build added `FetchContent` compilation of OpenSSH Portable `9.9p2`
  (`/boot/sshd`, `/boot/sshd-session`, `/boot/ssh-keygen`) with no vendored
  source in git. `/boot/sshd-setup` starts on `init=sh` interactive boot with an
  Ed25519 host key, `/mnt/etc/passwd` (dev password `microkernel`), and
  `/mnt/etc/ssh/sshd_config`. CTest `ipc.sshd_e2e` added OpenSSH client tests
  for Ed25519 public-key exec, password login, and interactive `-tt` PTY
  sessions (`TSK_0057`, `SWR_IPC_0016`, `ADR_0054`, `COMP_IPC_0021`,
  `VER_IPC_0014`).
- Ring 3 added PTYs (`/dev/ptmx`, `/dev/pts/N`, `posix_openpt`, `grantpt`,
  `unlockpt`, `ptsname*`, `<sys/ioctl.h>`, `SIGWINCH`) and virtual character
  devices (`/dev/null`, `/dev/zero`, ChaCha20 `/dev/urandom`). It also added
  Ring 3 `AF_UNIX` `SCM_RIGHTS` FD dispatch and OpenSSH `libc` APIs
  (`<syslog.h>`, `<sys/time.h>`, `<sys/uio.h>`, `crypt`, `getrusage`, `pw`/`gr`
  iterators, `setresuid`/`setresgid`, `initgroups`, `daemon`, `chroot`). This
  change added the `SIGWINCH` default-ignore rule with no new Ring 0 syscalls
  (`TSK_0056`, `SWR_IPC_0015`, `SWR_LIBC_0029`, `ADR_0053`, `ICD_IPC_0018`,
  `ICD_LIBC_0018`, `COMP_IPC_0020`, `COMP_LIBC_0028`, `VER_IPC_0013`,
  `VER_LIBC_0029`).
- `scripts/env.sh run` added localhost-only host-to-guest TCP port maps
  (`2222:22,8080:8080`). `servers/netserv/` added 32 KiB TCP RX buffers,
  window-update ACKs, passive ARP cache entries, duplicate-`SYN` replies, and TX
  virtqueue backpressure. The project also added Ring 3 `nc` and `ping`
  utilities and CTest `ipc.net_hostfwd` (`TSK_0055`, `SWR_IPC_0014`, `ADR_0052`,
  `COMP_IPC_0019`, `VER_IPC_0012`).
- Ring 3 `bin/utils/` added POSIX.1-2024 XCU `at`, `batch`, `crontab`, `lp`, and
  `mailx` (`TSK_0053`, `SWR_LIBC_0028`, `ADR_0051`, `COMP_LIBC_0027`,
  `VER_LIBC_0028`). That change brought the project to 108/108 Base XCU
  utilities, 70/70 Base C headers, and 1037/1037 Base C interfaces with QEMU
  tests in `tests/shtest/test_sh.c`.
- Ring 3 `bin/utils/` added POSIX.1-2024 XCU `uuencode`, `uudecode`, `logger`,
  `tput`, `tabs`, `mesg`, `write`, and `newgrp` (`TSK_0048`, `SWR_LIBC_0027`,
  `ADR_0050`, `COMP_LIBC_0026`, `VER_LIBC_0027`). That change raised Gate 2 from
  95/108 to 103/108 Base XCU utilities with QEMU tests in
  `tests/shtest/test_sh.c`.
- Ring 3 added POSIX.1-2024 XCU `bc` (`-l`) in `bin/bc/` and `m4` in
  `bin/utils/m4.c` (`TSK_0052`, `SWR_LIBC_0026`, `ADR_0049`, `COMP_LIBC_0025`,
  `VER_LIBC_0026`). That change raised Gate 2 from 93/108 to 95/108 Base XCU
  utilities with QEMU tests in `tests/shtest/test_sh.c`.
- Ring 3 added POSIX.1-2024 XCU `awk` in `bin/awk/` and `ed` in `bin/utils/ed.c`
  with `<regex.h>` and `<math.h>` (`TSK_0044`, `SWR_LIBC_0025`, `ADR_0048`,
  `COMP_LIBC_0024`, `VER_LIBC_0025`). That change raised Gate 2 from 91/108 to
  93/108 Base XCU utilities with QEMU tests in `tests/shtest/test_sh.c`.
- Ring 3 `bin/utils/` added POSIX.1-2024 XCU `split`, `csplit`, `fold`,
  `expand`, `unexpand`, `strings`, `tsort`, `file`, and `pr` (`TSK_0051`,
  `SWR_LIBC_0024`, `ADR_0047`, `COMP_LIBC_0023`, `VER_LIBC_0024`). That change
  raised Gate 2 from 82/108 to 91/108 Base XCU utilities with QEMU tests in
  `tests/shtest/test_sh.c`.
- Ring 3 `bin/utils/pax.c` added POSIX.1-2024 XCU `pax` (`TSK_0054`,
  `SWR_LIBC_0023`, `ADR_0046`, `COMP_LIBC_0022`, `VER_LIBC_0023`). It has read,
  write (`-w`), archive (`-r`), and copy (`-rw`) modes for `<tar.h>` `ustar` and
  `<cpio.h>` ODC formats with `-s` regex path changes. That change raised Gate 2
  from 81/108 to 82/108 Base XCU utilities.
- Ring 3 `bin/utils/` added POSIX.1-2024 XCU `diff`, `cmp`, `comm`, and `patch`
  (`TSK_0046`, `SWR_LIBC_0022`, `ADR_0045`, `COMP_LIBC_0021`, `VER_LIBC_0022`).
  That change raised Gate 2 from 77/108 to 81/108 Base XCU utilities with
  unified, standard, context, and opposite-patch tests in
  `tests/shtest/test_sh.c`.
- Ring 3 `bin/utils/` added POSIX.1-2024 XCU `sort`, `uniq`, `cut`, `tr`,
  `tail`, `tee`, `paste`, `join`, and `cksum` (`TSK_0050`, `SWR_LIBC_0021`,
  `ADR_0044`, `COMP_LIBC_0020`, `VER_LIBC_0021`). That change raised Gate 2 from
  68/108 to 77/108 Base XCU utilities with QEMU pipeline tests in
  `tests/shtest/test_sh.c`.
- Ring 3 added the remaining five POSIX.1-2024 Base network headers
  (`<netinet/in.h>`, `<netinet/tcp.h>`, `<arpa/inet.h>`, `<net/if.h>`, and
  `<netdb.h>`). It connected `AF_INET`/`AF_INET6` sockets, `sendmsg`, `recvmsg`,
  `sockatmark`, and multi-server `ppoll`/`select` through `/dev/net`
  (`TSK_0047`, `SWR_LIBC_0020`, `ADR_0043`, `ICD_LIBC_0017`, `COMP_LIBC_0019`,
  `VER_LIBC_0020`). That change reached 70/70 Base C headers and 1037/1037 Base
  C interfaces with no Ring 0 changes.
- Ring 3 added the VirtIO 1.0 PCI `virtio-net` driver and TCP/IP/loopback server
  `netserv` (`/dev/net`) with no Ring 0 syscall or module changes (`TSK_0041`,
  `SWR_IPC_0013`, `ADR_0042`, `ICD_IPC_0017`, `COMP_IPC_0018`, `VER_IPC_0011`).
  This change added `libc/include/sys/net.h` and `servers/netserv/` with MMIO
  BARs, 17-page adjacent DMA RX/TX virtqueues, and IOAPIC IRQ pulses. `netserv`
  includes loopback, Ethernet, ARP, IPv4, IPv6, ICMPv4, ICMPv6, UDP, TCP, and
  poll. It also added QEMU `-netdev user` and `virtio-net-pci` setup, plus
  `tests/nettest/test_net.c` for hardware ARP/ICMPv4 to SLIRP gateway `10.0.2.2`
  and dual-stack IPv4/IPv6 loopback ICMP/UDP/TCP tests.
- Ring 3 `bin/utils/` added POSIX.1-2024 XCU `grep`, `sed`, `find`, `xargs`,
  `expr`, and `printf` (`TSK_0043`, `SWR_LIBC_0019`, `ADR_0041`,
  `COMP_LIBC_0018`, `VER_LIBC_0019`). The utilities include BRE/ERE/fixed
  `grep`, full stream `sed` (`-E`, backrefs, hold space, `y///`, jumps), `find`
  (`-name`, `-type`, Issue 8 `-print0`, `-exec`), `xargs` (Issue 8 `-0`, `-n`,
  `-I`), `expr` (arithmetic, compare, BRE `:`), and `printf` (format loops,
  `%b`). That change raised Gate 2 to `68/108` Base utilities (+6, 63.0%) with
  QEMU tests (`shtest`) and no Ring 0 changes.
- Ring 3 `/boot/sh` completed POSIX.1-2024 XCU shell grammar and standard
  built-in commands (`TSK_0042`, `SWR_LIBC_0018`, `ADR_0040`, `COMP_LIBC_0017`,
  `VER_LIBC_0018`). The change divided `bin/sh/` into `lexer.c`, `parser.c`,
  `expand.c`, `exec.c`, `builtins.c`, and `main.c`. It added compound commands
  (`if`, `for`, `while`, `until`, `case`, subshells, `{ ... }` groups), shell
  functions, `$(...)`, `$((...))`, parameter expansions, here-documents
  (`<<`/`<<-`), `<glob.h>` path expansion, and `trap`. It also added standard
  built-in commands (`.`, `:`, `alias`, `unalias`, `command`, `eval`, `exec`,
  `getopts`, `hash`, `return`, `shift`, `times`, `break`, `continue`,
  `readonly`). That change raised Gate 2 to `62/108` Base utilities (+7, 57.4%)
  with QEMU tests (`shtest`) and no Ring 0 changes.
- Ring 3 added ELF64 `ET_DYN` dynamic load code and POSIX.1-2024 `<dlfcn.h>`
  (`TSK_0040`, `SWR_LIBC_0017`, `ADR_0039`, `ICD_LIBC_0016`, `COMP_LIBC_0016`,
  `VER_LIBC_0017`). `libc/src/dlfcn.c` added `dlopen`, `dlsym` (`RTLD_DEFAULT`,
  `RTLD_NEXT`), `dlclose`, thread-local `dlerror`, and `dladdr` (`Dl_info_t`).
  It uses adjacent W^X `mmap`/`mprotect`, `x86-64` relocations, SysV/GNU hash
  symbol tables, and `DT_INIT_ARRAY`/`DT_FINI_ARRAY` arrays. The build added
  `microkernel_add_user_shared_library` and `libdltest.so` in
  `tests/utilstest/dlplugin.c`. That change reached 100% of non-network Base
  headers (`65/70`) and `1000/1037` Base interfaces (+5, 96.4%) in Gate 2 with
  no Ring 0 changes.
- Ring 3 added POSIX.1-2024 `<langinfo.h>`, `<monetary.h>`, `<nl_types.h>`,
  `<iconv.h>`, `<libintl.h>`, and seven i18n CLI utilities (`TSK_0038`,
  `SWR_LIBC_0016`, `ADR_0038`, `ICD_LIBC_0015`, `COMP_LIBC_0015`,
  `VER_LIBC_0016`). The library added `nl_langinfo*`, `strfmon*`, `iconv`
  (`US-ASCII`/`ISO-8859-1`/`UTF-8`/`UTF-16`/`UTF-32` with `//IGNORE` and
  `//TRANSLIT`), `catopen`/`catgets`/`catclose`, and binary `.mo` `<libintl.h>`
  (`gettext*`/`ngettext*`/`*textdomain*` with `Plural-Forms`). Ring 3 also added
  `locale`, `localedef`, `iconv`, `gencat`, `msgfmt`, `gettext`, and `ngettext`.
  That change raised Gate 2 to `64/70` Base headers (+5), `995/1037` Base
  interfaces (+25), and `55/108` Base utilities (+7). QEMU (`utilstest`) and
  CTest Gates 1 and 2 completed with no Ring 0 changes.
- Ring 3 `libc` added POSIX.1-2024 `<regex.h>`, `<glob.h>`, `<wordexp.h>`,
  `<tar.h>`, and `<cpio.h>` (`TSK_0039`, `SWR_LIBC_0015`, `ADR_0037`,
  `ICD_LIBC_0014`, `COMP_LIBC_0014`, `VER_LIBC_0015`). This change added BRE/ERE
  pattern match (`regcomp`, `regexec`, `regerror`, `regfree`) in
  `libc/src/regex.c` and path match (`glob`, `globfree`) in `libc/src/glob.c`.
  It also added word expansion (`wordexp`, `wordfree`) in `libc/src/wordexp.c`
  and archive header macros in `<tar.h>` and `<cpio.h>`. It raised Gate 2 to
  `59/70` Base headers (+5) and `970/1037` Base interfaces (+8). QEMU
  (`utilstest`) and CTest Gates 1 and 2 completed with no Ring 0 changes.
- Ring 3 added wide-oriented `FILE` streams, `*wprintf`, `*wscanf`, and
  `open_wmemstream` (`TSK_0045`, `SWR_LIBC_0014`, `ADR_0036`, `ICD_LIBC_0013`,
  `COMP_LIBC_0013`, `VER_LIBC_0014`). `libc/src/stdio.c` added `fwide`,
  `open_wmemstream`, `fgetwc`/`fgetws`/`fputwc`/`fputws`/`getwc`/`getwchar`/
  `putwc`/`putwchar`/`ungetwc`, and stream `mbstate_t`. This change also added
  `fwprintf`/`wprintf`/`swprintf`/`v*wprintf` in `libc/src/wchar_printf.c` and
  `fwscanf`/`wscanf`/`swscanf`/`v*wscanf` in `libc/src/wchar_scanf.c`. It
  completed 100% of Base `<stdio.h>` and `<wchar.h>` in Gate 2 (`962/1037` Base
  interfaces, +23). QEMU (`stdiotest`) and CTest Gates 1 and 2 completed with no
  Ring 0 changes.
- Ring 3 `libc` added POSIX.1-2024 `<locale.h>`, `*_l` locale helpers,
  `<stdlib.h>` multibyte conversions, `<wctype.h>`, and primary `<wchar.h>`
  (`TSK_0037`, `SWR_LIBC_0013`, `ADR_0035`, `ICD_LIBC_0012`, `COMP_LIBC_0012`,
  `VER_LIBC_0013`). `libc/src/locale.c` added `C` and `C.UTF-8` locales
  (`setlocale`, `localeconv`, `newlocale`, `duplocale`, `freelocale`,
  `uselocale` on `FS.base` TLS, `getlocalename_l`). This change added `*_l`
  helpers in `<ctype.h>`, `<strings.h>`, `<string.h>`, and `<time.h>`, plus
  `MB_CUR_MAX` and `mblen`/`mbtowc`/`wctomb`/`mbstowcs`/`wcstombs`. It also
  added all 36 `<wctype.h>` functions in `libc/src/wctype.c` and 51 primary
  `<wchar.h>` plus `<inttypes.h>` `wcstoimax`/`wcstoumax` functions in
  `libc/src/wchar_{mb,str,conv}.c`. It raised Gate 2 to `54/70` Base headers and
  `939/1037` Base interfaces (+123). QEMU (`libctest`) and CTest Gates 1 to 3
  completed with no Ring 0 changes.
- Ring 3 `libc` and `vfsserv` added POSIX.1-2024 Base `futimens`/`utimensat`,
  `lgamma*`, and `tzset`/`tzname` (`TSK_0049`, `SWR_LIBC_0012`, `ADR_0034`,
  `ICD_LIBC_0011`, `COMP_LIBC_0011`, `VER_LIBC_0012`). This change added
  `UTIME_NOW`, `UTIME_OMIT`, `futimens`, and `utimensat` through
  `VFS_OP_UTIMENS` with isolated `st_atim`/`st_mtim`/`st_ctim` timestamps,
  `ext2_set_times()` persistence, and a changed `bin/utils/touch.c`. It also
  added Lanczos `lgamma`, `lgammaf`, and `lgammal` in `<math.h>` and
  `<tgmath.h>`, plus `tzset` and `tzname[2]` in `<time.h>` with no XSI global
  leakage. It raised Gate 2 to `816/1037` Base interfaces with QEMU (`vfstest`,
  `mathtest`, `timetest`) and CTest Gates 1 to 3 tests and no Ring 0 changes.
- Ring 3 `libc` added ISO C17 and POSIX.1-2024 `<complex.h>` and `<tgmath.h>`
  (`TSK_0036`, `SWR_LIBC_0011`, `ADR_0033`, `ICD_LIBC_0010`, `COMP_LIBC_0010`,
  `VER_LIBC_0011`). `libc/src/complex.c` added `CMPLX`/`CMPLXF`/`CMPLXL` and all
  66 `float`, `double`, and `long double` complex functions.
  `libc/src/complex_arith.c` added Annex G `__mul{s,d,x}c3` and `__div{s,d,x}c3`
  runtime helpers, and `libc/include/tgmath.h` added pure C17 `_Generic`
  dispatch. The change recorded those two headers in Gates 1 and 2 (`51/70` Base
  headers, `820/1041` Base interfaces) with QEMU tests in
  `tests/mathtest/test_math.c` and no Ring 0 changes.
- Ring 3 `libc` completed POSIX.1-2024 Base `<stdio.h>`, `<stdlib.h>`,
  `<string.h>`, and `<time.h>` (`TSK_0035`, `SWR_LIBC_0010`, `ADR_0032`,
  `ICD_LIBC_0009`, `COMP_LIBC_0009`, `VER_LIBC_0010`). `<stdio.h>` added
  `scanf*` (`libc/src/stdio_scanf.c`), `getline`/`getdelim`, `dprintf`/
  `vdprintf`, `asprintf`/`vasprintf`, float `printf` format, `fmemopen`,
  `open_memstream`, `freopen`, and `fgetpos`/`fsetpos`. `<stdlib.h>` added
  IEEE-754 `strtod`/`strtof`/`strtold`/`atof` (`libc/src/stdlib_float.c`),
  `aligned_alloc` (`libc/src/malloc.c`), `quick_exit`/`at_quick_exit`,
  `div`/`ldiv`/`lldiv`, `rand`/`srand`, `qsort_r`, and `getsubopt`. `<string.h>`
  added `stpcpy`, `stpncpy`, `memmem`, and `strerror_r`. `<time.h>` added
  `time`, `difftime`, `clock`, `timespec_get`, `gmtime*`, `localtime*`,
  `mktime`, `asctime*`, `ctime*`, and `strftime` (`libc/src/time_cal.c`). These
  changes had no Ring 0 expansion and completed `stdiotest`, `timetest`, and
  Gates 1 to 3.
- The project put the small Ring 0 microkernel boundary rule at top-level
  governance in `AGENTS.md`, `CNV_0007`, and `WDR_0010` (`SWR_DOCS_0006`,
  `VER_DOCS_0007`). It also added automatic CTest gate
  `arch.microkernel_boundary` (`tests/arch/test_microkernel_boundary.py` and
  `tests/arch/microkernel_allowlist.json`) for ADR-backed allowlists on
  `kernel/core/*.c` modules, `SYS_*` syscalls, and `struct __k_fd_entry`.
- The project recorded the headless QEMU test harness architecture, boot modes,
  and error triage model in `docs/60-verification/qemu-harness.md`. It also
  added the `qemu-debug` agent skill (`docs/skills/qemu-debug/SKILL.md`) to
  examine monitor registers, get LLVM kernel symbols, and isolate SMP races.
- The project added POSIX.1-2024 Base signals, `waitid`, `_Fork`,
  `popen`/`system`, ISO C17 `<threads.h>`, and named `MAP_SHARED` semaphores
  (`TSK_0034`, `SWR_PROC_0012`, `ADR_0031`, `ICD_LIBC_0008`, `COMP_LIBC_0008`,
  `VER_PROC_0010`). It also added XCU utilities `sleep`, `time`, `timeout`,
  `nohup`, and `sh` `wait`. `SYS_FUTEX` added physical-frame IDs on `VMM_SHARED`
  pages for Ring 3 `sem_open`/`sem_close`/`sem_unlink`. The kernel added
  `SYS_SIGTIMEDWAIT` (`64`), `SYS_SIGSUSPEND` (`65`), `SYS_SIGQUEUE` (`66`),
  `THREAD_STOPPED`, and `PROC_WAIT_*` flags. `vfsserv` added `/bin -> /boot` and
  `fexecve` lookup through `VFS_OP_RESOLVE`. Ring 3 `libc` added flat
  `siginfo_t`, `<threads.h>` on `<sys/_pthread_types.h>`, LIFO `pthread_atfork`,
  and `PTHREAD_MUTEX_ROBUST` (`EOWNERDEAD` and `ENOTRECOVERABLE`), with QEMU and
  Gates 1 to 3 tests.
- The project added POSIX.1-2024 Base VFS links, permissions, FIFOs, positional
  I/O, directory enumeration, `<sys/statvfs.h>`, temporary-file helpers, and 15
  XCU Base file utilities (`TSK_0033`, `SWR_IPC_0012`, `ADR_0030`,
  `ICD_IPC_0016`, `COMP_IPC_0017`, `VER_IPC_0010`). `vfsserv` added `VFS_OP`
  `16` to `24`, symlink lookup with `ELOOP`, `nlink` counts, 4 KiB synchronous
  FIFO buffers, `pread`/`pwrite`, `VFS_READDIR_NEXT`, and `statvfs`. Ring 3
  `libc` added 32 Base functions with no `XSI` leakage. Ring 3 added `chmod`,
  `chown`, `chgrp`, `ln`, `mkfifo`, `readlink`, `realpath`, `touch`, `rmdir`,
  `df`, `du`, `dd`, `basename`, `dirname`, and `pathchk`. These utilities
  completed `utilstest`, `shtest`, and Gates 1 to 3.
- The project added POSIX.1-2024 Base process credentials, `<pwd.h>`, `<grp.h>`,
  and `<sys/resource.h>` (`TSK_0032`, `SWR_PROC_0011`, `ADR_0029`,
  `ICD_PROC_0010`, `COMP_PROC_0010`, `VER_PROC_0009`). `pcb_t` added
  `uid`/`euid`/`suid`, `gid`/`egid`/`sgid`, supplementary groups, `nice`, and
  `rlimit` tables with `SYS_PROC_CRED` (`62`), `SYS_PROC_RLIMIT` (`63`), and
  kernel `RLIMIT_NOFILE` checks. `libc/src/cred.c` added 21 Base functions with
  no `XSI` leakage. Ring 3 added XCU utilities `id`, `logname`, `nice`, and
  `renice`, plus `sh` built-in commands `umask` and `ulimit`. `ps` changed to
  show process UIDs, GIDs, and nice values, with tests in `utilstest`, `shtest`,
  and Gates 1 to 3.
- Gate 2 (`posix.symbol_diff`, `tools/posix/audit_lib.py`,
  `tests/posix/test_symbol_diff.py`, `CMakeLists.txt`) added an index of
  POSIX.1-2024 `XCU` Base utilities. That gate makes sure that each executable
  in `bin/CMakeLists.txt` is in `boot.tar` and belongs to POSIX.1-2024 Base
  (`BDR_0004`). It also writes `utilities_base_implemented` and `## Missing
  BASE/CX/OB Utilities` into `build/posix-symbol-diff.txt`.
- The project added POSIX.1-2024 Base process inspection, configuration, and TTY
  dimension and name interfaces (`TSK_0031`, `SWR_PROC_0010`, `ADR_0028`,
  `ICD_PROC_0009`, `COMP_PROC_0009`, `VER_PROC_0008`). The kernel added
  `pcb_t.comm`, `pcb_t.args`, and read-only `FD_OP_PROC_LIST` (`ProcList()` in
  `<sys/proc.h>`). Ring 3 `libc` added `sysconf`, `confstr`, `pathconf`,
  `fpathconf`, `gethostname`, `ctermid`, `ttyname`, `ttyname_r`, `tcgetsid`,
  `tcgetwinsize`, and `tcsetwinsize` with `ttyserv`
  `TTY_OP_{GETSID,GETWINSIZE,SETWINSIZE}` and no non-POSIX names. Ring 3 also
  added XCU utilities `ps`, `getconf`, `tty`, and `stty`. Gate 2 changed to
  count standard header macros in `build/posix-symbol-diff.txt`, with tests in
  `utilstest`, `shtest`, and Gates 1 to 3.
- The project added business decision `BDR_0004`
  (`docs/10-product/bdr/BDR_0004.md`) and changed `CNV_0004` to keep public
  user-space headers, `libc`, and utilities in POSIX.1-2024. Future non-POSIX
  items must have an explicit `BDR_` or `ADR_` record. The project also added
  the dependency-ordered POSIX.1-2024 Base backlog (`TSK_0031` to `TSK_0044`) in
  `docs/records/TASKS.md`.
- The kernel added multi-core SMP boot and spinlock safety (`TSK_0025`,
  `SWR_PROC_0009`, `ADR_0027`, `COMP_PROC_0008`, `VER_PROC_0007`).
  `kernel/core/acpi.c` parses ACPI `MADT` Processor Local APIC entries. The
  kernel added portable spinlocks (`kernel/include/kernel/spinlock.h`),
  CPU-local data (`kernel/include/kernel/smp.h`, `kernel/core/smp.c`), and the
  `x86-64` 16-bit to 64-bit `INIT`/`SIPI` AP trampoline
  (`kernel/arch/x86-64/ap_trampoline.S`). It added CPU-local GDT/TSS/`GS.base`/
  `swapgs`, `x86-64-v3` `XSAVE`/`XCR0` AP initialization, Reschedule (`0xF0`)
  and synchronous TLB Shootdown (`0xF1`) IPIs, and CPU-local idle threads. The
  change added spinlocks across `sched`, `pmm`, `kheap`, `vmm`, `ipc`, `proc`,
  `time`, `signal`, `intr`, `shm`, `entropy`, `cov`, and `printk`. It also added
  `online_cpus`/`cpu_count` in `struct __k_sys_stats`/`boot_info_t`, Ring 3
  `tests/smptest/`, and 4-core CTest `proc.smp_cores`
  (`tests/boot/test_smp_cores.py`).
- Ring 3 `vfsserv` mounted a writable rev-1 `ext2` on-disk filesystem at `/mnt`
  on `/dev/blk` (`servers/vfsserv/ext2.{h,c}`, `servers/vfsserv/main.c`). It has
  automatic format and mount, level-0 and single-indirect blocks, write-through
  `open`/`read`/`write`/`ftruncate`, `mkdir`, `unlink`, `rmdir`, `rename`,
  `EXDEV`, and unlinked-open inode cleanup. This change also added Ring 3
  `tests/ext2test/` and CTest `ipc.vfs_persist`
  (`tests/boot/test_ext2_persist.py`) (`SWR_IPC_0011`, `COMP_IPC_0016`,
  `VER_IPC_0009`, `TSK_0028`).
- The kernel added `CAP_SYS_INTR`-gated `SYS_VM_MAP_MMIO`, `SYS_DMA_ALLOC`, and
  `SYS_PCI_CFG` syscalls (`kernel/core/vmm.c`, `kernel/core/intr.c`,
  `kernel/arch/x86-64/arch.c`) with Ring 3 wrappers in
  `libc/include/sys/intr.h`. The project added the `/dev/blk` IPC protocol
  (`libc/include/sys/blk.h`) and the Ring 3 VirtIO 1.0 PCI block driver
  (`servers/blkdrv/`). It also added Ring 3 `tests/blktest/` and CTest
  `ipc.blk_persist` (`tests/boot/test_blk_persist.py`) (`SWR_IPC_0010`,
  `ICD_IPC_0015`, `COMP_IPC_0015`, `VER_IPC_0008`, `TSK_0024`).
- Ring 3 `libc` added POSIX.1-2024 `<fenv.h>` (`libc/arch/x86-64/fenv.c`:
  `MXCSR` and x87 float modes and flags) and `<math.h>`
  (`libc/src/math_{basic,round,exp,trig}.c`). `<math.h>` includes IEEE-754 class
  and compare macros and the Base/CX `float`, `double`, and `long double` math
  library. It uses `x86-64-v3` hardware `FMA`, `vsqrtsd`/`vsqrtss`, and
  `vroundsd`/`vroundss`. The change recorded those two headers in Gates 1 and 2
  and added Ring 3 QEMU suite `tests/mathtest/` (`SWR_LIBC_0009`,
  `ICD_LIBC_0007`, `COMP_LIBC_0007`, `VER_LIBC_0009`, `TSK_0030`).
- The kernel added the `x86-64-v3` minimum CPU baseline check at initial boot
  (`CPUID` check stops older CPUs before `x86-64-v3` instructions operate).
  `switch.S` and `sched.c` changed to dynamic 64-byte-aligned `XSAVE`/`XRSTOR`
  context switch code with optional `AVX-512` `XCR0` checks, and `boot_info_t`
  added `BOOT_CPU_*` flags. The build compiled Ring 3 with `-march=x86-64-v3`
  and Ring 0 with scalar `x86-64-v3` integer instructions (`POPCNT`,
  `TZCNT`/`LZCNT`, `BMI1`/`BMI2`). The project changed `pmm.c` (`POPCNT` word
  reserve and adjacent scan), `kernel/lib/string.c` (64-bit scalar word
  operations), `kheap.c`, and `libc/src/string.c` (256-bit `AVX2`
  `memcpy`/`memmove`/`memset`). It also added `tests/simdtest/` and CTest
  `boot.x86_64_v3` (`SWR_BOOT_0005`, `COMP_BOOT_0005`, `VER_BOOT_0004`,
  `TSK_0029`).

### Changed

- The project recorded `ADR_0026` to set the minimum `x86-64` CPU baseline to
  `x86-64-v3` (`XSAVE`, `AVX`, `AVX2`, `FMA`, `BMI1`, `BMI2`, with optional
  `AVX-512` checks and `XSAVE`/`XRSTOR` context switch code). It added draft
  requirements `SWR_BOOT_0005` and `SWR_LIBC_0009`, and put `TSK_0029` and
  `TSK_0030` (`<math.h>` and `<fenv.h>`) before `TSK_0024`, `TSK_0028`, and
  `TSK_0025` in `docs/records/TASKS.md`.
- The project recorded the optional automatic LLVM code coverage architecture
  (`ADR_0025`, draft `SWR_DOCS_0005`) and put `TSK_0027` next in
  `docs/records/TASKS.md`. That design uses freestanding Raw Profile v8 through
  portable `arch_console_write()` base64 frames and `./scripts/env.sh coverage`
  in isolated `build-cov/`.
- The project changed `docs/records/TASKS.md` sequence by dependency (`TSK_0026`
  -> `TSK_0023` -> `TSK_0022` -> `TSK_0024` -> `TSK_0025`). It also changed
  `SWR_PROC_0008` (`waitpid(0)`/`-pgid`, `kill(-pgid)`) and `SWR_IPC_0010`
  (`CAP_SYS_INTR` MMIO/DMA syscalls).
- The project recorded the platform abstraction architecture (`ADR_0024`) and
  added `RDM_0008` in `docs/records/ROADMAP.md` for future 64-bit ARM (`arm64`)
  with no 32-bit `x86`. It added `TSK_0026` (`SWR_BOOT_0004`) to isolate
  `x86-64` code behind `x86-64` HAL directories. It also changed `README.md` and
  `docs/10-product/vision.md` to show `x86-64` as the active platform.
- `AGENTS.md` added a Mermaid document rule that tells agents to include
  vertical (`flowchart TD` / `direction TB`), timeless Mermaid diagrams where
  useful to show systems and concepts.
- The project changed `TSK_0020` (`SWR_DOCS_0004`) in `docs/records/TASKS.md` to
  add Gate 1 to 3 `<sys/select.h>` tests and PMM and server object leak checks.
  It also added `TSK_0022` (TTY job control, `ISIG`, primary utilities),
  `TSK_0023` (primary `libc` Base headers), `TSK_0024` (Ring 3 `virtio-blk`
  storage), and `TSK_0025` (ACPI `MADT` SMP boot) with draft requirements
  `SWR_PROC_0008` to `0009`, `SWR_LIBC_0008`, and `SWR_IPC_0010`.
- The project examined and changed all `POSIX` text in documents, headers, code
  comments, and audit scripts to use goal-oriented terms for `POSIX.1-2024`
  (`IEEE Std 1003.1-2024` / `ISO/IEC/IEEE 9945:2026`). It removed compliance and
  certification claims, kept `POSIX` out of titles and component names, added
  IEEE trademark notices (`README.md`, `docs/00-overview/glossary.md`,
  `docs/60-verification/traceability.md`, `docs/THIRD-PARTY-NOTICES.md`), and
  recorded these rules in `AGENTS.md`.
- The project added Mermaid architecture, sequence, and state diagrams to
  `README.md`, `docs/00-overview/context.md`, and all domain architecture pages
  (`docs/30-architecture/{boot,mem,proc,ipc,sig,libc,docs}.md`). Those diagrams
  show Ring 0/Ring 3 topology, boot steps, `x86-64` memory maps, COW page
  faults, and thread states. They also show synchronous channel IPC, IRQ pulses,
  multi-server `ppoll()`, signal frames, three-layer POSIX `libc`, and
  bidirectional traceability.
- The project added follow-up task `TSK_0021` (`SWR_BOOT_0003`) to
  `docs/records/TASKS.md` for ACPI `MADT`/`SPCR` hardware discovery and IOAPIC
  ISO dispatch. That task also includes parameterized Ring 3 `ttyserv`/`rtcdrv`
  and user `OPOST` TX ownership before `TSK_0020`.
- The project changed the backlog sequence in `docs/records/TASKS.md`
  (`TSK_0012` -> `TSK_0016` -> `TSK_0019` -> `TSK_0018` -> `TSK_0017` ->
  `TSK_0020`). It also added draft requirements `SWR_LIBC_0007` (buffered
  `<stdio.h>`, `setenv`/`unsetenv`, `execvp`, primary headers) and
  `SWR_DOCS_0004` (`<sys/select.h>` and multi-subsystem load tests).
- The project removed test counts from the `README.md` Mermaid architecture
  diagram and workflow overview. That diagram stays focused on tools and
  technologies.
- The Sphinx build included root `README.md` dynamically at the top of the
  Sphinx-Needs HTML home page (`docs/index.md` through
  `config/sphinx/readme_include.py`). That build does automatic Sphinx link
  rewrites and Mermaid diagram output.
- The project changed `README.md` to show the closed-loop AI agent development
  cycle with a Mermaid flowchart. That cycle includes Blueprint and
  bidirectional Sphinx-Needs traceability, Podman/LLVM Fabricator, headless QEMU
  Testbed, and automatic Quality Gates.
- The project changed and ordered the task backlog in `docs/records/TASKS.md`
  (`TSK_0013`, `TSK_0014`, `TSK_0015`, `TSK_0012`, `TSK_0016`, `TSK_0017`,
  `TSK_0018`) with draft requirements (`SWR_MEM_0006`, `SWR_IPC_0007` to
  `SWR_IPC_0009`, `SWR_LIBC_0006`).
- The project moved all older `agent-scaffolding` documents (`docs/TASKS.md`,
  `docs/DECISIONS.md`, `docs/CONVENTIONS.md`, `docs/VISION.md`, and
  `docs/ARCHITECTURE.md`) into the Sphinx-Needs traceability model (`WDR_0003`
  to `WDR_0009`, `ADR_0004` to `ADR_0010`, `CNV_0005` to `CNV_0006`, `RDM_0004`
  to `RDM_0007`, `docs/00-overview/context.md`, and
  `docs/10-product/vision.md`). It pointed `AGENTS.md`, `README.md`, and
  `docs/skills/` to the traceability records, kept
  `docs/THIRD-PARTY-NOTICES.md`, and removed the five older files (`TSK_0008`,
  `WDR_0009`).

### Fixed

- The project repaired a multi-core futex self-deadlock in `libc/src/malloc.c`
  (`heap_lock()`) where `__atomic_exchange_n(&g_heap_lock, 2u)` took an unlocked
  mutex (`0 -> 2`) and called `FUTEX_WAIT(2)` on its own mutex. It also reserved
  `chanid 1` for PID 1 (`sysproc`) in `kernel/core/channel.c` to prevent SMP
  boot-time channel ID races.
- The project repaired process directory (`cwd`) and file creation mask
  (`umask`) persistence across `execve()` and `fork()` in kernel `pcb_t`
  (`kernel/include/kernel/sched.h`, `kernel/core/sched.c`,
  `kernel/core/proc.c`). It added `FD_OP_GETCWD`, `FD_OP_SETCWD`, and
  `FD_OP_UMASK` through `SYS_FD_OP` (`libc/include/sys/fd.h`, `libc/src/vfs.c`).
  Utilities such as `ls` operate in the shell directory after `cd` and do not
  revert to `/`, with regression tests in `tests/shtest/test_sh.c`.
- The project repaired strict priority rules in `kernel/core/sched.c`
  (`schedule()`). A queued lower-priority thread cannot preempt an active
  higher-priority thread (such as `sysproc` at priority 110 during boot) when
  its time slice expires.

### Added

- The project added TTY job control, `ISIG` (`Ctrl-C`/`Ctrl-\`), process groups,
  sessions, and Ring 3 primary utilities (`TSK_0022`, `SWR_PROC_0008`,
  `ICD_PROC_0008`, `COMP_PROC_0007`, `VER_PROC_0006`). It added `SYS_PROC_PGID`
  (`setpgid`, `getpgid`, `getpgrp`, `setsid`, `getsid`), `SYS_KILL`
  (`kill(-pgid)`, `kill(0)`, `kill(-1)`), and `waitpid(0)`/`waitpid(-pgid)`.
  `ttyserv` added `TTY_OP_GETPGRP`, `TTY_OP_SETPGRP` (`tcgetpgrp`, `tcsetpgrp`),
  and `ISIG` `VINTR`/`VQUIT` signals. Interactive `/boot/sh` added foreground
  job groups, 8 primary utilities (`mkdir`, `rm`, `cp`, `mv`, `uname`, `env`,
  `wc`, `head`), and QEMU test `tests/jobtest/test_job.c`. The project also
  divided disk storage tasks into `TSK_0024` (`SWR_IPC_0010`) and `TSK_0028`
  (`SWR_IPC_0011`).
- Ring 3 `libc` added POSIX.1-2024 Base headers and standard C utilities
  (`TSK_0023`, `SWR_LIBC_0008`, `ICD_LIBC_0006`, `COMP_LIBC_0006`,
  `VER_LIBC_0008`). Gate 2 recorded 7 compiler freestanding headers
  (`<float.h>`, `<iso646.h>`, `<stdarg.h>`, `<stdbool.h>`, `<stddef.h>`,
  `<stdint.h>`, `<stdnoreturn.h>`). `libc` added `<sys/utsname.h>` (`uname`),
  `<endian.h>` (`htobe*`/`be*toh`/`htole*`/`le*toh`), `<sched.h>` (`sched_yield`
  through `SYS_SCHED_YIELD`), `<setjmp.h>` (`setjmp`/`longjmp` in
  `libc/arch/x86-64/setjmp.S`, `sigsetjmp`/`siglongjmp`), `<sys/times.h>`
  (`times` through `SYS_PROC_TIMES`), and `<fnmatch.h>` (`fnmatch`). It also
  added `atexit`, `qsort`, `bsearch`, `getopt`, `alarm` (`SYS_ALARM`),
  `rename`/`renameat` (`VFS_OP_RENAME`), `realpath`, and QEMU test
  `tests/utilstest/test_utils.c`. That change raised Gate 1 and Gate 2 Base
  headers from 29/70 to 42/70.
- The project added the optional automatic LLVM source code coverage pipeline
  (`TSK_0027`, `SWR_DOCS_0005`, `ADR_0025`, `ICD_DOCS_0002`, `COMP_DOCS_0004`,
  `VER_DOCS_0006`). It added `-DMICROKERNEL_COVERAGE=ON` instrumentation for
  Ring 0 and Ring 3 (`kernel/`, `libc/`, `servers/`, `bin/`, `tests/`), linker
  `__llvm_prf_*` symbols, and freestanding Raw Profile v8 output through
  `arch_console_write()` (`SYS_COV_WRITE`). It also added `tests/test_runner.py
  --cov-out --wait-cov`, `tools/coverage/generate_report.py`, CTest
  `coverage.unit`, `./scripts/env.sh coverage` (`build-cov/coverage/html/
  index.html`, `lcov.info`, `summary.txt`), and `build-cov/` in `.gitignore`.
- The project isolated the `x86-64` Hardware Abstraction Layer (HAL) and added a
  parameterized platform build (`TSK_0026`, `SWR_BOOT_0004`, `ADR_0024`,
  `ICD_BOOT_0002`, `COMP_BOOT_0004`, `VER_BOOT_0003`). It moved `x86-64` kernel,
  linker, `libc` CRT/syscall/TLS/port-I/O, and Ring 3 UART/RTC hardware code
  into `x86-64` directories (`kernel/arch/x86-64/`, `libc/arch/x86-64/`,
  `servers/ttyserv/arch/x86-64/`, `servers/rtcdrv/arch/x86-64/`,
  `cmake/arch/x86-64.cmake`). It added portable `kernel/include/kernel/arch.h`
  and trapframe accessors, and configured CMake (`-DMICROKERNEL_ARCH=x86-64`),
  `scripts/env.sh`, `tests/test_runner.py`, and POSIX check gates (`--target`
  and `AArch64` relocation regexes).
- The project added `<sys/select.h>` (`select`, `pselect`, `fd_set`, `FD_*`),
  kernel zombie cleanup, and a multi-subsystem load test suite (`TSK_0020`,
  `SWR_DOCS_0004`, `ADR_0023`, `ICD_IPC_0014`, `COMP_IPC_0014`,
  `VER_DOCS_0005`). It added standalone `libc/include/sys/select.h`
  (`suseconds_t`, `struct timeval`, `FD_SETSIZE`) and `libc/src/select.c` on
  multi-server `ppoll()` with cancellation points, plus Gate 1 to Gate 3 checks
  in `posix.headers`, `posix.symbol_diff`, and `posix.cancellation`. The kernel
  added zombie process and thread stack/TCB/FPU cleanup (`proc_reap_zombie()`,
  `proc_reap_zombie_threads()`, `proc_user_stack_alloc()`), `SYS_SYS_STATS`
  (`52`), `PIPE_OP_STATS`/`VFS_OP_STATS`/`SOCK_OP_STATS` RPCs, and QEMU
  `tests/stresstest/test_stress.c`.
- The project added ACPI `MADT`/`SPCR` hardware discovery, parameterized Ring 3
  drivers, Ring 3 `OPOST`/`ECHO` TX, and interactive QEMU shell boot
  (`SWR_BOOT_0003`, `ADR_0022`, `COMP_BOOT_0003`, `VER_BOOT_0002`).
  `kernel/core/acpi.c` parses RSDP/RSDT/XSDT, `MADT` IOAPIC base and ISOs, and
  optional `SPCR`, and `kernel/core/intr.c` added ISO IOAPIC setup.
  `kernel/core/proc.c` added `spawn_image_argv()` and `init=sh` interactive boot
  mode, and `servers/ttyserv/main.c` and `servers/rtcdrv/main.c` added `-p`/`-i`
  arguments. `libc/src/tty.c` and `libc/src/fd.c` added Ring 3 16550A
  `OPOST`/`ONLCR`/`ECHO` TX dispatch through `/dev/tty`, with `./scripts/env.sh
  run` and instructions in `README.md`.
- Ring 3 added command shell `sh` and primary utilities for `POSIX.1-2024` XCU
  (`SWR_LIBC_0006`, `ADR_0021`, `COMP_LIBC_0005`, `VER_LIBC_0007`).
  `bin/sh/main.c` added `-c`, script files, interactive `isatty()` mode,
  pipelines on `pipe2`/`fork`/`dup2`/`execvp`, and redirections
  `<`/`>`/`>>`/`2>`/`2>&1`. It also added `&&`/`||`/`;`, `$VAR`/`$?`, Issue 8
  `$'...'` ANSI-C syntax, `set -o pipefail`, `read -d`, and built-in commands
  `cd`/`pwd`/`export`/`unset`/`exit`. The project added standalone
  `bin/utils/{echo,cat,ls,true,false,test}.c`, `bin` checks in format and lint
  scripts, and QEMU `tests/shtest/test_sh.c`.
- Ring 3 added the `AF_UNIX` local sockets server and POSIX.1-2024 `accept4`
  (`SWR_IPC_0009`, `ADR_0020`, `ICD_IPC_0012` to `0013`, `COMP_IPC_0012` to
  `0013`, `VER_IPC_0007`). `servers/sockserv/main.c` (`/dev/sock`) gives
  `AF_UNIX` `SOCK_STREAM` and `SOCK_DGRAM` sockets with deferred synchronous
  `accept`/`send`/`recv`/`ppoll` queues, and `kernel/core/proc.c` added
  `FD_KIND_SOCK` close pulses. Ring 3 added `<sys/socket.h>`, `<sys/un.h>`,
  async-signal-safe `libc/src/socket.c` (`socket`, `socketpair`, `bind`,
  `listen`, `accept`, `accept4` with `SOCK_CLOEXEC`/`SOCK_NONBLOCK`, `connect`,
  `send`, `recv`, `sendto`, `recvfrom`, `shutdown`, `getsockname`,
  `getpeername`, `getsockopt`, `setsockopt`), multi-server `ppoll()` dispatch in
  `libc/src/fd.c`, and QEMU `tests/socktest/test_sock.c`.
- Ring 3 `libc` added buffered POSIX.1-2024 `<stdio.h>`, environment functions,
  `execvp`, and primary C17/POSIX headers (`SWR_LIBC_0007`, `ADR_0019`,
  `ICD_LIBC_0005`, `COMP_LIBC_0004`, `VER_LIBC_0006`). It added standalone
  `<ctype.h>`, `<assert.h>`, `<inttypes.h>`, `<strings.h>`, and `<limits.h>`
  with C17 and POSIX runtime limits. It also added buffered `FILE` streams
  (`fopen`, `fdopen`, `fclose`, `fread`, `fwrite`, `fgets`, `fgetc`, `ungetc`,
  `fseeko`, `ftello`, `fileno`, `setvbuf`, `vsnprintf`, `vfprintf`, `perror`),
  `setenv`/`unsetenv`, `execv`/`execvp` with `/boot/` `bootfs` lookup,
  `strdup`/`strndup`/`strstr`/`strrchr`/`memchr`/`strtok_r`/`strerror`, and QEMU
  `tests/stdiotest/test_stdio.c`.
- Ring 3 added the serial TTY server and multi-server `ppoll()` (`SWR_IPC_0008`,
  `ADR_0018`, `ICD_IPC_0010` to `0011`, `COMP_IPC_0010` to `0011`,
  `VER_IPC_0006`). `servers/ttyserv/main.c` (`/dev/tty`) uses COM1 IRQ 4 IOAPIC
  pulses with canonical (`ICANON`, `VERASE`, `VKILL`, `ICRNL`, `VEOF`) and raw
  (`VMIN`) line discipline. Ring 3 added standalone `<termios.h>`, `isatty`,
  async-signal-safe `libc/src/tty.c` (`tcgetattr`, `tcsetattr`, `tcflush`,
  `tcdrain`, `tcflow`, `tcsendbreak`, `cf*speed`), multi-server `ppoll()`
  dispatch in `libc/src/fd.c`, and QEMU `tests/ttytest/test_tty.c`.
- The project added option-gated POSIX.1-2024 memory extensions (`SWR_MEM_0005`,
  `ADR_0017`, `COMP_MEM_0005`, `VER_MEM_0004`). `libc/include/sys/_posix_opts.h`
  added `_POSIX_SHARED_MEMORY_OBJECTS`, `_POSIX_MEMLOCK`, and
  `_POSIX_MEMLOCK_RANGE` (`202405L`). The kernel added shared-frame
  `MAP_SHARED`, `SYS_SHM_OP`, `SYS_SHM_MAP`, `FD_KIND_SHM`
  (`kernel/core/shm.c`), `VMM_SHARED`, `VMM_LOCKED`, and `SYS_VM_MLOCK`
  (`kernel/core/vmm.c`). `libc/src/mman.c` added `shm_open`, `shm_unlink`,
  `mlock`, `munlock`, `mlockall`, and `munlockall`, `libc/src/vfs.c` added
  `ftruncate`/`fstat` for SHM, and `tests/shmtest/test_shm.c` added QEMU tests.
- Ring 3 added the VFS server (`SWR_IPC_0007`, `ADR_0016`, `ICD_IPC_0007` to
  `0009`, `COMP_IPC_0008` to `0009`, `VER_IPC_0005`). `servers/vfsserv/main.c`
  (`/dev/vfs`) gives read-only `boot.tar` at `/boot` and writable dynamic
  `tmpfs` at `/` and `/tmp`, and `kernel/core/proc.c` added read-only
  `BOOTFS_USER_VA` maps and `FD_KIND_VFS` close pulses. Ring 3 added
  `<sys/stat.h>`, `<dirent.h>`, `libc/src/vfs.c` (`open`, `openat`, `creat`,
  `lseek`, `ftruncate`, `stat`, `fstat`, `lstat`, `fstatat`, `mkdir`, `mkdirat`,
  `unlink`, `unlinkat`, `rmdir`, `chdir`, `fchdir`, `getcwd`, `umask`, `access`,
  `opendir`, `fdopendir`, `readdir`, `rewinddir`, `closedir`, `dirfd`), and QEMU
  `tests/vfstest/test_vfs.c`.
- Ring 3 `libc` added a thread-safe `mmap`/`munmap` heap allocator
  (`SWR_MEM_0006`, `ADR_0015`, `COMP_MEM_0004`, `VER_MEM_0003`).
  `libc/src/malloc.c` replaced the static 1 MiB linear arena in
  `libc/src/stdlib.c` with a `SYS_FUTEX` mutex and 64 KiB slabs with full-slab
  `munmap` release. It also added isolated `mmap`/`munmap` calls for allocations
  >= 32 KiB, local `realloc` growth and division, POSIX.1-2024 `errno`-safe
  `free`, and QEMU `tests/heaptest/test_heap.c`.
- The project added the full 4-gate POSIX.1-2024 compatibility test harness
  (`SWR_DOCS_0003`, `COMP_DOCS_0003`, `VER_DOCS_0004`). It added CTest Gate 2
  `posix.symbol_diff` (`tests/posix/test_symbol_diff.py` compares Clang JSON AST
  declarations and `llvm-nm` `libc.a` exports with
  `tests/posix/issue8-manifest.tsv`) and Gate 3b `posix.cancellation`
  (`tests/posix/test_cancellation.py` examines the XSH 2.9.5 cancellation call
  graph). It also added `realloc*`, `<stdio.h>` stream locks, and mutex locks to
  `posix.async_signal_safe` unpermitted callees, and put call graph and manifest
  helpers in `tools/posix/audit_lib.py`.
- Ring 3 `libc` added POSIX.1-2024 Base library functions and C17 headers
  (`SWR_LIBC_0005`, `ADR_0014`). This change added kernel `SYS_GETENTROPY`
  (`48`) mixer (`kernel/core/entropy.c`), `getentropy` (`GETENTROPY_MAX = 256`),
  `strlcpy`, `strlcat`, `realloc`, `reallocarray`, `_Exit`, `getenv`, and
  `secure_getenv`. It also added `<uchar.h>` UTF-16/UTF-32 conversions
  (`libc/src/uchar.c`), standalone `<stdatomic.h>`/`<stdalign.h>` checks, and
  QEMU `tests/libctest/test_libc_issue8.c`.
- Ring 3 `libc` added POSIX.1-2024 Base thread cancellation points and recursive
  `<stdio.h>` stream mutexes (`SWR_LIBC_0004`, `ADR_0013`). It added
  `pthread_cancel`, `pthread_setcancelstate`, `pthread_setcanceltype`,
  `pthread_testcancel`, `pthread_cleanup_push`/`pop`, and internal
  `LIBC_SIGCANCEL` wakeup across `pthread_cond_wait`, `read`, `write`, `close`,
  `ppoll`, `sem_wait`, `clock_nanosleep`, `waitpid`, `aio_suspend`, and
  `pthread_join`. It also added `FILE` (`stdin`/`stdout`/`stderr`), `flockfile`,
  `ftrylockfile`, `funlockfile`, `fprintf`, `fputs`, `fputc`,
  `putchar_unlocked`, `fflush`, and QEMU `tests/canceltest`.
- Ring 3 `libc` added POSIX.1-2024 Base asynchronous I/O (`SWR_IPC_0005`,
  `ADR_0012`). It added `<aio.h>`, `O_SYNC`/`O_DSYNC` in `<fcntl.h>`, and the
  Ring 3 worker-thread engine (`libc/src/aio.c`) with `aio_read`, `aio_write`,
  `aio_fsync`, `aio_cancel`, `lio_listio`, and `SIGEV_SIGNAL`. It also added
  async-signal-safe `aio_error`/`aio_return`/`aio_suspend`, QEMU
  `tests/aiotest`, and CTest header and safety checks.
- The project added POSIX.1-2024 Base `fork`, `execve`, `pipe2`, `dup3`,
  `fcntl`, `poll`, `ppoll`, and `sigpending` (`TSK_0007`, `SWR_PROC_0004`,
  `SWR_IPC_0004`, `ADR_0011`). The kernel added syscalls `SYS_PROC_FORK` (`42`),
  `SYS_PROC_EXECVE` (`43`), `SYS_PROC_GETPID` (`44`), `SYS_PROC_GETPPID` (`45`),
  `SYS_FD_OP` (`46`), `SYS_SIGPENDING` (`47`), and process FD metadata with
  `PULSE_CODE_FD_CLOSE` cleanup. Ring 3 added `servers/pipeserv` (`/dev/pipe`),
  `<fcntl.h>`, `<poll.h>`, async-signal-safe `libc/src/fd.c`, QEMU
  `tests/forkpipetest`/`exechelper`, and CTest checks.
- The project added POSIX.1-2024 Base `<pthread.h>`, `<semaphore.h>`, and
  hardware `x86-64` `FS.base` TLS (`TSK_0006`, `SWR_PROC_0005`, `ADR-19`). The
  kernel added syscalls `SYS_THREAD_SET_FSBASE` (`39`), `SYS_THREAD_EXIT`
  (`40`), and `SYS_FUTEX` (`41`). Ring 3 `libc` added O(1) TLS `errno`, mutexes,
  `pthread_cond_clockwait`, barriers, spinlocks, rwlocks, TSD slots,
  async-signal-safe `sem_post`, QEMU `tests/pthreadtest`, and CTest checks.
- The project added POSIX.1-2024 Base monotonic and realtime clocks and interval
  timers (`TSK_0005`, `SWR_PROC_0006`, `ADR-18`). It added syscalls `30` to
  `38`, `kernel/core/time.c`, `<time.h>`, async-signal-safe `libc/src/time.c`,
  `sleep()` on `clock_nanosleep`, QEMU `tests/timetest`, and
  `posix.headers`/`posix.async_signal_safe` checks.
- The project added the unified pre-commit quality gate (`tools/check_ste.py`,
  `scripts/build-agent.sh`, and `scripts/install-hooks.sh`, `ADR-17`). That gate
  runs full-repo `clang-format`, `docs-traceability-setup` `check_text.py --root
  .`, optional `ste-writing-skill`, build, QEMU tests, `clang-tidy`, and CTest
  before each commit.
- The kernel added Milestone 6 (`TSK_0004`) hardware interrupt, port I/O, and
  multi-buffer IPC syscalls. Those syscalls include `SYS_INTR_ATTACH_EVENT`
  (`11`), `SYS_INTR_UNMASK` (`12`), `SYS_IOPL_SET` (`25`, `CAP_SYS_INTR`-gated),
  `SYS_MSG_READV` (`8`), and `SYS_MSG_WRITEV` (`9`) with IOAPIC dispatch
  (`kernel/core/intr.c`) and pre-allocated IRQ IPC pulses.
- Ring 3 added `<sys/intr.h>` (`AttachIntrEvent`, `IntrUnmask`, `IOPLSet`,
  `port_in*`/`port_out*`) and `ReadMsgV`/`WriteMsgV`/`ipc_iov_t` in
  `<sys/ipc.h>`. It also added the Ring 3 MC146818 CMOS RTC driver
  (`servers/rtcdrv`, `/dev/rtc`) and unprivileged client test (`tests/drvtest`).
- The kernel added Milestone 5 (`TSK_0002`) process and memory syscalls:
  `SYS_PROC_CREATE`, `SYS_PROC_WAIT` (`28`), `SYS_VM_MAP`, `SYS_VM_UNMAP`,
  `SYS_VM_CLONE_COW`, and `SYS_VM_PROTECT` (`29`). This change added PMM frame
  counts, Ring 3 `#PF` COW page-fault service, and user PML4 release on child
  reap.
- Ring 3 added POSIX.1-2024 `<sys/mman.h>` (`mmap`, `munmap`, `mprotect`,
  `msync`) and `<sys/wait.h>` (async-signal-safe `wait`, `waitpid`, `W*`
  macros). It also added native `<sys/proc.h>` and `<sys/vm.h>` headers and
  `libc` wrappers.
- The project added automatic Milestone 5 tests (`tests/proctest/main.c` and
  `child.c`) that operate at the same time as Milestones 1 to 4 in QEMU. It also
  added `<sys/mman.h>` and `<sys/wait.h>` checks in `posix.headers` and
  `wait`/`waitpid` checks in `posix.async_signal_safe`.
- Ring 3 added POSIX.1-2024 `<signal.h>` (`libc/include/signal.h`) and
  async-signal-safe `libc/src/signal.c` (`sigaction`, `sigprocmask`,
  `pthread_sigmask`, `kill`, `pthread_kill`, `raise`, `signal`, and `sigset_t`
  helpers). The kernel added `SYS_SIGPROCMASK` (`27`) and kept and loaded
  `sig_frame_t.saved_mask` across `SYS_SIGRETURN`.
- The project added Gate 3 CTest `posix.async_signal_safe`
  (`tests/posix/test_async_signal_safe.py`) that examines
  `sysroot/usr/lib/libc.a` with `llvm-objdump -dr`. It also added `<signal.h>`
  standalone checks in `posix.headers` and QEMU runtime checks in
  `tests/sigtest/main.c`.
- The project added two-layer bidirectional code and POSIX.1-2024 traceability.
  This change added `:posix:` fields and a status matrix in
  `docs/60-verification/traceability.md`, plus bidirectional `ICD_`/`COMP_`/
  `VER_` checks in `config/sphinx/need_tag_check.py`. It also added `WDR_0002`,
  `ICD_`/`COMP_` tags across `kernel/`, `libc/`, `servers/`, and traceability
  tools, and rules in `AGENTS.md`.
- Ring 3 `libc` added `<errno.h>` and lock-free TID-indexed thread-local `errno`
  (`libc/src/errno.c`) with the target POSIX.1-2024 `E*` constants in
  `libc/include/sys/errno.h`.
- The project added the standalone POSIX.1-2024 header compilation and namespace
  hygiene CTest gate (`posix.headers` in `tests/posix/test_headers.py`) and
  multithreaded `errno` tests in `tests/sigtest/main.c`.
- The project added POSIX.1-2024 (Issue 8) Base and option-group software
  requirements across `LIBC`, `SIG`, `MEM`, `PROC`, `IPC`, and `DOCS`. Those
  requirements include canonical `9799919799` specification URLs, `ADR_0003`,
  `CNV_0004`, and `TSK_0003`.
- The project added traceability domains (`BOOT`, `MEM`, `PROC`, `IPC`, `SIG`,
  `LIBC`, and `DOCS`) across all Sphinx-Needs layers. It also added `BDR_0002`,
  `BDR_0003` (POSIX.1-2024 Base compatibility target), `ADR_0002`, and
  `microkernel` task and roadmap records.
- The project added the docs-as-code traceability model with the
  `docs-traceability-setup` agent skill 0.1.0. The configuration is in
  `.docs-traceability-setup.yml`.
- The project added Sphinx documents in `docs/` with MyST-Parser and
  Sphinx-Needs. CMake compiles the documents with warnings as errors, and CTest
  does unit tests, HTML build, JSON export, and model checks.
- The project added traceability example items for the `POWER` domain, decision
  records, and project records in `docs/records/`.
- The project added `.editorconfig` with file header notice lines and the Python
  dependency manifest `requirements.txt`.

### Changed

- `CMakeLists.txt` added `${CMAKE_SOURCE_DIR}/kernel` to `kernel.elf` include
  directories and replaced all parent-relative `../arch/x86_64/` includes with
  `<arch/x86_64/...>` across the kernel.
- `scripts/install-hooks.sh` changed `.git/hooks/pre-commit` to do full CTest
  (`traceability.unit`, `docs.html`, `docs.needs`, `docs.audit`,
  `posix.headers`, `posix.async_signal_safe`) with new `build/docs/doctrees`.
- `docs/00-overview/glossary.md` added entries for Ring 0, Ring 3, syscalls,
  PCB/TCB, IPC, PMM/VMM, PML4, SMEP/SMAP, COW, `bootfs`, sysroot, and
  async-signal-safety.
- `docs/TASKS.md` and `docs/records/TASKS.md` added open tasks (`TSK_0004` to
  `TSK_0007`) for Milestone 6 and the next POSIX.1-2024 Base components. The
  project also archived completed `RDM_0001` into `docs/records/HISTORY.md`.
- `README.md` added a user-space function table, active user-space examples, and
  an overview of bidirectional Sphinx-Needs traceability. `AGENTS.md` added a
  rule that tells agents to keep the `README.md` function summary accurate.
- `README.md` added the POSIX.1-2024 (Issue 8) Base compatibility target, CTest
  commands, and links to `BDR_0003`, `ADR_0003`, and the traceability matrix.
- The project aligned `.clang-format` (`ColumnLimit: 80`) with `.editorconfig`
  and added `.editorconfig` exemptions for `LICENSE.md` and
  `docs/skills/*/references/*`. It changed all C/H, CMake, shell, and Python
  files to Doxygen headers and wrapped documents. As a result, full-repo
  `check_text.py --root .` completes with no errors.
- `AGENTS.md`, `WDR_0002`, and `CNV_0002` made `.editorconfig` and
  `docs-traceability-setup` `check_text.py` checks (line width, greedy prose
  format, and Doxygen file headers) mandatory, and `AGENTS.md` wrapped to 80
  columns.
- `.docs-traceability-setup.yml` changed `authoring.modal_verb` from `shall` to
  `must`. The project changed all requirements in `docs/20-system/` with
  `ste-writing-skill`, expanded `technical_terms.txt` and `allowed_phrases.txt`,
  and recorded STE rules in `AGENTS.md`, `WDR_0002`, and `CNV_0002`.
- The project changed in-code `VER_` tags in `tests/test_runner.py`,
  `tools/traceability/check_needs_audit.py`, and `tests/traceability/` from
  `VER_POWER_*` to `BOOT`, `MEM`, `PROC`, `IPC`, `SIG`, `LIBC`, and `DOCS`
  verification items.
- The root `CMakeLists.txt` compiles the documents with `add_subdirectory(docs)`
  and activates CTest.
- The build container adds the `python3-venv` and `python3-pip` packages for the
  document venv.
- The headless QEMU test harness `tests/test_runner.py` has the `VER_POWER_0005`
  traceability tag.

### Removed

- The project removed the `POWER` placeholder domain documents
  (`docs/*/power.md`) from the traceability model.

### Fixed

- The kernel repaired the `schedule()` loop in `kernel/core/sched.c` to activate
  interrupts (`sti; hlt; cli`) and poll `pick_next()` again. It also removes
  woken self-threads correctly and prevents recursive `sched_tick()` preemption
  when all threads block.
- `pmm_init()` reserved Multiboot2 boot modules (`bootfs`). Dynamic frame
  allocations do not overwrite the boot archive that `ProcCreate` uses.
- `ISR_STUB` in `kernel/arch/x86_64/isr.S` removed all 16 bytes (`vec` and
  `err`) before `iretq` on error-code CPU faults such as recoverable `#PF` COW
  page faults.
- `sys_thread_reset` aligned secondary Ring 3 thread entry stacks to obey the
  System V AMD64 `RSP % 16 == 8` C function entry rule. That change prevents
  `#GP` faults on SSE `movaps` instructions in new worker threads.

### Added

- The project added the scaffold from the `agent-scaffolding` agent skill 0.2.0.
  The configuration is in `.agent-scaffolding.yml`.
- The project added the MIT License in `LICENSE.md`, with copyright headers and
  SPDX identifiers in the source files.
- The project added governance and state documents: `AGENTS.md`,
  `docs/VISION.md`, `docs/DECISIONS.md`, `docs/CONVENTIONS.md`,
  `docs/THIRD-PARTY-NOTICES.md`, and this changelog.
- The project added agent skills in `docs/skills/`, with the `Conventional
  Commits`, `SemVer`, and `Agent Skills` specifications.
- The project added containerized development environment wrapper
  `scripts/enter-dev.sh`, plus build and format agent scripts with their agent
  definitions in `docs/agents/`.
- The project added Clang tool configurations `.clang-format` and `.clang-tidy`,
  with tests in the build container.

### Changed

- The task plan moved from `TASKS.md` at the repository root to `docs/TASKS.md`.
- The test harness and test executables moved to `tests/`:
  `tests/test_runner.py`, `tests/ipccli/`, and `tests/sigtest/`.
