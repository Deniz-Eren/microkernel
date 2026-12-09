# Formal Verification Specification

This document defines the detailed technical workflow for formal verification in
`microkernel`. For the high-level introduction, refer to [Formal Verification
Methodology](../00-overview/formal-verification.md). This specification follows
{need}`WDR_0017`, {need}`ADR_0063`, and {need}`ADR_0064`.

## Repository and Out-of-Source Build Layout

All Lean 4 sources live in a top-level `formal/` directory that mirrors the
project source layout (`CNV_0008`). Host C++ and Python verification tools live
in `tools/llvm-lean/` and `tools/formal/check_formal.py`. No Lean build
artifacts, `.lake/` caches, `__pycache__/` directories, or generated files can
enter `formal/` or any other tracked source directory.

```text
formal/
├── CMakeLists.txt                   # Generic orchestrator into build/formal/
├── cmake/FormalHelpers.cmake        # Lift, vector, and manifest helpers
├── lakefile.toml                    # Minimal Lean 4 libs (no external pkgs)
├── lean-toolchain                   # Pinned version matching Containerfile
├── Specs/
│   ├── Common.lean                  # Shared MMIO and barrier event types
│   ├── Trace.lean                   # FormalNeed schema and JSON renderer
│   ├── TraceProof.lean              # Zero-sorry proofs of Specs.Trace
│   ├── ExportNeeds.lean             # Emits build/formal/needs.json
│   ├── Arm64/                       # AArch64 ISA, sysregs, VMSAv8-64, GIC
│   ├── BCM2711/                     # BCM2711 PM, PL011, Timer, CMake
│   ├── POSIX2024/                   # POSIX.1-2024 contracts (XCU, XSH, XBD)
│   └── USB/                         # USB 2.0, CDC-ACM, DWC2, xHCI specs
├── Kernel/                          # Mirrors kernel/ (<Module><Type>.lean)
│   ├── Arch/Arm64/                  # Watchdog*.lean + CMakeLists.txt
│   └── Core/                        # Mirrors kernel/core/*
├── Servers/                         # Mirrors servers/*
├── Libc/                            # Mirrors libc/*
└── Bin/                             # Mirrors bin/*
```

Each mirrored module directory colocates `<Module>.lean` (design model),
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
- Keep each `Specs/` module focused on canonical hardware or interface facts.
  Reviewers can then inspect it beside the C17 source.

## Skill-to-Spec Derivation and Manifest Audits

Authors write `formal/Specs/` modules by hand after consulting the project
reference skills (`arm64-bcm2711-hw`, `posix-issue8-os-dev`, and
`usb-device-host`). Clean-room rules apply strictly:

- Never copy verbatim prose, tables, or examples from Arm, Broadcom, Raspberry
  Pi, USB-IF, or IEEE/Open Group specifications.
- Cite specification IDs, section numbers, and factual values only.
- Use goal-oriented POSIX.1-2024 wording with no compliance or certification
  claims ({need}`BDR_0003`). POSIX® is a registered trademark of the Institute
  of Electrical and Electronic Engineers, Inc.

Declarative `-- manifest:: <ROW_ID> [key]` annotations on Lean `def` lines in
`formal/Specs/` bind each hardware constant to its skill `.tsv` manifest row
(for example `arm64-bcm2711-manifest.tsv`). `tools/formal/check_formal.py`
verifies every annotation and stops the build on drift or missing tags.

## Hybrid Requirements Traceability

`microkernel` uses a hybrid traceability model built on the existing
Sphinx-Needs types (`SYS_`, `SWR_`, `ARC_`, `ICD_`, `COMP_`, `VER_`). Top-level
system and software requirements remain in Markdown under `docs/20-system/`.
Each top-level `SWR_` that owns verified hardware or interface details states
that its fine-grained child `SWR_` items live in `formal/Specs/`.

