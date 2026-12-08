# Formal Verification Workspace

This directory holds the Lean 4 formal verification workspace for `microkernel`
(refer to `docs/00-overview/formal-verification.md`,
`docs/60-verification/formal-verification.md`, `WDR_0017`, and `ADR_0063`).

## Directory Structure

- `Specs/`: Minimal, hand-authored Lean 4 specifications derived from the
  project reference skills (`arm64-bcm2711-hw`, `posix-issue8-os-dev`, and
  `usb-device-host`).
- `Models/`: Lean 4 design models that mirror `kernel/`, `servers/`, `libc/`,
  and `bin/`.
- `Proofs/`: Zero-`sorry` refinement proofs and LLVM IR equivalence proofs.
- `Tools/`: Pure Lean 4 tooling, including `ExportNeeds.lean` for
  `build/formal/needs.json`.

## Out-of-Source Build

Build and test the workspace inside the development container:

```bash
./scripts/env.sh formal
./scripts/env.sh ctest --formal
```

CMake stages a symlinked Lake workspace inside `build/formal/lake-ws/` so no
`.lake/` caches or generated JSON files enter `formal/`.
