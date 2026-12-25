# Microkernel — Freestanding 64-Bit Microkernel

Microkernel is a preemptive, real-time 64-bit operating system in freestanding
C17 that targets `x86-64` and `arm64`. The Ring 0 kernel stays small for
low-latency scheduling and synchronous IPC. System servers, filesystems, device
drivers, and utilities operate as isolated Ring 3 processes. User space targets
compatibility with interfaces from **POSIX.1-2024 (IEEE Std 1003.1-2024 /
ISO/IEC/IEEE 9945:2026)**.

The project connects a repeatable **Podman** container, bidirectional
**Sphinx-Needs** traceability, and headless **QEMU** testbeds. It also adds four
automated coverage suites and **Lean 4** formal verification with **LLVM IR**
equivalence proofs. For full user, programmer, and administrator instructions,
refer to the [Microkernel Manual](docs/manual/index.md).

## System Architecture

Ring 0 keeps only privileged hardware and address-space mechanisms: 256-level
SMP priority scheduling, synchronous and scatter-gather IPC, threads with TLS
and futexes, signals, clocks, timers, `W^X` and copy-on-write virtual memory,
IRQ-to-pulse routing, and fast syscalls. The `x86-64` and `arm64` targets share
the same `kernel/core/` subsystems behind isolated platform HALs.

All other OS functions stay in isolated Ring 3 processes. `sysproc` keeps the
service name registry, and `vfsserv`, `pipeserv`, `sockserv`, `ipcserv`,
`ttyserv`, `rtcdrv`, `blkdrv`, `netserv`, and `usbserv` operate `/dev/*`
endpoints through IPC. User programs link dynamically against shared `libc.so`
through the freestanding Ring 3 loader `/boot/ld.so`.

```mermaid
flowchart TD
    subgraph R3_APP["Ring 3: Shell, Utilities, and Ports"]
        direction TB
        SH["/boot/sh and POSIX.1-2024<br/>XCU Utilities"]
        PORTS["Sysroot Ports<br/>OpenSSH, OpenSSL, zlib, tzcode, tar"]
        LD["Dynamic Runtime<br/>/boot/ld.so and libc.so"]
        SH --> LD
        PORTS --> LD
    end

    subgraph R3_SRV["Ring 3: Isolated System Servers and Drivers"]
        direction TB
        CORE["Core: sysproc, vfsserv,<br/>pipeserv, sockserv, ipcserv"]
        DRV["Drivers: ttyserv, rtcdrv,<br/>blkdrv, netserv, usbserv"]
        CORE ~~~ DRV
    end

    subgraph R0["Ring 0: Small Microkernel (x86-64 and arm64)"]
        K["SMP Scheduler | IPC | W^X VMM<br/>Threads, Signals, Clocks | IRQs"]
    end

    subgraph HW["Hardware and Emulated Platforms"]
        PLAT["x86-64 and arm64 Targets<br/>(QEMU and Bare-Metal Boards)"]
    end

    LD -->|"syscall / SendMsg"| K
    K <-->|"IPC Channels and Pulses"| R3_SRV
    K <-->|"MMU, Timer, Interrupts"| PLAT
    DRV -.->|"Gated MMIO, DMA, Port I/O"| PLAT
```

For full architecture information, refer to [System
Architecture](docs/manual/architecture/index.md), [Device
Drivers](docs/manual/drivers/index.md), the [Security
Guide](docs/manual/security/index.md), and [System
Context](docs/00-overview/context.md).

## User Space and Functions

The `x86-64` and `arm64` targets operate the full Ring 3 system. Command syntax,
library APIs, and syscall contracts stay in the [Microkernel
Manual](docs/manual/index.md):

- **Interactive shell and XCU utilities:** `/boot/sh` gives POSIX.1-2024 scripts
  and job control with all 108 Base XCU utilities. Storage spans read-only
  `/boot`, writable `/tmp` (`tmpfs`), and disk-backed `/mnt` (`ext2` through
  Ring 3 `blkdrv`). Refer to [First
  Boot](docs/manual/getting-started/first-boot.md) and the [Utilities
  Reference](docs/manual/utilities/index.md).
