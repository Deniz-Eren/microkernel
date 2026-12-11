# Formal Verification Specification

This document defines the detailed technical workflow for formal verification in
`microkernel`. For the high-level introduction, refer to [Formal Verification
Methodology](../00-overview/formal-verification.md). This specification follows
{need}`WDR_0017`, {need}`ADR_0063`, {need}`ADR_0064`, and {need}`ADR_0065`.

## Repository and Out-of-Source Build Layout

All Lean 4 sources live in a top-level `formal/` directory that mirrors the
project source layout (`CNV_0008`). Host C++ and Python verification tools live
in `tools/llvm-lean/` and `tools/formal/check_formal.py`. No Lean build
artifacts, `.lake/` caches, `__pycache__/` directories, or generated files can
enter `formal/` or any other tracked source directory.

```text
formal/
├── index.md                         # Workspace guide
├── CMakeLists.txt                   # Generic orchestrator into build/formal/
├── cmake/FormalHelpers.cmake        # Lift, vector, and manifest helpers
├── lakefile.toml                    # Minimal Lean 4 libs (no external pkgs)
├── lean-toolchain                   # Pinned version matching Containerfile
├── ExportNeeds.lean                 # Emits build/formal/needs.json
├── ExportCoverage.lean              # Emits build/formal/coverage-lean.json
├── Common/
│   ├── MemEvent.lean                # Shared MMIO and barrier event types
│   ├── Trace.lean                   # FormalNeed schema and JSON renderer
│   └── TraceProof.lean              # Zero-sorry proofs of Common.Trace
├── Canonical/
│   ├── Arm64/                       # AArch64 ISA, sysregs, VMSAv8-64, GIC
│   ├── BCM2711/                     # BCM2711 PM, PL011, Timer, CMake
│   ├── POSIX2024/                   # POSIX.1-2024 contracts (XCU, XSH, XBD)
│   └── USB/                         # USB 2.0, CDC-ACM, DWC2, xHCI specs
└── Design/
    ├── Kernel/                      # Mirrors kernel/ (<Module><Type>.lean)
    │   ├── Arch/Arm64/              # WatchdogSpec + Watchdog*.lean + CMake
    │   └── Core/                    # Mirrors kernel/core/*
    ├── Servers/                     # Mirrors servers/*
    ├── Libc/                        # Mirrors libc/*
    └── Bin/                         # Mirrors bin/*
```

Each mirrored `formal/Design/` module directory colocates `<Module>Spec.lean`
(internal design specification), `<Module>Model.lean` (design model),
`<Module>Proof.lean` (refinement proof), `<Module>IRProof.lean` (LLVM IR
equivalence proof), `<Module>ExportVectors.lean` (QEMU vector exporter), and a
leaf `CMakeLists.txt`. Acronyms stay uppercase (`IR`, `PM`, `BCM2711`,
`POSIX2024`, `USB`), while architecture folders use `Arm64` and `X86_64`.

CMake builds `formal/` out of source into `build/formal/`, separate from
`build/docs/`, `build/x86-64/`, and `build/arm64/`. Generated LLVM IR writes to
`build/formal/ir/` and generated vector headers write to `build/formal/vectors/`
through `copy_if_different`. The container image installs the matching Lean 4
release with a pinned `sha256sum` check so `lake` runs offline inside
`./scripts/env.sh`.

## Minimal Lean 4 Style Rules

Lean 4 files must stay minimal, readable, and self-contained:

- Use only the Lean 4 standard library (`Init` and `Std`). Do not add Mathlib or
  external Lake packages.
- Compile every target with zero warnings and zero `sorry` statements.
- Model hardware registers with exact fixed-width bit vectors (`BitVec 32` and
  `BitVec 64`) and explicit MMIO or barrier event traces.
- Keep each `Canonical/` module focused on external hardware or interface facts.
  Put internal design policies in colocated `Design/` `<Module>Spec.lean` files.
  Reviewers can then inspect them beside the C17 source.

## Skill-to-Spec Derivation and Manifest Audits

Authors write `formal/Canonical/` modules by hand after consulting the project
reference skills (`arm64-bcm2711-hw`, `posix-issue8-os-dev`, and
`usb-device-host`). Clean-room rules apply strictly:

- Never copy verbatim prose, tables, or examples from Arm, Broadcom, Raspberry
  Pi, USB-IF, or IEEE/Open Group specifications.
- Cite specification IDs, section numbers, and factual values only.
- Use goal-oriented POSIX.1-2024 wording with no compliance or certification
  claims ({need}`BDR_0003`). POSIX® is a registered trademark of the Institute
  of Electrical and Electronic Engineers, Inc.

Declarative `-- manifest:: <ROW_ID> [key]` annotations on Lean `def` lines in
`formal/Canonical/` bind each hardware constant to its skill `.tsv` manifest row
(for example `arm64-bcm2711-manifest.tsv`). `tools/formal/check_formal.py`
verifies every annotation and stops the build on drift or missing tags.

