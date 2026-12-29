# Verification Coverage Tests and Reports

This document explains every automated coverage test and report in
`microkernel`. It shows what each suite measures, how it gathers its data, what
causes a hard failure, and where it writes its reports.

## Coverage Suite Overview

Four automated coverage systems verify different layers of the project. Each
system separates **hard-fail consistency invariants** (which stop CTest
immediately) from **incremental coverage metrics** (which track progress across
work-in-progress targets).

| Suite | Entry Point | Report Output |
| --- | --- | --- |
| Formal | `formal.coverage` | `build/formal/formal-coverage.txt` |
| POSIX diff | `posix.symbol_diff` | `build/<arch>/posix-symbol-diff.txt` |
| LLVM C | `env.sh coverage` | `build/<arch>-cov/coverage/summary.txt` |
| Traceability | `docs.audit` | `docs/60-verification/traceability.md` |

```mermaid
flowchart LR
    TSV["Manifest TSVs<br/>arm64, usb, issue8"]
    LEAN["Lean 4 Environment<br/>ExportCoverage.lean"]
    CFILES["Production C Tree<br/>kernel, servers, libc, bin"]
    VECS["Formal Vector Headers<br/>build/formal/vectors/"]
    FCOV["formal.coverage<br/>build/formal/formal-coverage.txt"]

    SYSROOT["Sysroot Headers + libc.a<br/>clang AST + llvm-nm"]
    BOOTTAR["bin/CMakeLists.txt + boot.tar"]
    PDIFF["posix.symbol_diff<br/>build/{arch}/posix-symbol-diff.txt"]

    QEMU["Headless QEMU Coverage Run<br/>kernel-test.elf + Ring 3 .profraw"]
    LCOV["generate_report.py<br/>build/{arch}-cov/coverage/"]

    NEEDS["Sphinx-Needs + tag_scan.py<br/>build/formal/needs.json"]
    TRACE["docs.needs + docs.audit<br/>traceability.md + code-trace.md"]

    TSV --> FCOV
    LEAN --> FCOV
    CFILES --> FCOV
    VECS --> FCOV
    LCOV -.->|"optional C line/branch %"| FCOV

    TSV --> PDIFF
    SYSROOT --> PDIFF
    BOOTTAR --> PDIFF

    QEMU --> LCOV

    NEEDS --> TRACE
    NEEDS --> FCOV
```

## 1. Formal Verification Coverage (`formal.coverage`)

CTest `formal.coverage` (`formal/CMakeLists.txt`) measures coverage across all
six boundaries of the Lean 4 verification pipeline.

### What It Measures

1. **Manifest to Canonical Spec (`.tsv` -> `formal/Canonical/`):** Counts how
   many rows in the three repository manifests carry `-- manifest::` bindings in
   `formal/Canonical/**/*.lean`:
   - `docs/skills/arm64-bcm2711-hw/references/arm64-bcm2711-manifest.tsv`
   - `docs/skills/usb-device-host/references/usb-manifest.tsv`
   - `tests/posix/issue8-manifest.tsv`
2. **Canonical and Design Spec to Proof (`Canonical/` & `*Spec.lean` ->
   `*Proof.lean`):** Measures how many `Prop`-valued predicates in `Canonical.*`
   and `Design.*Spec` are proved in theorem conclusions in `Design.*Proof` or
   `Design.*IRProof`. Hardware preconditions appearing only in theorem
   hypotheses are tracked separately under `assumed_canonical_predicates`.
3. **Production C Codebase to Design Modules (`kernel/`, `servers/`, `libc/`,
   `bin/` -> `formal/Design/`):** Counts production `.c` files across all four
   trees and maps mirrored Lean modules for `Spec`, `Model`, `Proof`, `IRProof`,
   and `ExportVectors`.