- **C17 and POSIX.1-2024 libraries:** Freestanding `libc` (`libc.so` and
  `libc.a`) and `/boot/ld.so` (`ldd`, `ldconfig`) target all 70 Base C headers
  and 1037 Base C interfaces. The library includes pthreads, signals, sockets,
  PTYs, `<math.h>`, and UTF-8 locales. Refer to the [Programming
  Guide](docs/manual/programming/index.md) and the [Traceability
  Matrix](docs/60-verification/traceability.md).
- **Network services, OpenSSH, and sysroot ports:** Ring 3 `netserv` controls
  network hardware and TCP/IP sockets on `x86-64` and `arm64`. Out-of-tree CMake
  ports build `zlib`, OpenSSL 3, IANA `tzcode`, `libarchive` (`tar`), and
  OpenSSH (`sshd`, `ssh-keygen`) for the two targets. Refer to [Networking and
  OpenSSH](docs/manual/administration/networking-and-ssh.md) and [Third-Party
  Notices](docs/THIRD-PARTY-NOTICES.md).
- **Ring 3 services and out-of-tree SDK:** Native headers under `include/`
  (`<sys/ipc.h>`, `<sys/intr.h>`, `<sys/vm.h>`) let isolated Ring 3 servers
  control hardware through `CAP_SYS_INTR` pulses, MMIO, and DMA. Host Debian SDK
  packages (`microkernel-dev-<arch>_<ver>_all.deb`) let external developers
  build standalone Ring 3 servers outside this repository. Refer to [Out-of-Tree
  SDK Development](docs/manual/getting-started/sdk-development.md), [Device
  Drivers](docs/manual/drivers/index.md), and [System
  Calls](docs/manual/programming/syscalls/index.md).

## Fast Start

Your host must have only **Podman**. The first `./scripts/env.sh` command makes
the pinned container image from `Containerfile`.

```bash
# Build x86-64 or arm64 and boot interactively into /boot/sh (Ctrl-A X exits)
./scripts/env.sh build
./scripts/env.sh run
./scripts/env.sh --arch arm64 run

# Build Lean 4 formal proofs and HTML documentation
./scripts/env.sh formal
./scripts/env.sh docs

# Build host-side Debian SDK packages (.deb) for out-of-tree Ring 3 development
./scripts/env.sh package
./scripts/env.sh --arch arm64 package

# Do the full verification gate (format, text, STE, builds, QEMU, lint, CTest)
./scripts/build-agent.sh
```

For setup steps, SSH login, and build options, refer to [Getting
Started](docs/manual/getting-started/index.md), [System
Administration](docs/manual/administration/index.md), the [cmake
skill](docs/skills/cmake/SKILL.md), and the [dev-environment
skill](docs/skills/dev-environment/SKILL.md).

## Closed-Loop Workflow and Traceability

Development operates as one repeatable **Blueprint -> Fabricator -> Testbed ->
Checks** loop governed by [AGENTS.md](AGENTS.md) and
[docs/skills/](docs/skills/).

```mermaid
flowchart TD
    AGENT["Author / AI Agent<br/>(AGENTS.md and docs/skills)"]
    BLUEPRINT["Blueprint and Specs<br/>(POSIX.1-2024, Sphinx-Needs, Lean 4)"]
    FABRICATOR["Fabricator<br/>(Podman, LLVM/Clang, CMake/Ninja)"]
    TESTBED["Testbed and Proofs<br/>(QEMU, Lean 4, llvm-lean, HIL)"]
    GATES["Quality Checks<br/>(format, STE, tidy,<br/>CTest, Sphinx -W)"]

    AGENT -->|"Change specs, proofs, and code"| BLUEPRINT
    BLUEPRINT -->|"Compile kernels, sysroot, docs"| FABRICATOR
    FABRICATOR -->|"Boot images and do proofs"| TESTBED
    TESTBED -->|"Check verdicts and metrics"| GATES
    GATES -->|"OK: commit / Error: repair"| AGENT
```