```mermaid
flowchart TD
    MD_SYS["docs/20-system/*.md (SYS_ Anchor)"]
    MD_SWR["docs/20-system/*.md (Top-Level SWR_ Anchor)"]
    LEAN_SPEC["formal/Specs/*.lean (Fine-Grained SWR_ Items)"]
    JSON["build/formal/needs.json (ExportNeeds.lean)"]
    SPHINX["Sphinx-Needs (needs_external_needs + docs.audit)"]
    LEAN_MOD["formal/Kernel/, Servers/, Libc/, Bin/ (need:: SWR_ + COMP_)"]
    C_SRC["C17 Source (need:: COMP_ + SWR_)"]
    VER_F["VER_ (tags: formal -> Lean Refinement + IR Proof)"]
    VER_Q["VER_ (tags: integration -> QEMU Differential Test)"]

    MD_SYS -->|"derives_back"| MD_SWR
    MD_SWR -->|"derives_back"| LEAN_SPEC
    LEAN_SPEC -->|"export"| JSON
    JSON --> SPHINX
    LEAN_SPEC -.->|"need:: SWR_"| LEAN_MOD
    LEAN_SPEC -.->|"need:: SWR_"| C_SRC
    LEAN_SPEC -->|"verifies_back"| VER_F
    LEAN_SPEC -->|"verifies_back"| VER_Q
    VER_F --> SPHINX
    VER_Q --> SPHINX
```

The traceability rules are:

1. **Fine-grained `SWR_` ownership:** Authors declare skill-derived hardware and
   POSIX.1-2024 clauses as `SWR_` items in `formal/Specs/`. Each item uses
   `:derives:` to connect to its parent Markdown `SWR_` anchor.
2. **External ingestion:** `formal/Specs/ExportNeeds.lean` exports those items
   to `build/formal/needs.json` through `lake env lean --run`. Sphinx loads that
   file through `needs_external_needs`, `formal.needs` checks `SWR_`
   completeness against `formal/Specs/`, and `docs.audit` checks every link.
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
- For Ring 0 hardware drivers, the `arm64` QEMU `-M raspi4b` selftest runs the
  unmodified C17 routines on those vectors and checks observable QEMU hardware
  state.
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
  matches `<Module>.lean` for all inputs with zero `sorry`. Both must produce
  identical return values and MMIO or barrier traces.
- **Trusted Computing Base (TCB):** The TCB consists of the Lean 4 kernel, the
  fail-closed lifter, and the `clang` frontend. It also includes the LLVM
  backend that lowers IR to `AArch64` machine code.

## Pilot 1 Walkthrough: BCM2711 PM Watchdog

`kernel/arch/arm64/watchdog.c` (anchored to {need}`SWR_BOOT_0007` and
{need}`COMP_BOOT_0011`) serves as Pilot 1 because it is 51 lines of freestanding
`arm64` hardware code with strict register invariants:

1. **Lean 4 Specification (`formal/Specs/BCM2711/PMWatchdog.lean`):** Defines
   `PM_BASE` (`0xFE100000`), `PM_RSTC` (`+0x01C`), `PM_WDOG` (`+0x024`),
   `PM_PASSWORD` (`0x5A000000`), `PM_RSTC_WRCFG_CLR`, and
   `PM_RSTC_WRCFG_FULL_RESET`. It also defines 20-bit counter saturation
   (`0xFFFFF`), write-key framing, and barrier properties audited through `--
   manifest::` against `arm64-bcm2711-manifest.tsv`.
2. **Fine-Grained Traceability:** Exports fine-grained `SWR_BOOT_*` requirements
   deriving from {need}`SWR_BOOT_0007` for tick clamping, write-key framing,
   `PM_RSTC` bit preservation, and `dsb sy` ordering, tagged in both Lean and
   `watchdog.c`.
3. **Design Model and Refinement Proof:**
   `formal/Kernel/Arch/Arm64/Watchdog.lean` models `arm64_watchdog_kick` and
   `arm64_watchdog_reboot_now` over an explicit MMIO and barrier trace.
   `formal/Kernel/Arch/Arm64/WatchdogProof.lean` proves every specification
   invariant for all `BitVec 32` inputs with zero `sorry`.
4. **QEMU Differential Execution:**
   `formal/Kernel/Arch/Arm64/WatchdogExportVectors.lean` generates test vectors
   covering `0`, `1`, `15`, `16`, and `0xFFFFFFFF` seconds into
   `build/formal/vectors/kernel/arch/arm64/watchdog_vectors.h`. Unmodified
   `watchdog.c` runs them in QEMU `-M raspi4b` and checks observable `PM_RSTC`
   and `PM_WDOG` state.
5. **LLVM IR Equivalence Proof:** `tools/llvm-lean/` extracts
   `arm64_watchdog_kick` from `build/formal/ir/kernel/arch/arm64/watchdog.ll`
   into Lean 4. `formal/Kernel/Arch/Arm64/WatchdogIRProof.lean` proves bit
   equivalence with the Lean model, confirming `PM_PASSWORD`, `PM_WDOG` before
   `PM_RSTC`, and the trailing `dsb sy` barrier.
