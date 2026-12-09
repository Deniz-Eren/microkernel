# Formal Verification Workspace

This directory holds the Lean 4 formal verification workspace for `microkernel`
(refer to `docs/00-overview/formal-verification.md`,
`docs/60-verification/formal-verification.md`, `WDR_0017`, `ADR_0063`, and
`ADR_0064`).

## Directory Structure

- `Specs/`: Minimal, hand-authored Lean 4 specifications derived from the
  project reference skills (`arm64-bcm2711-hw`, `posix-issue8-os-dev`, and
  `usb-device-host`), plus `Trace.lean`, `TraceProof.lean`, and
  `ExportNeeds.lean`.
- `Kernel/` (and future `Servers/`, `Libc/`, `Bin/`): Mirrored module trees that
  colocate each module's Lean 4 design model (`<Module>.lean`), refinement proof
  (`<Module>Proof.lean`), LLVM IR equivalence proof (`<Module>IRProof.lean`),
  vector exporter (`<Module>ExportVectors.lean`), and leaf `CMakeLists.txt`.
- `cmake/FormalHelpers.cmake`: Reusable CMake helpers for LLVM IR lifting,
  `copy_if_different` vector exports, and declarative `-- manifest::` audits.

Host C++ and Python verification tools live outside `formal/` in
`tools/llvm-lean/` and `tools/formal/check_formal.py` so `formal/` stays pure
Lean 4 and CMake with zero generated or cache files.

## Naming Rules

Keep acronyms uppercase in directory, file, and Lean module names (for example
`Specs/BCM2711/PMWatchdog.lean` and `WatchdogIRProof.lean`). Use `Arm64` for
`arm64` paths and `X86_64` for future `x86-64` paths (`CNV_0008`).

## Out-of-Source Build

Build and test the workspace inside the development container:

```bash
./scripts/env.sh formal
./scripts/env.sh ctest --formal
```

CMake stages a symlinked Lake workspace inside `build/formal/lake-ws/` and
writes mirrored artifacts to `build/formal/ir/` and `build/formal/vectors/` so
no `.lake/` caches or generated files enter `formal/`.
