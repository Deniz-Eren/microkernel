# System and Software Requirements — DOCS

The `DOCS` domain includes the traceability build, Sphinx-Needs model checks,
two-direction `need::` marker checks, and POSIX.1-2024 compatibility gates.

```{sys} Do automatic traceability checks in the project build
:id: SYS_DOCS_0001
:status: active

The build system must examine traceability relations, coverage rules, and code
markers automatically. It must stop the build if a check shows a warning or an
error.
```

```{swr} Examine exported Sphinx-Needs models for full traceability
:id: SWR_DOCS_0001
:status: active
:derives: SYS_DOCS_0001

The model auditor must examine two-direction relations, permitted relation
types, requirement coverage, verification methods, and domain and decision file
names in exported `needs.json` ({need}`SYS_DOCS_0001`).
```

```{swr} Examine two-direction code traceability markers in tracked files
:id: SWR_DOCS_0002
:status: active
:derives: SYS_DOCS_0001
:traces: WDR_0002

The marker scanner and Sphinx extension must examine tracked source and test
files for `need::` markers and prefix rules. Each test file must have a `VER_`
marker, and each active `ICD_`, `COMP_`, and automatic `VER_` item must have a
code marker ({need}`SYS_DOCS_0001`).
```

```{swr} Do POSIX.1-2024 header, symbol, safety, and runtime checks
:id: SWR_DOCS_0003
:status: active
:posix: XBD/2 (BASE), XBD/13-14 (BASE), XSH/2 (BASE)
:derives: SYS_DOCS_0001
:traces: BDR_0003, ADR_0003, WDR_0002

The test harness must do 4 POSIX.1-2024 compatibility gates: isolated header
compile checks, symbol checks for `issue8-manifest.tsv`, async-signal-safety and
cancellation call graph checks, and runtime compatibility test suites
({need}`SYS_DOCS_0001`).
```

```{swr} Examine multi-subsystem integration, pselect, and memory leaks
:id: SWR_DOCS_0004
:status: active
:posix: XBD/sys/select.h (BASE), XSH/pselect (BASE)
:derives: SYS_DOCS_0001
:traces: BDR_0003, ADR_0003, ADR_0023

The system must give `<sys/select.h>` (`select`, `pselect`) through multi-server
`ppoll` with Gate 1 to Gate 3 checks. An integrated QEMU suite must make sure
that no PMM frame, descriptor, or server slot leaks occur across `sh`, VFS,
pipes, TTY, sockets, and `SHM`. It must compare accurate kernel frame counts and
Ring 3 server slot counts before and after test cycles ({need}`SYS_DOCS_0001`).
```

```{swr} Make automatic Ring 0 and Ring 3 LLVM code coverage when selected
:id: SWR_DOCS_0005
:status: active
:derives: SYS_DOCS_0001
:traces: ADR_0025

With `-DMICROKERNEL_COVERAGE=ON`, the build and QEMU test harness must collect
LLVM `Raw Profile v8` coverage data across Ring 0 and Ring 3. The kernel must
write the coverage data as base64 frames through `arch_console_write()` with no
filesystem or `x86-64` device dependency. `./scripts/env.sh coverage` must start
`llvm-profdata` and `llvm-cov` in `build/<arch>-cov/` to make HTML, LCOV, and
text reports, but default builds must stay without coverage code
({need}`SYS_DOCS_0001`).
```

```{swr} Examine microkernel Ring 0 boundary allowlist in CTest
:id: SWR_DOCS_0006
:status: active
:derives: SYS_DOCS_0001
:traces: ADR_0002, WDR_0010

The test harness must examine each `kernel/core/*.c` module, each `SYS_*`
syscall in `include/sys/microkernel.h`, and each `struct __k_fd_entry` field
against `tests/arch/microkernel_allowlist.json`. Each named `ADR_` must have the
status `accepted` ({need}`SYS_DOCS_0001`).
```

```{swr} Provide and check the exportable user and developer manual
:id: SWR_DOCS_0007
:status: active
:derives: SYS_DOCS_0001
:traces: WDR_0015, BDR_0003

The documentation build must export `docs/manual/` as a standalone HTML site and
CPack `manual` component with no `TSK_` or `RDM_` IDs. Each utility page in
`docs/manual/utilities/<name>.md` and `docs/manual/utilities/builtins/<name>.md`
must include these 9 headings in order: `Synopsis`, `Description`, `Options`,
`Operands`, `Environment`, `Input and Output`, `Exit Status`, `Examples`, and
`See Also`. Punctuation built-ins must use safe lowercase filenames (`dot.md`
for `.` and `colon.md` for `:`), and every page must appear in its section
`index.md` ({need}`SYS_DOCS_0001`).
```

```{swr} Build Lean 4 formal workspace out of source and ingest external SWRs
:id: SWR_DOCS_0008
:status: active
:derives: SYS_DOCS_0001
:traces: WDR_0017, ADR_0063, ADR_0064

The container image must install a pinned Lean 4 release with `sha256sum`
verification. CMake must build `formal/` strictly into `build/formal/` with no
`.lake/` or generated files in `formal/`. `ExportNeeds.lean` must emit
`build/formal/needs.json`, and Sphinx must load it through
`needs_external_needs`. The traceability model must accept `.lean` markers,
in-code `SWR_` tags, `*Proof.lean` proof files, and the `formal` verification
method tag ({need}`SYS_DOCS_0001`, {need}`WDR_0017`, {need}`ADR_0063`,
{need}`ADR_0064`).
```

```{swr} Lift supported freestanding LLVM IR into Lean 4 and fail closed
:id: SWR_DOCS_0009
:status: active
:derives: SYS_DOCS_0001
:traces: WDR_0017, ADR_0063, ADR_0064

`tools/llvm-lean/llvm_lean.cpp` must lift freestanding bitvector, volatile MMIO,
and memory-barrier LLVM IR into Lean 4 inside `build/formal/`. It must reject
unsupported types, opcodes, non-volatile memory ops, unknown calls, unknown
inline assembly, and unsupported branches. On rejection, it must exit non-zero
and write no output file ({need}`SYS_DOCS_0001`, {need}`WDR_0017`,
{need}`ADR_0063`, {need}`ADR_0064`).
```

```{swr} Link traceability references and source code to generated HTML sites
:id: SWR_DOCS_0010
:status: active
:derives: SYS_DOCS_0001
:traces: WDR_0001, WDR_0015

The documentation build must generate Doxygen HTML and a source link map from
the Doxygen tagfile. Sphinx HTML must link source references from
`need-code-trace` to Doxygen source pages and export stable need links in
`build/docs/needs/needs-links.json`. The AIR review app in `build/air/` must
link need IDs to Sphinx-Needs HTML pages in `build/docs/html/`. It must also
link source references to the Doxygen pages through the AIR external link
options ({need}`SYS_DOCS_0001`).
```
