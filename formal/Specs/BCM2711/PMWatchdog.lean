-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

import Specs.Common
import Specs.Trace

/-!
BCM2711 Power Management (PM) hardware watchdog specification derived from
`arm64-bcm2711-hw` (`BCM2711_PERIPH` Sec 1.2: `BCM2711_PM_BASE`,
`BCM2711_PM_RSTC`, `BCM2711_PM_WDOG`).
-/

namespace Specs.BCM2711.PMWatchdog

-- manifest:: BCM2711_PM_BASE
/-- Low-peripheral ARM physical base of the BCM2711 PM block. -/
def pmBase : BitVec 64 := 0xFE100000#64

/-- Byte offset of `PM_RSTC` from `pmBase`. -/
def pmRstcOffset : BitVec 64 := 0x01C#64

/-- Byte offset of `PM_WDOG` from `pmBase`. -/
def pmWdogOffset : BitVec 64 := 0x024#64

-- manifest:: BCM2711_PM_RSTC
/-- Physical address of `PM_RSTC` (`0xFE10001C`). -/
def pmRstcAddr : BitVec 64 := pmBase + pmRstcOffset

-- manifest:: BCM2711_PM_WDOG
/-- Physical address of `PM_WDOG` (`0xFE100024`). -/
def pmWdogAddr : BitVec 64 := pmBase + pmWdogOffset

-- manifest:: BCM2711_PM_RSTC PM_PASSWORD
/-- Required upper-byte write key (`0x5A` in bits `[31:24]`). -/
def pmPassword : BitVec 32 := 0x5A000000#32

/-- Mask selecting the upper-byte password field `[31:24]`. -/
def pmPasswordMask : BitVec 32 := 0xFF000000#32

/-- Mask selecting `PM_RSTC.WRCFG` bits `[5:4]`. -/
def pmRstcWrcfgMask : BitVec 32 := 0x00000030#32

/-- Mask clearing `PM_RSTC.WRCFG` bits `[5:4]`. -/
def pmRstcWrcfgClr : BitVec 32 := 0xFFFFFFCF#32

-- manifest:: BCM2711_PM_RSTC WRCFG_FULL_RESET
/-- `WRCFG` value requesting a full SoC reset (`1 << 5 = 0x20`). -/
def pmRstcWrcfgFullReset : BitVec 32 := 1#32 <<< 5

-- manifest:: BCM2711_PM_WDOG ticks_per_sec
/-- Watchdog tick rate in ticks per second (`65536 Hz`). -/
def pmWdogTicksPerSec : Nat := 65536

-- manifest:: BCM2711_PM_WDOG max_20bit
/-- Maximum 20-bit watchdog terminal count (`0xFFFFF`). -/
def pmWdogMaxTicks : BitVec 32 := 0x000FFFFF#32

/-- Short terminal count used for immediate SoC reset (`2` ticks). -/
def pmWdogRebootTicks : BitVec 32 := 2#32

/-- Normative 20-bit watchdog tick calculation with zero/overflow clamping. -/
def specExpectedTicks (seconds : BitVec 32) : BitVec 32 :=
  let raw : Nat := seconds.toNat * pmWdogTicksPerSec
  if seconds == 0#32 || raw > pmWdogMaxTicks.toNat then
    pmWdogMaxTicks
  else
    BitVec.ofNat 32 raw

/-- Every MMIO write to PM watchdog registers must carry `pmPassword`. -/
def hasValidPassword (ev : Specs.MemEvent) : Prop :=
  match ev with
  | .mmioWrite addr val =>
    (addr = pmWdogAddr ∨ addr = pmRstcAddr) →
      val &&& pmPasswordMask = pmPassword
  | _ => True

/-- BCM2711 `PM_RSTC` hardware read-back: write-only bits `[31:24]` read 0. -/
def validRstcReadback (initRstc : BitVec 32) : Prop :=
  initRstc &&& pmPasswordMask = 0#32