4. **Design Model to Lifted LLVM IR (`*Model.lean` -> `Extracted/` ->
   `*IRProof.lean`):** Measures how many model functions appear in proof or IR
   proof theorem types and how many lifted `Extracted.*` functions have IR
   equivalence theorems.
5. **Exported Vectors to QEMU Tests (`*ExportVectors.lean` -> `tests/`):**
   Counts differential vectors (`*_VECTOR_COUNT`) and Lean `Common.MemEvent`
   replay events (`*_LEAN_TRACE_COUNT`) and lists the `tests/` files that
   include each header.
6. **Hybrid `SWR_` and LLVM C Coverage Cross-Reference:** Counts formal `SWR_`
   items exported in `build/formal/needs.json` and merges line and branch
   percentages when `build/<arch>-cov/coverage/summary.txt` is present.

### How It Gathers Data

- **Lean 4 Environment Inspector (`formal/ExportCoverage.lean`):** Runs during
  `./scripts/env.sh formal` after `lake build`. It loads the compiled
  `Canonical`, `Extracted`, and `Design` `.olean` libraries through
  `Lean.importModules`. It walks every user declaration in `Lean.Environment`
  and expands `Canonical.*` and `Design.*Spec` definitions transitively from
  theorem conclusions. It records hypothesis-only preconditions separately and
  writes `build/formal/coverage-lean.json`. This avoids regex parsing of Lean
  syntax.
- **CMake Metadata (`formal/cmake/FormalHelpers.cmake`):** Writes all registered
  `formal_add_llvm_lift` and `formal_add_vector_export` entries into
  `build/formal/formal-meta.json` at configure time.
- **Coverage Validator (`tools/formal/check_formal.py coverage`):** Combines
  `coverage-lean.json`, `formal-meta.json`, `build/formal/needs.json`, the three
  `.tsv` manifests, `formal/`, `tests/`, and optional `llvm-cov` summaries, then
  writes `build/formal/formal-coverage.txt`.

### Hard-Fail Checks vs. Incremental Metrics

CTest `formal.coverage` fails immediately if any invariant breaks:

- Any configured repository `.tsv` manifest is missing on disk.
- A `-- manifest::` annotation in `formal/Canonical/` is malformed or names a
  row absent from all three `.tsv` manifests.
- `coverage-lean.json` has missing fields, breaks any subset invariant, or
  places a predicate in both `proved_canonical_predicates` and
  `assumed_canonical_predicates`.
- A registered `formal_add_llvm_lift` source file is missing, produces zero
  lifted functions in `Extracted.*`, or has zero theorems in its
  `Design.*IRProof` module.
- A registered `formal_add_vector_export` header is missing from
  `build/formal/vectors/` or is orphaned (no file under `tests/` includes it).

`formal.coverage` reports uncovered manifest rows, unmodeled C files, unproved
spec predicates, and unproved extracted functions as incremental metrics in
`build/formal/formal-coverage.txt`.

### Report Format and Location

`build/formal/formal-coverage.txt` uses plain `key: value` summary lines
followed by six sections:

- `## Design Module Matrix` (one line per mirrored C module with `Spec`,
  `Model`, `Proof`, `IRProof`, `Vectors`, and `LLVM_Cov` status)
- `## Assumed Hardware Preconditions`
- `## Unproved Canonical and Design Spec Predicates`
- `## Unproved Extracted LLVM IR Functions`
- `## Manifest Coverage by Group` (per-manifest subsystem breakdown)
- `## Covered Manifest Rows`

Supporting JSON artifacts live at `build/formal/coverage-lean.json` and
`build/formal/formal-meta.json`. Unit tests in
`tests/formal/test_check_formal.py` (`formal.unit`) verify both report contents
and every hard-fail check.

## 2. POSIX.1-2024 Symbol and Utility Coverage (`posix.symbol_diff`)