- **Symmetric four-step build:** CMake and LLVM/Clang compile freestanding C17
  into symmetric `build/x86-64/` and `build/arm64/` trees in four steps: sysroot
  headers, `libc` and `/boot/ld.so`, Ring 3 user space (`boot.tar`), and kernel
  images. Production `kernel.elf` and verification `kernel-test.elf` link from
  the same unmodified `kernel_objs` library. Refer to the [Codebase
  Map](docs/00-overview/codebase-map.md).
- **Bidirectional traceability:** Sphinx-Needs connects decisions (`BDR_`,
  `ADR_`, `WDR_`), requirements (`SYS_`, `SWR_`), design items (`ARC_`, `ICD_`,
  `COMP_`), and verification items (`VER_`) to in-code `need::` tags and
  Lean-exported `SWR_` records. Sphinx `-W` stops the build on broken links,
  missing tests, or untagged code. Refer to [Document Author
  Instructions](docs/00-overview/authoring.md) and the [Traceability
  Matrix](docs/60-verification/traceability.md).

## Formal Verification (Lean 4 and LLVM IR)

Standard tests examine only finite inputs. To examine hardware registers, bit
masks, memory barriers, and kernel invariants for all inputs, `microkernel` uses
a four-layer **Lean 4** pipeline in `formal/` (built out of source into
`build/formal/`):

1. **Canonical specifications (`formal/Canonical/`):** Minimal Lean 4
   specifications derived from clean-room reference skills (`arm64-bcm2711-hw`,
   `posix-issue8-os-dev`, `usb-device-host`) and audited against `.tsv`
   manifests.
2. **Design models and zero-`sorry` proofs (`formal/Design/`):** Colocated
   internal specs, bit-vector models, and refinement proofs that mirror the C17
   source tree with zero warnings and zero `sorry` statements.
3. **Unmodified QEMU differential vectors (`build/formal/vectors/`):**
   Deterministic test vectors exported from Lean 4 and executed by unmodified
   C17 binaries in QEMU with no host hardware mocks.
4. **Fail-closed LLVM IR proofs (`tools/llvm-lean/`):** A host C++ lifter
   translates compiled LLVM IR into Lean 4. Equivalence theorems then prove that
   compiled C functions agree with the design model bit for bit.

```mermaid
flowchart TD
    SKILL["Canonical Reference Skills<br/>(.tsv Hardware, API Manifests)"]
    CANON["formal/Canonical/<br/>Audited Lean 4 Specifications"]
    DESIGN["formal/Design/<br/>Specs, Models, Zero-sorry Proofs"]
    QEMU["Unmodified QEMU<br/>Differential Vector Replay"]
    LLVM["tools/llvm-lean/<br/>LLVM IR Lifter and IR == Model"]
    TRACE["Sphinx-Needs Traceability<br/>(Markdown + Lean SWR_ and VER_)"]

    SKILL -->|"manifest audit"| CANON
    CANON -->|"refinement proof"| DESIGN
    DESIGN -->|"export vectors"| QEMU
    DESIGN -->|"IR equivalence"| LLVM
    CANON --> TRACE
    DESIGN --> TRACE
    LLVM --> TRACE
    QEMU --> TRACE
```

Assurance claims stay explicit with a documented Trusted Computing Base (we do
not claim a verified compiler backend, verified silicon, or official standard
certification). Phase 1 (`arm64` BCM2711 watchdog) finished, and Phases 2 to 4
expand proofs across platform HALs, Ring 0 invariants, and Ring 3 modules. Refer
to [Formal Verification Methodology](docs/00-overview/formal-verification.md),
the [Formal Verification
Specification](docs/60-verification/formal-verification.md), the [Formal
Workspace Guide](formal/index.md), and the [Roadmap](docs/records/ROADMAP.md).

## Verification, Coverage, and Hardware-in-the-Loop

- **Headless QEMU testbeds:** Automated serial harnesses check `x86-64` and
  `arm64` boots. They do tests of SMP scheduling, IPC, signals, POSIX.1-2024
  `libc` and utilities, dynamic load, cold-boot `ext2` persistence, and
  end-to-end OpenSSH. Refer to the [QEMU Test
  Harness](docs/60-verification/qemu-harness.md).
