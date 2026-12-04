---
name: arm64-bcm2711-hw
description: >-
  Write and audit 64-bit Arm (AArch64) and BCM2711 hardware bring-up code
  against canonical Arm, Raspberry Pi, and ABI specifications. Use this skill
  when you write or review arm64 boot assembly, exception vectors, VMSAv8-64
  page tables, GIC-400 interrupt routing, Generic Timer setup, PL011 UART code,
  BCM2711 MMIO or Mailbox interfaces, or AArch64 syscall and ELF ABI code.
---

# Arm64 and BCM2711 Hardware Reference

Trademark notice: Arm® and Cortex® are registered trademarks of Arm Limited (or
its subsidiaries or affiliates) in the US and/or elsewhere. Raspberry Pi® is a
registered trademark of Raspberry Pi Ltd. Broadcom® is a registered trademark of
Broadcom Inc. PCIe® is a registered trademark of PCI-SIG. This skill is not a
certification, and it implies no endorsement by Arm Limited, Raspberry Pi Ltd,
Broadcom Inc., or PCI-SIG.

Use this skill to write and review `arm64` kernel, ABI, and BCM2711 platform
code. It routes to canonical specification PDFs and reference portals. It has no
specification prose. Two data files do the routing:

- `references/arm64-bcm2711-url-map.md`: root specification catalog, document
  identifiers, canonical URLs, and chapter indexes.
- `references/arm64-bcm2711-manifest.tsv`: factual index of chapters, system
  registers, MMU bits, interrupt identifiers, MMIO offsets, Mailbox tags, and
  ABI rules with their canonical URLs.

## Target Specifications

Every `arm64` hardware constant and programming sequence must trace to one of
these root documents:

| Spec ID | Document | Document ID |
| --- | --- | --- |
| `ARM_ARM` | Arm Architecture Reference Manual for A-profile | `DDI 0487` |
| `GICV2_ARCH` | Arm GIC Architecture Specification v2.0 | `IHI 0048B.b` |
| `GIC400_TRM` | Arm CoreLink GIC-400 TRM | `DDI 0471B` |
| `PL011_TRM` | Arm PrimeCell UART (PL011) TRM | `DDI 0183G` |
| `BCM2711_PERIPH` | BCM2711 ARM Peripherals | `BCM2711` |
| `AAPCS64` | Procedure Call Standard for Arm 64-bit | `IHI 0055` |
| `AAELF64` | ELF for the Arm 64-bit Architecture | `IHI 0056` |
| `RPI_MBOX` | Raspberry Pi Mailbox Property Interface | `RPI-MBOX` |

Refer to `references/arm64-bcm2711-url-map.md` for canonical root URLs.

## Specification Lookup Workflow

Follow these steps before you write or review `arm64` hardware code.

### Step 1: Resolve Register and Bit Facts

1. Find the target register, bitfield, or interrupt ID in
   `references/arm64-bcm2711-manifest.tsv`.
2. Record the `spec_id`, `section`, and `factual_value` from that row.
3. For chapter-level rules, examine `references/arm64-bcm2711-url-map.md` and
   open only the cited section in the root document.
4. Never trust QEMU or mock behavior alone. Verify every offset, bit position,
   and barrier order against the manifest and root specification.

### Step 2: Check Microkernel Placement

Keep `arm64` placement strict under `CNV_0007`:

- Ring 0 (`kernel/arch/arm64/`) owns EL3/EL2 to EL1 drop, exception vectors,
  VMSAv8-64 page tables, GIC-400 routing, Generic Timer, early PL011 console,
  and `svc #0` syscall dispatch.
- Ring 3 (`servers/`) owns peripheral device drivers such as USB, storage,
  network, GPIO, and Mailbox clients through `CAP_SYS_INTR`, `VMMapMMIO`, and
  IRQ pulses.

### Step 3: Run Skill Validation Gates

Run the offline validator before you commit `arm64` or skill changes:

```bash
python3 docs/skills/arm64-bcm2711-hw/scripts/validate_skill.py --audit-repo
```

## Hardware Implementation Checklists

### Exception Levels and Boot Bring-Up (`ARM_ARM` D1)

- Check `CurrentEL` bits `[3:2]` at reset. Handle entry from EL3 (`3`), EL2
  (`2`), and EL1 (`1`).
- Mask `MPIDR_EL1` with `0xFF00FFFFFF` (`Aff3`, `Aff2`, `Aff1`, `Aff0`) to park
  secondary cores cleanly.
- When you drop from EL3 to EL1, program `SCR_EL3` (`RW=1`, `NS=1`),
  `CNTHCTL_EL2` (`EL1PCTEN=1`, `EL1PCEN=1`), `CNTVOFF_EL2 = 0`, `HCR_EL2`
  (`RW=1`), and `SPSR_EL3` (`EL1h` with `DAIF` masked).
- Align `VBAR_EL1` to 2048 bytes (`2^11`). Each of the 16 vector slots has a
  fixed size of 128 bytes.
- Enable FP/SIMD access in `CPACR_EL1` (`FPEN = 0b11`) before any C code uses
  SIMD registers.

### VMSAv8-64 MMU and W^X (`ARM_ARM` D5)

- Program `MAIR_EL1` before you enable the MMU: Normal Write-Back (`0xFF`) and
  Device-nGnRnE (`0x00`).
- Program all active `TCR_EL1` fields: `T0SZ`, `IRGN0`, `ORGN0`, `SH0`, `TG0`,
  `IPS`, and either `EPD1=1` (when TTBR1 is unused) or valid `T1SZ`, `IRGN1`,
  `ORGN1`, `SH1`, and `TG1`.