CTest `posix.symbol_diff` (`tests/posix/CMakeLists.txt`) tracks progress toward
compatibility with interfaces from POSIX.1-2024 (IEEE Std 1003.1-2024 /
ISO/IEC/IEEE 9945:2026) and enforces strict header and `libc.a` symbol hygiene.
This project does not claim certification or full compliance ({need}`BDR_0003`).
POSIX® is a registered trademark of the Institute of Electrical and Electronic
Engineers, Inc.

### What It Measures

- **Base headers (`headers_base_implemented`):** Count of
  `IMPLEMENTED_POSIX_HEADERS` present in the `BASE`/`CX`/`OB` manifest set.
- **Base interfaces (`interfaces_base_implemented`):** Count of `BASE`/`CX`/`OB`
  interfaces provided by `libc.a` global exports or header `#define` macros.
- **Base utilities (`utilities_base_implemented`):** Count of `BASE`/`CX`/`OB`
  utilities built by `bin/CMakeLists.txt` or implemented as `sh` built-ins.
- **Option groups and internal exports:** Active `_POSIX_*` / `_XOPEN_*` option
  groups in `<unistd.h>` and reserved `__*` internal symbols in `libc.a`.

### How It Gathers Data

`tests/posix/test_symbol_diff.py` and `tools/posix/audit_lib.py` gather five
live inputs during each `x86-64` and `arm64` CTest run:

1. **Manifest:** Parses `tests/posix/issue8-manifest.tsv` into baseline header,
   interface, and utility sets.
2. **Header AST:** Runs `clang -Xclang -ast-dump=json` on every header in
   `IMPLEMENTED_POSIX_HEADERS` under strict `_POSIX_C_SOURCE=202405L` to extract
   declared C symbols (`header_ast_declarations`) and `#define` macros.
3. **Compiled `libc.a`:** Runs `llvm-nm` on
   `build/<arch>/sysroot/usr/lib/libc.a` to list all defined global symbols.
4. **Ring 3 utilities:** Parses `bin/CMakeLists.txt` for built utilities and
   combines them with `SH_BUILTIN_UTILITIES`.
5. **Boot archive (`boot.tar`):** Inspects `build/<arch>/boot.tar` members to
   verify every built utility is packed and no stray `LC_*` files appear.

### Hard-Fail Checks vs. Incremental Metrics

CTest `posix.symbol_diff` fails immediately if:

- Any non-standard, non-reserved symbol leaks into strict
  `_POSIX_C_SOURCE=202405L` header ASTs or `libc.a` exports (outside explicit
  allowlists).
- An option-group symbol is exposed without its feature macro enabled in
  `<unistd.h>`.
- A POSIX symbol declared in a header is missing a definition in `libc.a`.
- A utility in `bin/CMakeLists.txt` is missing from `boot.tar` or is absent from
  both the manifest and `NON_POSIX_EXTENSION_UTILITIES`.

Missing manifest entries appear under `## Missing BASE/CX/OB Headers`, `##
Missing BASE/CX/OB Interfaces`, and `## Missing BASE/CX/OB Utilities` without
failing the test.

### Report Format and Location

`posix.symbol_diff` writes plain `key: value` summaries and missing-item lists
to:

- `build/x86-64/posix-symbol-diff.txt`
- `build/arm64/posix-symbol-diff.txt`

## 3. LLVM Source-Based C Coverage (`./scripts/env.sh coverage`)

LLVM source-based coverage measures actual runtime C execution inside headless
QEMU across both Ring 0 and Ring 3 code.

### What It Measures

- **Region, function, line, and branch coverage** for every instrumented C
  source file in `kernel/`, `libc/`, `servers/`, `bin/`, and `tests/`.
- When `build/<arch>-cov/coverage/summary.txt` exists, `formal.coverage` also
  embeds each formally verified C file's `lines=... branches=...` ratio in the
  `Design Module Matrix`.

### How It Gathers Data

