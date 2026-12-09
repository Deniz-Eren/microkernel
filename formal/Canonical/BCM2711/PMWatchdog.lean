-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

import Common.MemEvent
import Common.Trace

/-!
Canonical BCM2711 Power Management (PM) hardware watchdog specification derived
from `arm64-bcm2711-hw` (`BCM2711_PERIPH` Sec 1.2: `BCM2711_PM_BASE`,
`BCM2711_PM_RSTC`, `BCM2711_PM_WDOG`).
-/

namespace Canonical.BCM2711.PMWatchdog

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

/-- Every MMIO write to PM watchdog registers must carry `pmPassword`. -/
def hasValidPassword (ev : Common.MemEvent) : Prop :=
  match ev with
  | .mmioWrite addr val =>
    (addr = pmWdogAddr ∨ addr = pmRstcAddr) →
      val &&& pmPasswordMask = pmPassword
  | _ => True

/-- BCM2711 `PM_RSTC` hardware read-back: write-only bits `[31:24]` read 0. -/
def validRstcReadback (initRstc : BitVec 32) : Prop :=
  initRstc &&& pmPasswordMask = 0#32

/-- Canonical BCM2711 PM watchdog `SWR_` items derived from `SWR_BOOT_0007`. -/
def pmWatchdogNeeds : List Common.FormalNeed :=
  [ { id := "SWR_BOOT_0013"
      needType := "swr"
      title := "Frame BCM2711 PM watchdog writes with PM_PASSWORD key"
      content :=
        "Every write to PM_WDOG (0xFE100024) and PM_RSTC (0xFE10001C) must " ++
        "set PM_PASSWORD (0x5A000000) in bits [31:24]."
      status := "active"
      derives := ["SWR_BOOT_0007"]
      traces := ["WDR_0017", "ADR_0063", "ADR_0065"]
      tags := []
      posix := ""
      sourceFile := "formal/Canonical/BCM2711/PMWatchdog.lean" } ]

end Canonical.BCM2711.PMWatchdog
