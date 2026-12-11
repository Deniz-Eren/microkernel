# Formal Verification Methodology

## Why We Verify `microkernel`

Standard tests check only a finite set of inputs. Operating system code handles
hardware registers, bit masks, memory barriers, and privilege boundaries where
one missed edge case causes silent corruption or a system lockup.

Our goal is a provable implementation of `microkernel`. We combine mathematical
proofs in Lean 4 with automated compiler checks and unmodified QEMU execution.
Each layer checks a distinct boundary so that no single tool or manual review
carries the whole assurance argument alone.

We also keep our assurance claims explicit and bounded. We prove properties of
models and lifted LLVM IR under a documented Trusted Computing Base (TCB). We do
not claim a verified compiler backend, verified silicon, or formal standard
certification.

## The Core Idea in Four Steps

We keep two independent implementations of each verified module: a minimal Lean
4 design model and our production C17 implementation. Four connected layers join
canonical specifications to running machine code.

1. **Specifications from canonical skills:** Authors read our clean-room
   reference skills (`arm64-bcm2711-hw`, `posix-issue8-os-dev`, and
   `usb-device-host`) and write minimal Lean 4 definitions in
   `formal/Canonical/`. Declarative `-- manifest::` checks audit every register
   address, bit field, and constant against the skill `.tsv` manifests.
2. **Colocated internal specs, models, and proofs:** Each module places its
   internal specification (`<Module>Spec.lean`), design model
   (`<Module>Model.lean`), and proof (`<Module>Proof.lean`) in `formal/Design/`.
   Each directory mirrors the C source path (for example
   `formal/Design/Kernel/Arch/Arm64/`). Lean 4 proves that the design model
   satisfies both canonical and internal design specifications for all inputs.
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
    SKILL["Canonical Skills<br/>arm64-bcm2711-hw,<br/>posix-issue8-os-dev, usb"]
    SPECS["formal/Canonical/<br/>External Lean 4 Specs<br/>-- manifest:: Audit"]
    MODS["formal/Design/<br/>Kernel, Servers, Libc, Bin<br/>*Spec/Model/Proof"]
    CCODE["C17 Implementation<br/>kernel/, servers/, libc/, bin/"]
    QEMU["Unmodified QEMU<br/>Differential Tests<br/>build/formal/vectors/"]
    LLVM["Fail-Closed tools/llvm-lean/<br/>clang -emit-llvm -> Lean 4"]
    EQPROOF["Lean 4 IR Proof<br/>*IRProof.lean (IR == Model)"]
    TRACE["Sphinx-Needs Traceability<br/>Markdown + Lean SWR_ +<br/>Code Tags"]

    SKILL -->|"derive and audit"| SPECS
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
    EQPROOF -->|"VER_ (formal)"| TRACE
    QEMU -->|"VER_ (integration)"| TRACE
```

## Manual Effort vs Automated Enforcement

A credible verification case must separate human judgment from machine checks.
Automated scripts catch drift, missing links, and invalid proof steps on every
build. Manual authoring, review, and auditing establish that the specifications
and theorems match real hardware and system intent.

| Stage | Manual Work | Automated Enforcement |
| --- | --- | --- |
| Canonical specs | Author `.tsv` and specs | `formal.manifest_audit.*` |
| Design specs/models | Write specs and models | `formal.build` (`lake build`) |
| Lean 4 proofs | Write and review theorems | Lean kernel, `formal.no_sorry` |
| C17 source | Write code, `review` audit | `clang`, `clang-tidy`, `CNV_0007` |
| LLVM IR lifting | Audit `llvm_lean.cpp` | `llvm-lean`, fail-closed CTest |
| QEMU vectors | Choose inputs and checks | Vector export, QEMU CTest |
| Traceability | Write `SWR_`, `VER_`, tags | `formal.needs`, `docs.audit` |

### Manual Authoring, Review, and Auditing

Human authors and reviewers own every step that defines intent or evaluates
semantic accuracy:

- **Canonical manifests and Lean specs:** Authors read hardware manuals, USB
  specifications, and POSIX.1-2024 pages under clean-room rules. They write the
  skill `.tsv` manifest rows and minimal Lean 4 predicates in
  `formal/Canonical/`, then audit them against the original references.
- **Internal design specs and models:** Authors write microkernel policies in
  `<Module>Spec.lean` and executable bit-vector models in `<Module>Model.lean`.
  Reviewers inspect both files to confirm they state real safety rules with no
  vacuous clauses.
- **Lean 4 proof scripts and theorem statements:** Authors write refinement
  proofs (`<Module>Proof.lean`) and IR equivalence proofs
  (`<Module>IRProof.lean`). Reviewers inspect each theorem signature and
  hypothesis so that no hidden assumption excludes real runtime states.
- **Production C17 code and adversarial review:** Authors write freestanding C17
  code without host hardware mocks or test-only `#ifdef` branches. Before each
  commit, an independent read-only audit (`docs/agents/review.md`) inspects `git
  diff`, boundary conditions, and tests with no author summary.
