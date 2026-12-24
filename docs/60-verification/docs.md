# Verification — DOCS

Domain `DOCS`: Verification items for the traceability model check and source
marker scanner.

```{ver} Test of traceability model check in CTest
:id: VER_DOCS_0001
:status: active
:tags: integration
:verifies: SYS_DOCS_0001, SWR_DOCS_0001

CTest `docs.audit` starts `tools/traceability/check_needs_audit.py` on the
exported `needs.json` model ({need}`SYS_DOCS_0001`, {need}`SWR_DOCS_0001`).
```

```{ver} Test of model check rules with unit tests
:id: VER_DOCS_0002
:status: active
:tags: unit
:verifies: SWR_DOCS_0001

`CheckNeedsAuditTests` in `tests/traceability/test_check_needs_audit.py` does
unit tests of the model check rules ({need}`SWR_DOCS_0001`).
```

```{ver} Test of bidirectional marker scanner and coverage rules
:id: VER_DOCS_0003
:status: active
:tags: unit
:verifies: SWR_DOCS_0002

`TagScanTests` in `tests/traceability/test_tag_scan.py` makes sure that the
scanner parses comment-anchored markers across the repository. It also makes
sure that the scanner finds active `ICD_`, `COMP_`, and `VER_` items that have
no code markers ({need}`SWR_DOCS_0002`).
```

```{ver} Test of four POSIX.1-2024 compatibility checks in CTest
:id: VER_DOCS_0004
:status: active
:tags: integration
:verifies: SWR_DOCS_0003

CTest `posix.headers`, `posix.symbol_diff`, `posix.async_signal_safe`, and
`posix.cancellation` do checks across `sysroot` and `libc.a`. The QEMU test
harness also does runtime tests ({need}`SWR_DOCS_0003`).
```

```{ver} Test of select, pselect, and resource-load cycles in QEMU
:id: VER_DOCS_0005
:status: active
:tags: integration
:verifies: SWR_DOCS_0004

`tests/stresstest/test_stress.c` does a check of `<sys/select.h>` (`select`,
`pselect`, multi-server FDs, and atomic `sigmask` `EINTR`). It also makes sure
that PMM frame, FD, SHM, pipe, VFS, and socket counts stay equal across load
cycles. CTest compatibility gates 1 to 3 compile `<sys/select.h>` and do a check
of its symbols and cancellation points ({need}`SWR_DOCS_0004`).
```

```{ver} Test of framed LLVM coverage decode and report workflow
:id: VER_DOCS_0006
:status: active
:tags: unit
:verifies: SWR_DOCS_0005

CTest `coverage.unit` (`tests/coverage/test_generate_report.py`) makes sure that
the coverage tool parses base64 frames, reads magic bytes, finds ELF
`__llvm_covmap` sections, and starts `llvm-cov`. During `./scripts/env.sh
coverage`, `tests/test_runner.py --cov-out --wait-cov` collects Ring 0 and Ring
3 coverage data ({need}`SWR_DOCS_0005`).
```

```{ver} Test of microkernel Ring 0 boundary allowlist in CTest
:id: VER_DOCS_0007
:status: active
:tags: unit
:verifies: SWR_DOCS_0006

CTest `arch.microkernel_boundary` (`tests/arch/test_microkernel_boundary.py`)
makes sure that all `kernel/core/*.c` modules, `SYS_*` syscalls, and `struct
__k_fd_entry` fields agree with `tests/arch/microkernel_allowlist.json` and
connect to accepted ADRs ({need}`SWR_DOCS_0006`).
```

```{ver} Test of strict architecture folder isolation in CTest
:id: VER_DOCS_0008
:status: active
:tags: unit
:verifies: SWR_BOOT_0011

CTest `arch.microkernel_boundary` (`tests/arch/test_microkernel_boundary.py`)
scans all C, header, and assembly files in `kernel/`, `libc/`, `servers/`,
`bin/`, and `tests/`. The test fails if any file outside `arch/` contains an
architecture `#ifdef` block ({need}`SWR_BOOT_0011`).
```

```{ver} Test of exportable manual structure and utility page template
:id: VER_DOCS_0009
:status: active
:tags: unit
:verifies: SWR_DOCS_0007

CTest `traceability.unit` (`tests/traceability/test_manual_docs.py`) verifies
that `docs/manual/` contains no `TSK_` or `RDM_` planning IDs. It checks that
every utility and built-in page includes the 9 required headings in order and
appears in its section `index.md`. It also checks that documented utility
options and environment variables match each utility C source file. CTest
`docs.manual` builds the standalone HTML manual with Sphinx `-W`
({need}`SWR_DOCS_0007`).
```

```{ver} Test of Lean 4 formal workspace build and hybrid SWR traceability rules
:id: VER_DOCS_0010
:status: active
:tags: unit
:verifies: SWR_DOCS_0008

CTest targets in `build/formal/` (`formal.build`, `formal.needs`,
`formal.no_sorry`, `formal.source_clean`, `formal.coverage`, and `formal.unit`)
run `lake build`, `formal/ExportCoverage.lean`, `tools/formal/check_formal.py`,
and `tests/formal/test_check_formal.py`. Unit tests in
`tests/traceability/test_tag_scan.py` and
`tests/traceability/test_check_needs_audit.py` verify `.lean` markers,
`*Proof.lean` proof file detection, in-code `SWR_` tags, and `formal` method
tags ({need}`SWR_DOCS_0008`).
```

```{ver} Test of fail-closed LLVM IR lifter rejections and valid extraction
:id: VER_DOCS_0011
:status: active
:tags: unit
:verifies: SWR_DOCS_0009

CTest `formal.llvm_lean_fail_closed` (`tools/formal/check_formal.py`) runs
`build/formal/llvm-lean` on unsupported LLVM IR inputs. The cases cover floats,
poison flags, variable shifts, non-volatile or unaligned loads and stores,
unknown inline assembly, calls, and module globals. Each invalid input must exit
non-zero without writing an output file ({need}`SWR_DOCS_0009`).
```

```{ver} Test of Doxygen link maps and AIR app hyperlinks
:id: VER_DOCS_0012
:status: active
:tags: unit
:verifies: SWR_DOCS_0010

`DoxygenTagfileTests` in `tests/traceability/test_doxygen_tagfile.py` tests the
Doxygen tagfile link map. `SourceLinksTests` and `NeedsLinksTests` in
`tests/traceability/test_source_links.py` test source-link rewriting and
needs-link export. CTest `docs.doxygen` builds Doxygen HTML, CTest
`docs.doxygen.links` writes `doxygen-links.json`, and CTest `docs.html`,
`docs.needs`, and `docs.audit` use that fixture ({need}`SWR_DOCS_0010`).
```