1. `./scripts/env.sh [--arch arm64] coverage` configures `build/<arch>-cov/`
   with `-DMICROKERNEL_COVERAGE=ON` or uses the matching `x86-64-cov` or
   `arm64-cov` CMake preset. CMake adds `-fprofile-instr-generate
   -fcoverage-mapping` to kernel, `libc.a`, and static Ring 3 targets.
2. `tests/test_runner.py` boots `microkernel-test.iso` (`x86-64`) or
   `kernel-test.elf` (`arm64`) with `--cov-out` and `--wait-cov`. It uses a
   fresh temporary `test-blk.img` unless `--blk-img PATH` is given.
3. `kernel/core/cov.c` and `libc/src/cov_runtime.c` emit base64-framed LLVM Raw
   Profile v8 dumps over serial (`@@COV_BEGIN <name>@@`, `@@COV_END@@`, and
   `@@COV_COMPLETE@@`).
4. `tools/coverage/generate_report.py` decodes `.profraw` files and discovers
   `kernel-test.elf` (with `kernel.elf` fallback) plus instrumented Ring 3
   binaries. It merges profiles with `llvm-profdata merge -sparse` and runs
   `llvm-cov report`, `show`, and `export`. CTest `coverage.unit`
   (`tests/coverage/test_generate_report.py`) unit-tests framing and object
   discovery.

### Report Format and Location

- Text summary table: `build/<arch>-cov/coverage/summary.txt`
- LCOV export: `build/<arch>-cov/coverage/lcov.info`
- Interactive HTML browser: `build/<arch>-cov/coverage/html/index.html`

## 4. Requirements and Traceability Coverage (`docs.needs`, `docs.audit`)

Sphinx-Needs and the traceability scripts verify bidirectional coverage between
requirements, design components, code markers, and verification items.

### What It Measures

- Every active `SYS_` and `SWR_` (both Markdown and Lean-exported) has at least
  one downstream `VER_` item (`unverified`).
- Every active `VER_` verifies at least one requirement (`orphan_ver`) and
  carries a valid method tag (`unit`, `integration`, `network`, `analysis`, or
  `formal`).
- Every `ARC_`, `ICD_`, and `COMP_` connects to a requirement (`floating`).
- Every `need::` marker in `.c`, `.h`, `.py`, and `.lean` files resolves to an
  existing Sphinx-Needs item (`code-trace.md`).

### How It Gathers Data

- `formal/ExportNeeds.lean` exports Lean `SWR_` items into
  `build/formal/needs.json`, verified by `formal.needs`.
- `config/sphinx/tag_scan.py` scans tracked source files for `need::` markers
  and `config/sphinx/need_tag_check.py` renders `code-trace.md` during Sphinx
  builds.
- `docs.needs` builds `build/docs/needs/needs.json` with Sphinx `-W`, and
  `docs.audit` (`tools/traceability/check_needs_audit.py`) fails on any broken
  link, orphan, missing proof tag, or uncovered requirement.

### Report Format and Location

- Rendered requirement matrices: `docs/60-verification/traceability.md`
- Rendered source-to-need table: `docs/60-verification/code-trace.md`
- Machine-readable graph: `build/docs/needs/needs.json` and
  `build/formal/needs.json`

## Quick Command Reference

```bash
# Formal verification coverage (all 6 layers)
./scripts/env.sh ctest --formal -R formal.coverage -V
cat build/formal/formal-coverage.txt
cat build/formal/coverage-lean.json

# POSIX.1-2024 symbol and utility diff (x86-64 and arm64)
./scripts/env.sh ctest -R posix.symbol_diff -V
./scripts/env.sh --arch arm64 ctest -R posix.symbol_diff -V
cat build/x86-64/posix-symbol-diff.txt

# LLVM source-based C line/region/branch coverage
./scripts/env.sh coverage
./scripts/env.sh --arch arm64 coverage
cat build/x86-64-cov/coverage/summary.txt

# Requirements and code traceability coverage
./scripts/env.sh docs && ./scripts/env.sh ctest --docs
```
