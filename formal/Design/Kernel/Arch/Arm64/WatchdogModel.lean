-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

-- need:: COMP_BOOT_0011

import Common.MemEvent
import Canonical.BCM2711.PMWatchdog
import Design.Kernel.Arch.Arm64.WatchdogSpec

namespace Design.Kernel.Arch.Arm64.WatchdogModel

open Canonical.BCM2711.PMWatchdog
open Design.Kernel.Arch.Arm64.WatchdogSpec

-- need:: SWR_BOOT_0012
/-- Mirror of `ticks` conversion and clamping in `arm64_watchdog_kick`. -/
def clampTicks (seconds : BitVec 32) : BitVec 32 :=
  let ticks64 : BitVec 64 := BitVec.zeroExtend 64 seconds * 65536#64
  if seconds == 0#32 || ticks64 > 0xFFFFF#64 then
    pmWdogMaxTicks
  else
    BitVec.truncate 32 ticks64

-- need:: SWR_BOOT_0013 SWR_BOOT_0014 SWR_BOOT_0015
/-- Mirror of `arm64_watchdog_kick` MMIO read/write and `dsb sy` sequence. -/
def kick (seconds : BitVec 32) (initRstc : BitVec 32) : List Common.MemEvent :=
  let ticks := clampTicks seconds
  let wdogVal := pmPassword ||| ticks
  let rstcVal :=
    pmPassword ||| (initRstc &&& pmRstcWrcfgClr) ||| pmRstcWrcfgFullReset
  [ .mmioWrite pmWdogAddr wdogVal,
    .mmioRead pmRstcAddr initRstc,
    .mmioWrite pmRstcAddr rstcVal,
    .barrier .dsbSy ]

-- need:: SWR_BOOT_0013 SWR_BOOT_0015
/-- Mirror of `arm64_watchdog_reboot_now` immediate reset write sequence. -/
def rebootNow : List Common.MemEvent :=
  [ .mmioWrite pmWdogAddr (pmPassword ||| pmWdogRebootTicks),
    .mmioWrite pmRstcAddr (pmPassword ||| pmRstcWrcfgFullReset),
    .barrier .dsbSy ]

/-- Observable hardware state predicted by the Lean model after `kick`. -/
structure KickObservable where
  seconds : BitVec 32
  expectedWdogMax : BitVec 32
  expectedRstcWrcfg : BitVec 32
  deriving Repr, DecidableEq

/-- Extract observable register expectations from the Lean `kick` trace. -/
def kickObservable (seconds : BitVec 32) : KickObservable :=
  match kick seconds 0#32 with
  | [ .mmioWrite _ wdogVal, .mmioRead _ _, .mmioWrite _ rstcVal, _ ] =>
    { seconds := seconds
      expectedWdogMax := wdogVal &&& pmWdogMaxTicks
      expectedRstcWrcfg := rstcVal &&& pmRstcWrcfgMask }
  | _ =>
    { seconds := seconds
      expectedWdogMax := 0#32
      expectedRstcWrcfg := 0#32 }

end Design.Kernel.Arch.Arm64.WatchdogModel
