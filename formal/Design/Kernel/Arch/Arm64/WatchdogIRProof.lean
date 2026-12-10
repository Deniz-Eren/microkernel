-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

-- need:: VER_BOOT_0015

import Canonical.BCM2711.PMWatchdog
import Design.Kernel.Arch.Arm64.WatchdogSpec
import Design.Kernel.Arch.Arm64.WatchdogModel
import Extracted.Kernel.Arch.Arm64.Watchdog
import Design.Kernel.Arch.Arm64.WatchdogProof

namespace Design.Kernel.Arch.Arm64.WatchdogIRProof

open Canonical.BCM2711.PMWatchdog
open Design.Kernel.Arch.Arm64.WatchdogSpec
open Design.Kernel.Arch.Arm64.WatchdogModel
open Extracted.Kernel.Arch.Arm64.Watchdog
open Design.Kernel.Arch.Arm64.WatchdogProof

/-- Clang `-O3` range check matches `seconds == 0 || seconds ≥ 16`. -/
private theorem clang_range_check_iff (seconds : BitVec 32) :
    decide ((seconds + 0xFFFFFFF0#32) < 0xFFFFFFF1#32) =
      (seconds == 0#32 ||
        decide (pmWdogMaxTicks.toNat < seconds.toNat * pmWdogTicksPerSec)) := by
  have hlt : seconds.toNat < 2 ^ 32 := seconds.isLt
  have hc0 : (0xFFFFFFF0#32).toNat = 4294967280 := rfl
  have hc1 : (0xFFFFFFF1#32).toNat = 4294967281 := rfl
  have hadd : (seconds + 0xFFFFFFF0#32).toNat =
      (seconds.toNat + 4294967280) % 4294967296 := by
    rw [BitVec.toNat_add, hc0]
  have hcond :
      ((seconds + 0xFFFFFFF0#32) < 0xFFFFFFF1#32) ↔
        (seconds.toNat = 0 ∨ 16 ≤ seconds.toNat) := by
    rw [BitVec.lt_def, hadd, hc1]
    omega
  have hspec :
      ((seconds == 0#32 ||
        decide (pmWdogMaxTicks.toNat < seconds.toNat * pmWdogTicksPerSec)) =
          true) ↔
        (seconds.toNat = 0 ∨ 16 ≤ seconds.toNat) := by
    simp only [Bool.or_eq_true, beq_iff_eq, decide_eq_true_eq]
    have hm : pmWdogMaxTicks.toNat = 1048575 := rfl
    have ht : pmWdogTicksPerSec = 65536 := rfl
    rw [hm, ht]
    constructor
    · intro h
      rcases h with rfl | hgt
      · left; rfl
      · right; omega
    · intro h
      rcases h with hz | hge
      · left
        apply BitVec.eq_of_toNat_eq
        simpa using hz
      · right; omega
  apply Bool.eq_iff_iff.mpr
  rw [decide_eq_true_eq, hcond, ← hspec]

/-- Clang `-O3` WDOG word equals `pmPassword ||| clampTicks seconds`. -/
private theorem extracted_wdog_eq (seconds : BitVec 32) :
    (if decide ((seconds + 0xFFFFFFF0#32) < 0xFFFFFFF1#32) then 0x5A0FFFFF#32
     else (seconds <<< 0x10#32) ||| 0x5A000000#32) =
      pmPassword ||| clampTicks seconds := by
  rw [clampTicks_refines_spec seconds]
  unfold specExpectedTicks
  rw [clang_range_check_iff seconds]
  simp only [GT.gt]
  by_cases h :
      (seconds == 0#32 ||
        decide (pmWdogMaxTicks.toNat < seconds.toNat * pmWdogTicksPerSec)) =
          true
  · simp only [h, ↓reduceIte]
    rfl
  · simp only [h, Bool.false_eq_true, ↓reduceIte]
    have hlt16 : seconds.toNat < 16 := by
      simp only [Bool.or_eq_true, beq_iff_eq, decide_eq_true_eq, not_or] at h
      have h2 := h.2
      have hm : pmWdogMaxTicks.toNat = 1048575 := rfl
      have ht : pmWdogTicksPerSec = 65536 := rfl
      rw [hm, ht] at h2
      omega
    have hshl : seconds <<< 0x10#32 =
        BitVec.ofNat 32 (seconds.toNat * pmWdogTicksPerSec) := by
      apply BitVec.eq_of_toNat_eq
      have hsmall : seconds.toNat * 65536 < 2 ^ 32 := by omega
      have hpow : 2 ^ 16 = 65536 := rfl
      have ht : pmWdogTicksPerSec = 65536 := rfl
      change (seconds <<< (16 : Nat)).toNat =
        (BitVec.ofNat 32 (seconds.toNat * pmWdogTicksPerSec)).toNat
      rw [BitVec.toNat_shiftLeft, Nat.shiftLeft_eq, hpow, ht,
        BitVec.toNat_ofNat, Nat.mod_eq_of_lt hsmall]
    rw [hshl, BitVec.or_comm]
    rfl

/-- Absorption law for 32-bit bitwise operations: `a ||| (x &&& a) = a`. -/
private theorem bv32_or_and_self (a x : BitVec 32) :
    a ||| (x &&& a) = a := by
  apply BitVec.eq_of_getElem_eq
  intro i hi
  simp [BitVec.getElem_or, BitVec.getElem_and]

/-- Clang `-O3` re-associated `PM_RSTC` mask/OR matches the model word. -/
private theorem extracted_rstc_eq (initRstc : BitVec 32) :
    (initRstc &&& 0xA5FFFFCF#32) ||| 0x5A000020#32 =
      pmPassword ||| (initRstc &&& pmRstcWrcfgClr) |||
        pmRstcWrcfgFullReset := by
  have hclr : pmRstcWrcfgClr = 0xA5FFFFCF#32 ||| pmPassword := rfl
  have hcomb :
      (0x5A000020#32 : BitVec 32) = pmPassword ||| pmRstcWrcfgFullReset := rfl
  rw [hclr, hcomb, BitVec.and_or_distrib_left]
  calc
    (initRstc &&& 0xA5FFFFCF#32) ||| (pmPassword ||| pmRstcWrcfgFullReset)
      = (pmPassword ||| (initRstc &&& 0xA5FFFFCF#32)) |||
          pmRstcWrcfgFullReset := by
          rw [← BitVec.or_assoc,
            BitVec.or_comm (initRstc &&& 0xA5FFFFCF#32) pmPassword]
    _ = ((pmPassword ||| (initRstc &&& pmPassword)) |||
          (initRstc &&& 0xA5FFFFCF#32)) ||| pmRstcWrcfgFullReset := by
          rw [bv32_or_and_self pmPassword initRstc]
    _ = (pmPassword |||
          ((initRstc &&& 0xA5FFFFCF#32) ||| (initRstc &&& pmPassword))) |||
          pmRstcWrcfgFullReset := by
          rw [BitVec.or_assoc pmPassword (initRstc &&& pmPassword),
            BitVec.or_comm (initRstc &&& pmPassword)
              (initRstc &&& 0xA5FFFFCF#32)]

/-- Lifted LLVM IR of `arm64_watchdog_kick` equals the Lean design model. -/
theorem extracted_kick_eq_model (seconds initRstc : BitVec 32) :
    arm64_watchdog_kick seconds initRstc = kick seconds initRstc := by
  unfold arm64_watchdog_kick kick
  dsimp only
  have hwdog := extracted_wdog_eq seconds
  have hrstc := extracted_rstc_eq initRstc
  have hwa : pmWdogAddr = 0xFE100024#64 := rfl
  have hra : pmRstcAddr = 0xFE10001C#64 := rfl
  rw [hwa, hra, hwdog, hrstc]

/-- End-to-end proof: compiled LLVM IR of `arm64_watchdog_kick` refines spec. -/
theorem extracted_kick_refines_spec (seconds initRstc : BitVec 32)
    (hPwd : validRstcReadback initRstc) :
    specValidKickTrace seconds initRstc
      (arm64_watchdog_kick seconds initRstc) := by
  rw [extracted_kick_eq_model]
  exact kick_refines_spec seconds initRstc hPwd

/-- Lifted LLVM IR of `arm64_watchdog_reboot_now` equals the Lean model. -/
theorem extracted_rebootNow_eq_model :
    arm64_watchdog_reboot_now = rebootNow := rfl

/-- End-to-end proof: lifted `arm64_watchdog_reboot_now` refines spec. -/
theorem extracted_rebootNow_refines_spec :
    specValidRebootTrace arm64_watchdog_reboot_now := by
  rw [extracted_rebootNow_eq_model]
  exact rebootNow_refines_spec

end Design.Kernel.Arch.Arm64.WatchdogIRProof