## Hybrid Requirements Traceability

`microkernel` uses a hybrid traceability model built on the existing
Sphinx-Needs types (`SYS_`, `SWR_`, `ARC_`, `ICD_`, `COMP_`, `VER_`). Top-level
system and software requirements remain in Markdown under `docs/20-system/`.
Each top-level `SWR_` that owns verified hardware, interface, or internal design
details states that its fine-grained child `SWR_` items live in
`formal/Canonical/` and `formal/Design/`.

```mermaid
flowchart TD
    MD_SYS["docs/20-system/*.md<br/>SYS_ Anchor"]
    MD_SWR["docs/20-system/*.md<br/>Top-Level SWR_ Anchor"]
    CANON_SPEC["formal/Canonical/**/*.lean<br/>External SWR_ Items"]
    DESIGN_SPEC["formal/Design/**/*Spec.lean<br/>Internal SWR_ Items"]
    JSON["build/formal/needs.json<br/>formal/ExportNeeds.lean"]
    SPHINX["Sphinx-Needs<br/>needs_external_needs + docs.audit"]
    LEAN_MOD["formal/Design/<br/>need:: SWR_, COMP_"]
    C_SRC["C17 Source<br/>need:: COMP_ + SWR_"]
    VER_F["VER_ (tags: formal)<br/>Lean Refinement + IR Proof"]
    VER_Q["VER_ (tags: integration)<br/>QEMU Differential Test"]

    MD_SYS -->|"derives_back"| MD_SWR
    MD_SWR -->|"derives_back"| CANON_SPEC
    MD_SWR -->|"derives_back"| DESIGN_SPEC
    CANON_SPEC -->|"export"| JSON
    DESIGN_SPEC -->|"export"| JSON
    JSON --> SPHINX
    CANON_SPEC -.->|"need:: SWR_"| LEAN_MOD
    DESIGN_SPEC -.->|"need:: SWR_"| LEAN_MOD
    CANON_SPEC -.->|"need:: SWR_"| C_SRC
    DESIGN_SPEC -.->|"need:: SWR_"| C_SRC
    CANON_SPEC -->|"verifies_back"| VER_F
    DESIGN_SPEC -->|"verifies_back"| VER_F
    DESIGN_SPEC -->|"verifies_back"| VER_Q
    VER_F --> SPHINX
    VER_Q --> SPHINX
```

The traceability rules are:

1. **Fine-grained `SWR_` ownership:** Authors declare external skill-derived
   hardware and POSIX.1-2024 clauses as `SWR_` items in `formal/Canonical/`, and
   internal microkernel design clauses in colocated `formal/Design/`
   `<Module>Spec.lean` files. Each item uses `:derives:` to connect to its
   parent Markdown `SWR_` anchor.
2. **External ingestion:** Top-level `formal/ExportNeeds.lean` exports
   `Canonical.allNeeds ++ Design.allNeeds` to `build/formal/needs.json` through
   `lake env lean --run`. Sphinx loads that file through `needs_external_needs`,
   `formal.needs` checks `SWR_` completeness across both `formal/Canonical/` and
   `formal/Design/`, and `docs.audit` checks every link.
3. **In-code `SWR_` markers:** Under {need}`WDR_0017`, `.lean` and `.c` files
   can carry `need:: SWR_...` tags beside implementing functions. Module-level
   `COMP_` and `ICD_` tags stay active alongside them.
4. **Verification method tags:** Lean 4 refinement proofs and LLVM IR
   equivalence proofs use the `formal` tag in `ver_method_tags`. QEMU
   differential runs use `integration`.

## Unmodified QEMU Differential Testing

Differential testing compares the executable Lean 4 design model against the
unmodified production C17 binary inside QEMU:

- Do not add custom host hardware emulators, register mock frameworks, or
  test-only `#ifdef` branches inside production drivers.
- Each module's colocated `<Module>ExportVectors.lean` runs the verified Lean 4
  model on boundary, nominal, and adversarial inputs and writes deterministic
  test vectors into `build/formal/vectors/`.
- For Ring 0 hardware drivers, `tests/kernel/CMakeLists.txt` links
  `build/<arch>/kernel-test.elf` from the exact same `kernel_objs` as production
  `kernel.elf` plus test files under `tests/kernel/arch/<arch>/`
  ({need}`ADR_0066`). Run `./scripts/env.sh formal` before a clean `arm64`
  `kernel-test.elf` build so `build/formal/vectors/` exists.
- Lean 4's compiled C runtime depends on a hosted OS, garbage collector, and C
  library, so it cannot execute natively in bare-metal `EL1`. Instead,
  `WatchdogExportVectors.lean` evaluates `WatchdogModel.kick` at build time to
  emit concrete `Common.MemEvent` traces. On `arm64`, CTest `boot.arm64` runs
  both unmodified `watchdog.c` (`test_watchdog.c`) and Lean trace replay
  (`test_watchdog_lean.c`) against emulated BCM2711 hardware in QEMU `-M
  raspi4b`.