- **Four automated coverage suites:** `formal.coverage` monitors all six formal
  pipeline boundaries. `posix.symbol_diff` compares sysroot headers, `libc`
  symbols, and XCU utilities against POSIX.1-2024 Base. `./scripts/env.sh
  coverage` makes on-demand LLVM C line and branch reports. `docs.audit` checks
  full Sphinx-Needs traceability. Refer to [Verification Coverage Tests and
  Reports](docs/60-verification/coverage.md).
- **Static analysis and boundary checks:** `./scripts/build-agent.sh` checks
  `clang-format`, `clang-tidy`, 80-column text rules, optional STE rules, and
  `arch.microkernel_boundary` (`CNV_0007`). Refer to
  [Conventions](docs/records/CONVENTIONS.md).
- **Hardware-in-the-Loop (HIL):** A board-neutral, QEMU-first workflow targets
  bare-metal hardware. The Raspberry Pi 400 (BCM2711) is the first hardware test
  platform, with RAM-boot through one USB-C cable and watchdog self-reset or
  `uhubctl` VBUS power control. Refer to the [HIL Test
  Document](docs/60-verification/hil-testing.md), the [Raspberry Pi 400 HIL
  Guide](docs/60-verification/hil-rpi400.md), and the [Raspberry Pi 400
  Manual](docs/manual/administration/raspberry-pi-400.md).

## Source Tree

- `include/` — shared Ring 0/Ring 3 microkernel UAPI and server IPC headers
- `kernel/` — Ring 0 freestanding C17 kernel (`arch/x86-64`, `arch/arm64`,
  `core/`)
- `libc/` — freestanding C17 and POSIX.1-2024 `libc` (versioned `libc.so` and
  `libc.a`) and `/boot/ld.so`
- `servers/` — isolated Ring 3 servers (`sysproc`, `vfsserv`, `pipeserv`,
  `sockserv`, `ipcserv`, `ttyserv`, `rtcdrv`, `blkdrv`, `netserv`, `usbserv`)
- `bin/` — Ring 3 command shell (`sh`) and POSIX.1-2024 XCU utilities
- `sdk/` — host Debian SDK packager (`microkernel-dev-<arch>`), CMake toolchain,
  `microkernel-<arch>-cc`, and standalone example server
- `formal/` — Lean 4 workspace (`Common/`, `Canonical/`, `Design/`, needs and
  coverage exporters)
- `tests/` — QEMU harnesses, Ring 0 and Ring 3 tests, POSIX checks, and boundary
  checks
- `docs/` — standalone [Microkernel Manual](docs/manual/index.md), Sphinx-Needs
  model, records, skills, and [AIR Validation
  Records](docs/70-validation/air/index.md)
- `boards/` — Hardware-in-the-Loop board configuration files
- `cmake/`, `iso/` — Clang target toolchains, port build files, and GRUB
  Multiboot2 configuration
- `config/`, `tools/`, `scripts/` — Sphinx extensions, `llvm-lean`, coverage,
  HIL, and STE tools, and container scripts
- `Containerfile` — repeatable Podman build, QEMU, and Lean 4 container image

For build outputs, virtual memory constants, and checklists, refer to the
[Codebase Map](docs/00-overview/codebase-map.md).

## Documentation Map

- **User and developer manual:** [Microkernel Manual](docs/manual/index.md) —
  [Getting Started](docs/manual/getting-started/index.md), [System
  Architecture](docs/manual/architecture/index.md), [System
  Administration](docs/manual/administration/index.md), [Device
  Drivers](docs/manual/drivers/index.md), [Programming
  Guide](docs/manual/programming/index.md), [Security
  Guide](docs/manual/security/index.md), and [Utilities
  Reference](docs/manual/utilities/index.md).
- **Formal verification and coverage:** [Formal Verification
  Methodology](docs/00-overview/formal-verification.md), [Formal Verification
  Specification](docs/60-verification/formal-verification.md), [Verification
  Coverage](docs/60-verification/coverage.md), and [Formal Workspace
  Guide](formal/index.md).