- Set `PXN` (bit 53) and `UXN` (bit 54) on every MMIO, data, stack, and BSS
  mapping. Keep kernel code read-only and executable.
- Issue `dsb ish`, `tlbi vmalle1`, `dsb ish`, and `isb` around `SCTLR_EL1.M`
  activation so that stale TLB entries never survive.

### GIC-400 Interrupt Controller (`GICV2_ARCH`, `GIC400_TRM`, `BCM2711_PERIPH`)

- Map BCM2711 GIC-400 Distributor at `0xFF841000` and CPU interface at
  `0xFF842000`.
- Read `GICD_TYPER.ITLinesNumber` (`bits [4:0]`) to compute implemented banks
  (`(ITLinesNumber + 1) * 32`, clamped at 1020) before clearing `GICD_ICENABLER`
  and `GICD_ICPENDR`.
- Convert every BCM2711 GIC SPI number to a GIC INTID with `INTID = 32 + SPI`.
  For example, USB DWC2 SPI `73` is INTID `105`.
- Mask `GICC_IAR` with `0x3FF`. Treat IDs `1020` to `1023` (especially `1023`)
  as spurious interrupts and do not write `GICC_EOIR` for spurious IDs.

### Generic Timer (`ARM_ARM` D11)

- Read the counter frequency from `CNTFRQ_EL0`.
- Use Non-Secure Physical Timer (`CNTP_*_EL0`) on GIC PPI `30` (or Virtual Timer
  `CNTV_*_EL0` on PPI `27`).
- Reload `CNTP_TVAL_EL0` or advance `CNTP_CVAL_EL0` inside the timer IRQ handler
  before you acknowledge `GICC_EOIR`.

### PrimeCell PL011 UART (`PL011_TRM`, `BCM2711_PERIPH` Ch. 11)

- Map BCM2711 UART0 (PL011) at `0xFE201000` (bus address `0x7E201000`).
- Wait for `UARTFR.BUSY` (bit 3) to clear before you disable `UARTCR`.
- Verify `UARTCR` control bits: `UARTEN` is bit 0 (`0x001`), `TXE` is bit 8
  (`0x100`), and `RXE` is bit 9 (`0x200`).
- Program 115200 baud for the 48 MHz UART clock with `UARTIBRD = 26` and
  `UARTFBRD = 3`, then set `UARTLCR_H` (`FEN = bit 4`, `WLEN = 8-bit`).

### AArch64 ABI and Syscall Wrappers (`AAPCS64`, `AAELF64`)

- Pass syscall arguments in `x0` to `x5` and the syscall number in `x8`, then
  execute `svc #0`.
- Use `"+r"(_a0)` (read-write) in inline assembly for every syscall wrapper with
  one or more arguments. Never use `"=r"(_a0)` because the compiler can drop the
  input argument value.
- Maintain 16-byte stack pointer alignment at every public function entry and
  exception boundary.
- Never assume an existing `arm64` HAL stub or shared struct is ABI-complete
  because it compiles. Before you connect a portable core module (`signal`,
  `shm`, `smp`, or `ld.so`), compare `kernel/arch/arm64/` and `libc/arch/arm64/`
  side-by-side against `x86-64`.
- Verify each shared frame size with `_Static_assert`. Confirm link-register
  (`x30`) returns, `TPIDR_EL0` self-pointer dereference, `SPSR_EL1`
  sanitization, and return-to-user signal delivery hooks.

## Copyright and Originality Rules

- Write goal-oriented wording such as "targets interfaces from Armv8-A" or
  "targets BCM2711 hardware registers". Never claim certification or official
  conformance.
- Write all comments, code, and documents in original words. Never copy prose or
  tables verbatim from Arm, Raspberry Pi, or Broadcom PDFs.
- Keep trademark and non-endorsement notices in public documents that name these
  standards or platforms.

## Gotchas

- Never paste PDF text into the conversation context. Look up the row in
  `references/arm64-bcm2711-manifest.tsv` and cite its `spec_id`, `section`, and
  canonical URL.
- BCM2711 legacy bus addresses (`0x7E000000`) map to ARM physical addresses at
  `0xFE000000` in Low Peripheral mode. Always verify which address space a
  register or DMA descriptor requires.
- BCM2711 GIC SPI numbers in the peripheral manual are zero-based SPI offsets,
  not raw GIC INTIDs. Always add `32` for GIC-400 programming.
- In AArch64 scalar FP inline assembly with `"w"` constraints, always use `%d0`
  (double) or `%s0` (float) operand modifiers. Bare `%0` expands to `v0` and
  fails assembly. Also use `__asm__ volatile` for rounding-mode-dependent FP
  instructions.
- QEMU `-M raspi4b` does not exit on `-machine dumpdtb=...` (unlike `-M virt`).
  It boots and spins forever. Read BCM2711 addresses and GIC SPIs from
  `references/arm64-bcm2711-manifest.tsv` instead of dumping a DTB from QEMU.
- Confirm that each `arm64` cache or barrier helper has active call sites with
  `grep -rn`. QEMU TCG hides missing I-cache maintenance, but real BCM2711
  hardware traps. Enable `SCTLR_EL1.UCT` (bit 15) and `SCTLR_EL1.UCI` (bit 26)
  for EL0 `CTR_EL0` reads and `dc cvau`/`ic ivau`.
- Pass `-z max-page-size=4096` to `ld.lld` on AArch64 shared-object and PIE
  links because `ld.lld` defaults to 64 KiB alignment on AArch64.