/-- Normative specification for a `kick` MMIO and barrier sequence. -/
def specValidKickTrace
    (seconds : BitVec 32) (initRstc : BitVec 32)
    (tr : List Specs.MemEvent) : Prop :=
  let ticks := specExpectedTicks seconds
  let expectedWdog := pmPassword ||| ticks
  let expectedRstc :=
    pmPassword ||| (initRstc &&& pmRstcWrcfgClr) ||| pmRstcWrcfgFullReset
  tr = [
    .mmioWrite pmWdogAddr expectedWdog,
    .mmioRead pmRstcAddr initRstc,
    .mmioWrite pmRstcAddr expectedRstc,
    .barrier .dsbSy
  ] ∧
  (∀ ev ∈ tr, hasValidPassword ev) ∧
  1 ≤ ticks.toNat ∧ ticks.toNat ≤ pmWdogMaxTicks.toNat ∧
  (expectedRstc &&& pmRstcWrcfgMask = pmRstcWrcfgFullReset) ∧
  (expectedRstc &&& 0x00FFFFCF#32 = initRstc &&& 0x00FFFFCF#32)

/-- Normative specification for an immediate SoC reset sequence. -/
def specValidRebootTrace (tr : List Specs.MemEvent) : Prop :=
  tr = [
    .mmioWrite pmWdogAddr (pmPassword ||| pmWdogRebootTicks),
    .mmioWrite pmRstcAddr (pmPassword ||| pmRstcWrcfgFullReset),
    .barrier .dsbSy
  ] ∧
  (∀ ev ∈ tr, hasValidPassword ev)

/-- Fine-grained `SWR_BOOT_*` items derived from `SWR_BOOT_0007`. -/
def pmWatchdogNeeds : List Specs.FormalNeed :=
  [ { id := "SWR_BOOT_0012"
      needType := "swr"
      title := "Clamp BCM2711 PM watchdog timeout to 20-bit safe range"
      content :=
        "The arm64 PM watchdog kick must convert seconds at 65536 ticks per " ++
        "second and clamp zero or oversized requests to 0xFFFFF."
      status := "active"
      derives := ["SWR_BOOT_0007"]
      traces := ["WDR_0017", "ADR_0063"]
      tags := []
      posix := ""
      sourceFile := "formal/Specs/BCM2711/PMWatchdog.lean" },
    { id := "SWR_BOOT_0013"
      needType := "swr"
      title := "Frame BCM2711 PM watchdog writes with PM_PASSWORD key"
      content :=
        "Every write to PM_WDOG (0xFE100024) and PM_RSTC (0xFE10001C) must " ++
        "set PM_PASSWORD (0x5A000000) in bits [31:24]."
      status := "active"
      derives := ["SWR_BOOT_0007"]
      traces := ["WDR_0017", "ADR_0063"]
      tags := []
      posix := ""
      sourceFile := "formal/Specs/BCM2711/PMWatchdog.lean" },
    { id := "SWR_BOOT_0014"
      needType := "swr"
      title := "Preserve non-WRCFG PM_RSTC bits on BCM2711 watchdog kick"
      content :=
        "The arm64 PM watchdog kick must read PM_RSTC, clear bits [5:4] " ++
        "with 0xFFFFFFCF, keep other lower bits, and set WRCFG_FULL_RESET."
      status := "active"
      derives := ["SWR_BOOT_0007"]
      traces := ["WDR_0017", "ADR_0063"]
      tags := []
      posix := ""
      sourceFile := "formal/Specs/BCM2711/PMWatchdog.lean" },
    { id := "SWR_BOOT_0015"
      needType := "swr"
      title := "Order BCM2711 PM watchdog MMIO writes before dsb sy barrier"
      content :=
        "Both arm64 PM watchdog kick and immediate two-tick reboot must " ++
        "write PM_WDOG before PM_RSTC and finish with a dsb sy barrier."
      status := "active"
      derives := ["SWR_BOOT_0007"]
      traces := ["WDR_0017", "ADR_0063"]
      tags := []
      posix := ""
      sourceFile := "formal/Specs/BCM2711/PMWatchdog.lean" } ]

end Specs.BCM2711.PMWatchdog
