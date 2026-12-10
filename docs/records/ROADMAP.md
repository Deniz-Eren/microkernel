# Roadmap

## Purpose

Record planned milestones and roadmap entries (`roadmap`) for `microkernel`.

## Structure

Put roadmap items in priority sequence and connect them to affected
specifications through `:traces:`.

## Format Rules

- Normative specifications and records must not connect to `RDM_` items.
- Move completed or canceled roadmap items verbatim to [HISTORY.md](HISTORY.md)
  with status `done` or `cancelled`.

```{needtable} All roadmap items
:types: roadmap
:filter: docname == 'records/ROADMAP'
:columns: id; title; status; traces as "Traces to"; traces_back as "Traced by"
```

### RDM_0011 — Post-POSIX runtime utilities and third-party user-space tools

```{roadmap} Post-POSIX runtime utilities and third-party user-space tools
---
id: RDM_0011
status: open
traces: >
  WDR_0012, BDR_0003, BDR_0004, ADR_0002, ADR_0054, SYS_LIBC_0001
---

Add post-POSIX runtime utilities in two groups. Make OS-native Ring 3 utilities
in the repository: `ldd` through `/boot/ld.so`, `ldconfig` in `bin/`, `getent`
in `bin/`, and built-in `C.UTF-8` locale data in `libc` ({need}`WDR_0012`,
{need}`BDR_0003`). Make out-of-tree CMake ports for third-party user-space
tools: `zic`, `zdump`, and `tzselect` from IANA `tzcode`, and `tar` from
`libarchive` (`bsdtar`). CMake downloads their archives during the build and
does not keep upstream source in git ({need}`WDR_0012`, {need}`BDR_0004`,
{need}`ADR_0054`).
```

### RDM_0012 — Full POSIX.1-2024 utility compatibility

```{roadmap} Full POSIX.1-2024 utility compatibility
---
id: RDM_0012
status: open
traces: >
  BDR_0003, SYS_LIBC_0001
---

Add and do tests for all POSIX.1-2024 (Issue 8) utilities from the
`tests/posix/issue8-manifest.tsv` manifest. Each utility gets a task in
`docs/records/TASKS.md`. That task includes options, operands, synopsis lines,
`stdin`, `stdout`, `stderr`, input files, output files, environment parameters,
asynchronous signals, and exit status.
```

### RDM_0013 — Full-screen editors and terminal multiplexers

```{roadmap} Full-screen editors and terminal multiplexers
---
id: RDM_0013
status: open
traces: >
  WDR_0012, BDR_0003, BDR_0004, ADR_0002, ADR_0054, ADR_0060, SYS_LIBC_0001,
  SYS_IPC_0001
---

Bring up Vim, tmux, and Neovim in Ring 3 over the existing PTY and socket
services. Harden the ttyserv line discipline and add `fsync`, `wcwidth`,
`wcswidth`, and a `terminfo` database first. Build Vim through ncurses, then
tmux, then Neovim with PUC Lua 5.1. Verify each tool over SSH and nested PTYs
({need}`WDR_0012`, {need}`ADR_0060`).
```

### RDM_0008 — Platform abstraction and the 64-bit ARM (arm64) target

```{roadmap} Platform abstraction and the 64-bit ARM (arm64) target
---
id: RDM_0008
status: open
traces: >
  ADR_0024, SYS_BOOT_0001, SYS_MEM_0001, SYS_PROC_0001, SYS_IPC_0001,
  SYS_LIBC_0001
---

Keep `x86-64` as the full-system target and isolate architecture code in
`x86-64` and `arm64` platform folders. The `arm64` kernel-only build operates on
QEMU `-M raspi4b` with the `EL1` boot, `TTBR0`/`TTBR1`, GIC, and Generic Timer.
Extend the `arm64` target to Ring 3 user space with `EL0`, `svc #0`, and
`TPIDR_EL0`. Add the MMIO `PL011` UART for QEMU `virt` with no 32-bit `x86`
({need}`ADR_0024`).
```

### RDM_0010 — QEMU-first ARM64 startup and automatic Raspberry Pi 400 HIL

```{roadmap} QEMU-first ARM64 startup and automatic Raspberry Pi 400 HIL
---
id: RDM_0010
status: open
traces: >
  ADR_0024, ADR_0061, WDR_0011, SYS_BOOT_0001, SYS_MEM_0001, SYS_PROC_0001,
  SYS_IPC_0001