- **Traceability and architecture:** [Traceability Root](docs/index.md), [System
  Context](docs/00-overview/context.md), [Codebase
  Map](docs/00-overview/codebase-map.md), [AIR Validation
  Records](docs/70-validation/air/index.md),
  [Conventions](docs/records/CONVENTIONS.md),
  [ADRs](docs/30-architecture/adr/index.md),
  [BDRs](docs/10-product/bdr/index.md), and
  [WDRs](docs/00-overview/wdr/index.md).
- **Tests and HIL:** [QEMU Test Harness](docs/60-verification/qemu-harness.md),
  [HIL Test Document](docs/60-verification/hil-testing.md), and [Raspberry Pi
  400 HIL Guide](docs/60-verification/hil-rpi400.md).
- **Project records:** [Tasks](docs/records/TASKS.md),
  [Roadmap](docs/records/ROADMAP.md), [History](docs/records/HISTORY.md), and
  [Changelog](CHANGELOG.md).
- **AI agent governance:** [AGENTS.md](AGENTS.md) and project skills:

| Skill | Purpose |
| --- | --- |
| [cmake](docs/skills/cmake/SKILL.md) | Four-step build and CTest |
| [dev-environment](docs/skills/dev-environment/SKILL.md) | Podman container |
| [qemu-debug](docs/skills/qemu-debug/SKILL.md) | QEMU triage and symbols |
| [clang-format](docs/skills/clang-format/SKILL.md) | C source format |
| [clang-tidy](docs/skills/clang-tidy/SKILL.md) | C static analysis |
| [git](docs/skills/git/SKILL.md) | Commits and git hooks |
| [state-management](docs/skills/state-management/SKILL.md) | State records |
| [keepachangelog](docs/skills/keepachangelog/SKILL.md) | Changelog format |
| [create-skill](docs/skills/create-skill/SKILL.md) | Make new skills |
| [arm64-bcm2711-hw](docs/skills/arm64-bcm2711-hw/SKILL.md) | Arm64 / BCM2711 |
| [usb-device-host](docs/skills/usb-device-host/SKILL.md) | USB, DWC2, xHCI |

External skills:

| Skill | Purpose |
| --- | --- |
| [air][air-skill] | Architecture and implementation review |
| [raaml][raaml-skill] | Fault tree and FMEA analysis |
| [agent-scaffolding][agent-scaffolding-skill] | Agent governance scaffold |
| [docs-traceability-setup][docs-traceability-setup-skill] | Traceability |
| [posix-issue8-os-dev][posix-issue8-os-dev-skill] | POSIX.1-2024 guidance |

[air-skill]: https://github.com/Deniz-Eren/air
[raaml-skill]: https://github.com/Deniz-Eren/raaml
[agent-scaffolding-skill]:
  https://github.com/Deniz-Eren/agent-scaffolding
[docs-traceability-setup-skill]:
  https://github.com/Deniz-Eren/docs-traceability-setup
[posix-issue8-os-dev-skill]:
  https://github.com/Deniz-Eren/posix-issue8-os-dev

## License

The MIT License controls this project. Refer to [LICENSE.md](LICENSE.md).

Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>

### Trademarks

POSIX® is a registered trademark of the Institute of Electrical and Electronic
Engineers, Inc. Arm® and Cortex® are registered trademarks of Arm Limited.
Raspberry Pi® is a registered trademark of Raspberry Pi Ltd. Broadcom® is a
registered trademark of Broadcom Inc. PCIe® is a registered trademark of
PCI-SIG. USB® is a registered trademark of USB Implementers Forum, Inc.
Synopsys® and DesignWare® are registered trademarks of Synopsys, Inc. Intel® is
a registered trademark of Intel Corporation.

This project operates independently, targets interfaces from POSIX.1-2024 (IEEE
Std 1003.1-2024 / ISO/IEC/IEEE 9945:2026), and is not officially certified.

For third-party attributions, refer to
[docs/THIRD-PARTY-NOTICES.md](docs/THIRD-PARTY-NOTICES.md).
