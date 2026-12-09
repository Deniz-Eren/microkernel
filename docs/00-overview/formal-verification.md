# Formal Verification Methodology

## Why We Verify `microkernel`

Standard tests check only a finite set of inputs. Operating system code handles
hardware registers, bit masks, memory barriers, and system boundaries where one
missed edge case causes silent corruption or a system lockup.

Our goal is a provable implementation of `microkernel`. We want mathematical
proof that our algorithms and hardware sequences obey canonical specifications.
Automated checks then confirm that our C17 code behaves the same way.

## The Core Idea in Four Steps

We keep two independent implementations of each verified module: a minimal Lean
4 design model and our production C17 implementation. Four connected layers join
canonical specifications to running machine code.

1. **Specifications from canonical skills:** We read our clean-room reference
   skills (`arm64-bcm2711-hw`, `posix-issue8-os-dev`, and `usb-device-host`) and
   write minimal Lean 4 definitions in `formal/Canonical/`. Declarative `--
   manifest::` checks audit every register address, bit field, and constant
   against the skill `.tsv` manifests.
2. **Colocated internal specs, models, and proofs:** Each module places its
   internal specification (`<Module>Spec.lean`), design model (`<Module>.lean`),
   and proof (`<Module>Proof.lean`) in `formal/Design/`. Each directory mirrors
   the C source path (for example `formal/Design/Kernel/Arch/Arm64/`). Lean 4
   proves that the design model satisfies both canonical and internal design
   specifications for all inputs.
3. **Differential tests in unmodified QEMU:** Each module's colocated exporter
   (`<Module>ExportVectors.lean`) generates deterministic test vectors into
   `build/formal/vectors/`. The unmodified C17 binary runs those vectors inside
   QEMU against emulated hardware. No fake host mocks or test-only `#ifdef`
   paths enter drivers.
4. **LLVM IR lifting and equivalence proofs:** For freestanding C17 routines in
   the supported subset, `tools/llvm-lean/` lifts compiled C IR (`clang
   -emit-llvm`) into Lean 4. A colocated `<Module>IRProof.lean` theorem proves
   that the compiled IR matches the model bit for bit. That proof covers
   write-only register keys and memory barrier order.

```mermaid
flowchart TD
    SKILLS["Canonical Skills (arm64-bcm2711-hw, posix-issue8-os-dev, usb)"]
    SPECS["formal/Canonical/ (External Lean 4 Specs + -- manifest:: Audit)"]
    MODS["formal/Design/ (Kernel, Servers, Libc, Bin: *Spec + Models + Proofs)"]
    CCODE["C17 Implementation (kernel/, servers/, libc/, bin/)"]
    QEMU["Unmodified QEMU Differential Tests (build/formal/vectors/)"]
    LLVM["Fail-Closed tools/llvm-lean/ (clang -emit-llvm -> Lean 4)"]
    EQPROOF["Lean 4 IR Proof (<Module>IRProof.lean: IR == Model)"]
    TRACE["Sphinx-Needs Traceability (Markdown SWR_ + Lean SWR_ + Code Tags)"]

    SKILLS -->|"derive and audit"| SPECS
    SPECS -->|"refinement proof"| MODS
    MODS -->|"generate vectors"| QEMU
    CCODE -->|"run unmodified"| QEMU
    CCODE -->|"compile to IR"| LLVM
    LLVM --> EQPROOF
    MODS --> EQPROOF
    SPECS -->|"export canonical SWR_"| TRACE
    MODS -->|"export design SWR_"| TRACE
    CCODE -->|"need:: SWR_ tags"| TRACE
    MODS -->|"VER_ (formal)"| TRACE
    QEMU -->|"VER_ (integration)"| TRACE
```

## What Each Layer Guarantees

Each verification layer proves or tests a distinct boundary. Keeping these
boundaries explicit prevents false assurance claims.

| Layer | Scope | Method | Trust Base |
| --- | --- | --- | --- |
| Spec to Model | All inputs obey spec | Lean 4 proof | Lean, `.tsv` audit |
| Model to IR | IR matches model | Lean 4 proof | Lifter, `clang` |
| C17 to QEMU | Binary matches vectors | QEMU run | QEMU, LLVM |
| Docs to Code | Rules link to code | Sphinx-Needs | `docs.audit` |

## Hybrid Traceability

Top-level system and software requirements stay in Markdown under
`docs/20-system/` as architectural anchors. Each anchor notes where fine-grained
canonical hardware, POSIX.1-2024, or internal design requirements live inside
`formal/Canonical/` and `formal/Design/`.

Top-level `formal/ExportNeeds.lean` exports those fine-grained `SWR_` items into
`build/formal/needs.json`. Sphinx-Needs loads them into the main traceability
graph. Both `.lean` and `.c` files carry `need:: SWR_...` markers directly
beside the implementing logic, while `VER_` items record Lean proofs (`formal`
tag) and QEMU checks (`integration` tag).

## Incremental Rollout

We start with `kernel/arch/arm64/watchdog.c` (the BCM2711 PM hardware watchdog)
as Pilot 1 because it is small, touches real `arm64` hardware registers, and has
strict write-key, clamping, and barrier rules. After Pilot 1 succeeds, the same
`formal/` layout expands to other `arm64` drivers, Ring 0 core invariants, and
Ring 3 servers. It also covers user-space components that target compatibility
with interfaces from POSIX.1-2024 (IEEE Std 1003.1-2024 / ISO/IEC/IEEE
9945:2026). POSIX® is a registered trademark of the Institute of Electrical and
Electronic Engineers, Inc.

For exact directory layout, traceability mechanics, QEMU differential rules, and
the LLVM IR lifter contract, refer to [Formal Verification
Specification](../60-verification/formal-verification.md), {need}`WDR_0017`,
{need}`ADR_0063`, {need}`ADR_0064`, and {need}`ADR_0065`.