- **LLVM IR lifter semantics:** Authors maintain `tools/llvm-lean/llvm_lean.cpp`
  and manually audit each lifted LLVM opcode, alignment check, and inline
  assembly barrier against LLVM IR and CPU rules.
- **Differential vector selection and assertions:** Authors choose nominal,
  boundary, and adversarial inputs in `<Module>ExportVectors.lean` and write
  falsifiable hardware or output assertions in the QEMU test harness.
- **Traceability authoring:** Authors write top-level Markdown `SWR_` anchors,
  fine-grained Lean `SWR_` clauses, `VER_` items, and in-code `need::` tags, and
  review completeness against the active task.

### Automated Script, Compiler, and CTest Enforcement

Scripts, compilers, and CTest run automatically on every verification build and
pre-commit check:

- **Manifest drift audit:** `tools/formal/check_formal.py manifest-audit`
  (`formal.manifest_audit.*`) checks every `-- manifest::` Lean constant against
  its skill `.tsv` row and fails on drift or missing tags.
- **Lean compilation and proof checking:** `lake build` (`formal.build`) runs
  offline inside the container with `warningAsError = true`. The Lean 4 kernel
  verifies every proof term for all inputs, and `formal.no_sorry` rejects any
  `sorry` or `admit` outside comments and strings.
- **Fail-closed LLVM IR lifting:** CMake compiles unmodified C17 with `clang -O3
  -emit-llvm` into `build/formal/ir/` and runs `build/formal/llvm-lean`.
  `formal.llvm_lean_fail_closed` confirms that unsupported IR types, opcodes,
  flags, or assembly exit non-zero and write no output file.
- **Vector export and unmodified QEMU runs:** `lake env lean --run` writes
  mirrored headers under `build/formal/vectors/` through `copy_if_different`.
  `./scripts/build-agent.sh` compiles both architectures with `-Werror`, runs
  `clang-tidy`, and executes unmodified binaries in headless QEMU (`x86-64` and
  CTest `boot.arm64`). CTest `arch.microkernel_boundary` enforces `CNV_0007`.
- **Traceability and clean-tree gates:** `formal/ExportNeeds.lean` exports
  `build/formal/needs.json`. `formal.needs` checks that every declared Lean
  `SWR_` appears in the export, and `formal.source_clean` blocks generated files
  in `formal/`. `traceability.unit` and `docs.audit` verify every Sphinx-Needs
  link and `VER_` method tag.

### Where Manual Review Remains Mandatory

Automation cannot replace manual auditing at four critical boundaries:

1. **Specification validity:** Manifest scripts check numeric constants against
   skill `.tsv` tables, not whether a Lean predicate captures every prose rule
   in a hardware manual or interface specification.
2. **Non-vacuous theorems:** Lean 4 checks that a proof satisfies its theorem
   statement, not whether the hypotheses are overly narrow or omit real hardware
   register states.
3. **Lifter semantic soundness:** `formal.llvm_lean_fail_closed` confirms that
   `llvm-lean` rejects unsupported IR patterns, while human reviewers must audit
   that each supported instruction maps accurately to LLVM and CPU semantics.