---

Start the ARM64 (BCM2711) port in QEMU `-M raspi4b` behind a selectable
`ConsoleBackend` with PL011 UART first. Arm the BCM2711 hardware watchdog at
`_start` (`0xFE10001C` / `0xFE100024`) and expose `arm64_watchdog_kick()` and
`arm64_watchdog_reboot_now()` helpers. Add the USB 2.0 and CDC-ACM protocol
module in Ring 3 ({need}`ADR_0061`). Add the Synopsys DWC2 core driver and the
BCM2711 adapter as Ring 3 processes. Build the board-neutral `tools/hil/` runner
with pluggable `watchdog` and `uhubctl` reboot backends. Set `reboot_mode:
watchdog` active for the Pi 400 over a single direct USB-C cable. Configure the
Pi 400 one time through SSH and verify direct USB-C `RPIBOOT`. Pass the
four-step manual exit gate, then run bare-metal driver development (VideoCore
Mailbox HDMI framebuffer, PCIe root complex, and VL805 xHCI) through the
four-step workflow ({need}`WDR_0011`, {need}`ADR_0024`).
```

### RDM_0014 — Provable microkernel with Lean 4, QEMU, and LLVM IR proofs

```{roadmap} Provable microkernel with Lean 4, QEMU, and LLVM IR proofs
---
id: RDM_0014
status: open
traces: >
  WDR_0017, ADR_0063, ADR_0064, ADR_0065, BDR_0003, SYS_DOCS_0001,
  SYS_BOOT_0001, SYS_MEM_0001, SYS_PROC_0001, SYS_IPC_0001, SYS_LIBC_0001
---

Build a provable implementation of `microkernel` through a top-level `formal/`
workspace built out-of-source into `build/formal/`. Derive minimal Lean 4
specifications in `formal/Canonical/` from the canonical hardware and
POSIX.1-2024 reference skills (`arm64-bcm2711-hw`, `posix-issue8-os-dev`,
`usb-device-host`) and audit constants against their `.tsv` manifests. Colocate
internal design specifications, design models, zero-`sorry` proofs, and vector
exporters under `formal/Design/`.

Use hybrid traceability with top-level Markdown `SWR_` anchors and fine-grained
Lean-exported `SWR_` tags in `.lean` and `.c` files. Verify runtime behavior
with Lean-generated test vectors in unmodified QEMU, and close the compiler gap
with the fail-closed `tools/llvm-lean/` LLVM IR lifter.

Planned rollout phases (converted into specific tasks when each phase starts):

1. **Phase 1 — Pilot 1 (complete):** `kernel/arch/arm64/watchdog.c` validates
   the full four-layer pipeline from canonical hardware constants through
   zero-`sorry` refinement proofs, LLVM IR equivalence proofs, and QEMU `-M
   raspi4b` differential vectors.
2. **Phase 2 — Hardware drivers and architecture HAL:** Expand to additional
   `arm64` drivers (PL011 UART, Generic Timer, GIC-400 interrupt routing,
   VMSAv8-64 page-table builders, and BCM2711 mailbox routines) and `x86-64`
   low-level boundaries.
3. **Phase 3 — Ring 0 microkernel invariants:** Verify core freestanding
   algorithms in `kernel/core/` (priority scheduling, synchronous IPC bounds,
   `W^X` virtual memory rules, and capability checks) while keeping the Ring 0
   microkernel boundary strict (`CNV_0007`).
4. **Phase 4 — Ring 3 servers, `libc`, and utilities:** Expand into
   `formal/Design/Servers/`, `formal/Design/Libc/`, and `formal/Design/Bin/` for
   IPC state machines, USB and network parsers, and `libc` routines. Cover
   user-space components targeting compatibility with interfaces from
   POSIX.1-2024 ({need}`WDR_0017`, {need}`ADR_0063`, {need}`ADR_0064`,
   {need}`ADR_0065`, {need}`BDR_0003`).
```