- For Ring 3 utilities, `libc`, and servers, QEMU test executables run the
  unmodified C17 binary on those vectors. They compare full outputs and exit
  codes.

## Fail-Closed LLVM IR Lifting and Equivalence

Observable QEMU register reads cannot inspect write-only hardware fields (such
as `PM_PASSWORD`), exact intermediate write sequences, or CPU barrier
instructions (`dsb sy`). To close this gap without modifying C17 drivers, we
lift compiled LLVM IR into Lean 4.

The lifter compiles each target C17 file with `clang -emit-llvm` and the real
target flags. It then translates the IR into Lean 4 definitions inside
`build/formal/`:

- **Supported subset:** Fixed-width integer and `BitVec` SSA operations (`add`,
  `sub`, `mul`, `and`, `or`, `xor`, shifts, `zext`, `trunc`, `icmp`, `select`),
  bounded control flow, recognized MMIO read and write calls, and explicit
  memory barrier inline assembly (`dsb sy`, `dsb ishst`, `isb`).
- **Fail-closed contract:** If the IR contains any unsupported opcode, pointer
  alias pattern, floating-point op, or unrecognized inline assembly, the lifter
  must exit with a non-zero error. It must never guess or skip instructions.
- **Equivalence proof:** `<Module>IRProof.lean` proves that the lifted IR
  matches `<Module>Model.lean` for all inputs with zero `sorry`. Both must
  produce identical return values and MMIO or barrier traces.
- **Trusted Computing Base (TCB):** The TCB consists of the Lean 4 kernel, the
  fail-closed lifter, and the `clang` frontend. It also includes the LLVM
  backend that lowers IR to `AArch64` machine code.

## Pilot 1 Walkthrough: BCM2711 PM Watchdog

`kernel/arch/arm64/watchdog.c` (anchored to {need}`SWR_BOOT_0007` and
{need}`COMP_BOOT_0011`) serves as Pilot 1 because it is 51 lines of freestanding
`arm64` hardware code with strict register invariants:

1. **Canonical Hardware Specification
   (`formal/Canonical/BCM2711/PMWatchdog.lean`):** Defines `PM_BASE`
   (`0xFE100000`), `PM_RSTC` (`+0x01C`), `PM_WDOG` (`+0x024`), and `PM_PASSWORD`
   (`0x5A000000`). It also defines `PM_RSTC_WRCFG_CLR`,
   `PM_RSTC_WRCFG_FULL_RESET`, `65536 Hz`, and 20-bit counter saturation
   (`0xFFFFF`). Declarative `-- manifest::` tags audit every constant against
   `arm64-bcm2711-manifest.tsv`, and the module exports `SWR_BOOT_0013`.
2. **Internal Design Specification
   (`formal/Design/Kernel/Arch/Arm64/WatchdogSpec.lean`):** Defines
   microkernel-specific timeout clamping, `PM_RSTC` non-`WRCFG` bit
   preservation, two-tick immediate reboot, and `dsb sy` ordering contracts and
   exports `SWR_BOOT_0012`, `SWR_BOOT_0014`, and `SWR_BOOT_0015` derived from
   {need}`SWR_BOOT_0007`.
3. **Design Model and Refinement Proof:**
   `formal/Design/Kernel/Arch/Arm64/WatchdogModel.lean` models
   `arm64_watchdog_kick` and `arm64_watchdog_reboot_now` over an explicit MMIO
   and barrier trace. `formal/Design/Kernel/Arch/Arm64/WatchdogProof.lean`
   proves every canonical and internal specification invariant for all `BitVec
   32` inputs with zero `sorry`.
4. **QEMU Differential Execution:**
   `formal/Design/Kernel/Arch/Arm64/WatchdogExportVectors.lean` generates test
   vectors and `Common.MemEvent` traces covering `0`, `1`, `15`, `16`, and
   `0xFFFFFFFF` seconds into
   `build/formal/vectors/kernel/arch/arm64/watchdog_vectors.h`. Inside
   `build/arm64/kernel-test.elf`, `tests/kernel/arch/arm64/test_watchdog.c` runs
   unmodified `watchdog.c` and `test_watchdog_lean.c` replays Lean's `MemEvent`
   traces in QEMU `-M raspi4b`, checking `PM_RSTC` and `PM_WDOG` state.
5. **LLVM IR Equivalence Proof:** `tools/llvm-lean/` extracts
   `arm64_watchdog_kick` from `build/formal/ir/kernel/arch/arm64/watchdog.ll`
   into Lean 4. `formal/Design/Kernel/Arch/Arm64/WatchdogIRProof.lean` proves
   bit equivalence with the Lean model, confirming `PM_PASSWORD`, `PM_WDOG`
   before `PM_RSTC`, and the trailing `dsb sy` barrier.
