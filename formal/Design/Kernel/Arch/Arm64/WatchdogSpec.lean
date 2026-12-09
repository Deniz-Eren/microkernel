-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

import Common.MemEvent
import Common.Trace
import Canonical.BCM2711.PMWatchdog

/-!
Internal microkernel design specification for `kernel/arch/arm64/watchdog.c`.
Refines `Canonical.BCM2711.PMWatchdog` hardware rules with microkernel timeout
clamping, `PM_RSTC` bit preservation, immediate two-tick reboot, and barrier
ordering contracts.
-/

namespace Design.Kernel.Arch.Arm64.WatchdogSpec

open Canonical.BCM2711.PMWatchdog

/-- Short terminal count used for immediate SoC reset (`2` ticks). -/
def pmWdogRebootTicks : BitVec 32 := 2#32

/-- Microkernel 20-bit watchdog tick clamping policy (zero/overflow -> max). -/
def specExpectedTicks (seconds : BitVec 32) : BitVec 32 :=
  let raw : Nat := seconds.toNat * pmWdogTicksPerSec
  if seconds == 0#32 || raw > pmWdogMaxTicks.toNat then
    pmWdogMaxTicks
  else
    BitVec.ofNat 32 raw

/-- Internal design specification for a `kick` MMIO and barrier sequence. -/
def specValidKickTrace
    (seconds : BitVec 32) (initRstc : BitVec 32)
    (tr : List Common.MemEvent) : Prop :=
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

/-- Internal design specification for an immediate SoC reset sequence. -/
def specValidRebootTrace (tr : List Common.MemEvent) : Prop :=
  tr = [
    .mmioWrite pmWdogAddr (pmPassword ||| pmWdogRebootTicks),
    .mmioWrite pmRstcAddr (pmPassword ||| pmRstcWrcfgFullReset),
    .barrier .dsbSy
  ] ∧
  (∀ ev ∈ tr, hasValidPassword ev)

/-- Internal design `SWR_BOOT_*` items derived from `SWR_BOOT_0007`. -/
def watchdogNeeds : List Common.FormalNeed :=
  [ { id := "SWR_BOOT_0012"
      needType := "swr"
      title := "Clamp BCM2711 PM watchdog timeout to 20-bit safe range"
      content :=
        "The arm64 PM watchdog kick must convert seconds at 65536 ticks per " ++
        "second and clamp zero or oversized requests to 0xFFFFF."
      status := "active"
      derives := ["SWR_BOOT_0007"]
      traces := ["WDR_0017", "ADR_0063", "ADR_0065"]
      tags := []
      posix := ""
      sourceFile := "formal/Design/Kernel/Arch/Arm64/WatchdogSpec.lean" },
    { id := "SWR_BOOT_0014"
      needType := "swr"
      title := "Preserve non-WRCFG PM_RSTC bits on BCM2711 watchdog kick"
      content :=
        "The arm64 PM watchdog kick must read PM_RSTC, clear bits [5:4] " ++
        "with 0xFFFFFFCF, keep other lower bits, and set WRCFG_FULL_RESET."
      status := "active"
      derives := ["SWR_BOOT_0007"]
      traces := ["WDR_0017", "ADR_0063", "ADR_0065"]
      tags := []
      posix := ""
      sourceFile := "formal/Design/Kernel/Arch/Arm64/WatchdogSpec.lean" },
    { id := "SWR_BOOT_0015"
      needType := "swr"
      title := "Order BCM2711 PM watchdog MMIO writes before dsb sy barrier"
      content :=
        "Both arm64 PM watchdog kick and immediate two-tick reboot must " ++
        "write PM_WDOG before PM_RSTC and finish with a dsb sy barrier."
      status := "active"
      derives := ["SWR_BOOT_0007"]
      traces := ["WDR_0017", "ADR_0063", "ADR_0065"]
      tags := []
      posix := ""
      sourceFile := "formal/Design/Kernel/Arch/Arm64/WatchdogSpec.lean" } ]

end Design.Kernel.Arch.Arm64.WatchdogSpec