4. **Test vector coverage and falsifiability:** QEMU differential tests check
   only the vectors that `<Module>ExportVectors.lean` exports. Reviewers must
   confirm that the assertions fail when a C defect enters the driver.

## End-to-End Verification Gate

Every verified change follows a fixed sequence before it enters git history:

1. **Manual implementation and proof authoring:** Write or update the canonical
   spec, design spec, model, proofs, vector exporter, and C17 source.
2. **Manual adversarial review:** Run an independent read-only review
   (`docs/agents/review.md`) against the references, `git diff`, and source
   files. Confirm that every requirement maps to code, a proof or test, and
   accurate docs.
3. **Automated pre-commit gate (`./scripts/build-agent.sh`):** Run one command
   across the full repository. It checks C formatting, text layout, STE style,
   `formal` builds (`llvm-lean`, `lake build`, `needs.json`, and vectors), and
   symmetric `x86-64` and `arm64` builds. It then runs Sphinx `-W` builds,
   headless QEMU tests, `clang-tidy`, and all CTest suites (`formal.*`,
   `docs.*`, `arch.microkernel_boundary`, and `posix.*`).

The local git `pre-commit` hook runs formatting, text, STE, hygiene, and CTest
checks. It skips duplicate CTest runs only when a fresh
`./scripts/build-agent.sh` stamp matches the working tree and `HEAD`.

## What Each Layer Guarantees and Trusted Computing Base

Each verification layer proves or tests a distinct boundary. Keeping these
boundaries explicit prevents false assurance claims.

| Layer | Scope | Method | Trust Base |
| --- | --- | --- | --- |
| Spec to Model | All inputs obey spec | Lean 4 proof | Lean, `.tsv` audit |
| Model to IR | IR matches model | Lean 4 proof | Lifter, `clang` |
| C17 to QEMU | Binary matches vectors | QEMU run | QEMU, LLVM |
| Docs to Code | Rules link to code | Sphinx-Needs | `docs.audit` |

Our Trusted Computing Base (TCB) includes the Lean 4 kernel, `tools/llvm-lean/`,
the `clang` frontend, the LLVM machine-code backend, QEMU device models, and
manual specification reviews. Current proofs do not verify LLVM IR-to-assembly
lowering, physical silicon errata, or analog board timing. Hardware-in-the-loop
testing on Raspberry Pi 400 checks physical boot behavior beyond QEMU.

Some complex C routines sit outside the current fail-closed `tools/llvm-lean/`
subset, such as dynamic allocators or syscall dispatch loops. Those modules
still apply Layers 1 through 3: specifications, zero-`sorry` Lean refinement
proofs, and unmodified QEMU differential tests. We extend the audited lifter
subset only after manual semantic review and fail-closed negative tests.

## Hybrid Traceability

Top-level system and software requirements stay in Markdown under
`docs/20-system/` as architectural anchors. Each anchor notes where fine-grained
canonical hardware, POSIX.1-2024, or internal design requirements live inside
`formal/Canonical/` and `formal/Design/`.

Top-level `formal/ExportNeeds.lean` exports those fine-grained `SWR_` items into
`build/formal/needs.json`. Sphinx-Needs loads them into the main traceability
graph. Both `.lean` and `.c` files carry `need:: SWR_...` markers directly
beside the implementing logic. Separate `VER_` items record Lean refinement and
IR equivalence proofs (`formal` tag) alongside QEMU differential checks
(`integration` tag). User-space components target compatibility with interfaces
from POSIX.1-2024 (IEEE Std 1003.1-2024 / ISO/IEC/IEEE 9945:2026). POSIX® is a
registered trademark of the Institute of Electrical and Electronic Engineers,
Inc.

For exact directory layout, traceability mechanics, QEMU differential rules, and
the lifter contract, refer to [Formal Verification
Specification](../60-verification/formal-verification.md). For all formal,
POSIX.1-2024, LLVM C, and traceability coverage reports, refer to [Verification
Coverage Tests and Reports](../60-verification/coverage.md). Also refer to
{need}`WDR_0017`, {need}`ADR_0063`, {need}`ADR_0064`, {need}`ADR_0065`,
{need}`ADR_0066`, and [Roadmap](../records/ROADMAP.md).
