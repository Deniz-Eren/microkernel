-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

-- need:: VER_BOOT_0013

import Canonical.BCM2711.PMWatchdog
import Design.Kernel.Arch.Arm64.WatchdogSpec
import Design.Kernel.Arch.Arm64.WatchdogModel

namespace Design.Kernel.Arch.Arm64.WatchdogProof

open Canonical.BCM2711.PMWatchdog
open Design.Kernel.Arch.Arm64.WatchdogSpec
open Design.Kernel.Arch.Arm64.WatchdogModel

private theorem ticks64_toNat (seconds : BitVec 32) :
    (BitVec.zeroExtend 64 seconds * 65536#64).toNat =
      seconds.toNat * 65536 := by
  have hlt : seconds.toNat < 2 ^ 32 := seconds.isLt
  have hlt64 : seconds.toNat < 2 ^ 64 := by omega
  have hbound : seconds.toNat * 65536 < 2 ^ 64 := by omega
  simp [BitVec.toNat_mul, BitVec.zeroExtend, BitVec.toNat_setWidth,
    Nat.mod_eq_of_lt hlt64, Nat.mod_eq_of_lt hbound]

/-- `clampTicks` refines `specExpectedTicks` for all 32-bit inputs. -/
theorem clampTicks_refines_spec (seconds : BitVec 32) :
    clampTicks seconds = specExpectedTicks seconds := by
  unfold clampTicks specExpectedTicks
  have hnat := ticks64_toNat seconds
  have hgt :
      decide (0xFFFFF#64 < BitVec.zeroExtend 64 seconds * 65536#64) =
        decide (pmWdogMaxTicks.toNat < seconds.toNat * pmWdogTicksPerSec) := by
    have hiff :
        (0xFFFFF#64 < BitVec.zeroExtend 64 seconds * 65536#64) ↔
          (pmWdogMaxTicks.toNat < seconds.toNat * pmWdogTicksPerSec) := by
      rw [BitVec.lt_def, hnat]
      simp [pmWdogTicksPerSec, pmWdogMaxTicks]
    exact decide_eq_decide.mpr hiff
  by_cases h0 : (seconds == 0#32) = true
  · simp [h0]
  · simp only [h0, Bool.false_or, GT.gt, hgt]
    by_cases hov : pmWdogMaxTicks.toNat < seconds.toNat * pmWdogTicksPerSec
    · simp [hov]
    · simp only [hov, decide_false, Bool.false_eq_true, ↓reduceIte]
      apply BitVec.eq_of_toNat_eq
      have hsmall : seconds.toNat * 65536 < 2 ^ 32 := by
        simp [pmWdogTicksPerSec, pmWdogMaxTicks] at hov
        omega
      simp [BitVec.truncate, BitVec.toNat_setWidth, hnat, pmWdogTicksPerSec,
        Nat.mod_eq_of_lt hsmall]

/-- Clamped watchdog ticks always stay within `[1, 0xFFFFF]`. -/
theorem clampTicks_bounds (seconds : BitVec 32) :
    1 ≤ (specExpectedTicks seconds).toNat ∧
    (specExpectedTicks seconds).toNat ≤ pmWdogMaxTicks.toNat := by
  unfold specExpectedTicks
  by_cases h0 : (seconds == 0#32) = true
  · simp [h0, pmWdogMaxTicks]
  · have hpos : 0 < seconds.toNat := by
      have hne : seconds ≠ 0#32 := by
        intro heq
        subst heq
        simp at h0
      have : seconds.toNat ≠ 0 := by
        intro hz
        apply hne
        apply BitVec.eq_of_toNat_eq
        simpa using hz
      omega
    simp only [h0, Bool.false_or, GT.gt]
    by_cases hov : pmWdogMaxTicks.toNat < seconds.toNat * pmWdogTicksPerSec
    · rw [decide_eq_true hov]
      simp [pmWdogMaxTicks]
    · simp only [hov, decide_false, Bool.false_eq_true, ↓reduceIte]
      have hov' : seconds.toNat * 65536 ≤ 1048575 := by
        simp [pmWdogTicksPerSec, pmWdogMaxTicks] at hov
        omega
      have hlt : seconds.toNat * 65536 < 2 ^ 32 := by omega
      simp only [pmWdogTicksPerSec, pmWdogMaxTicks, BitVec.toNat_ofNat,
        Nat.mod_eq_of_lt hlt]
      omega

/-- Password framing holds for any 20-bit watchdog tick value. -/
private theorem wdog_password_preserved (ticks : BitVec 32)
    (hle : ticks.toNat ≤ pmWdogMaxTicks.toNat) :
    (pmPassword ||| ticks) &&& pmPasswordMask = pmPassword := by
  have hlt : ticks.toNat < 2 ^ 20 := by
    simp [pmWdogMaxTicks] at hle
    omega
  have hzero : ticks &&& pmPasswordMask = 0#32 := by
    apply BitVec.eq_of_toNat_eq
    rw [BitVec.toNat_and]
    apply Nat.eq_of_testBit_eq
    intro i
    simp only [Nat.testBit_and, BitVec.toNat_ofNat]
    by_cases hi : i < 20
    · have hp : pmPasswordMask.toNat.testBit i = false := by
        revert i hi
        decide
      simp [hp]
    · have hhi : ticks.toNat.testBit i = false :=
        Nat.testBit_lt_two_pow
          (Nat.lt_of_lt_of_le hlt (Nat.pow_le_pow_right (by decide) (by omega)))
      simp [hhi]
  rw [BitVec.and_or_distrib_right, hzero]
  decide

private theorem rstc_password_and_bits (initRstc : BitVec 32)
    (hPwd : validRstcReadback initRstc) :
    let v :=
      pmPassword ||| (initRstc &&& pmRstcWrcfgClr) ||| pmRstcWrcfgFullReset
    v &&& pmPasswordMask = pmPassword ∧
    v &&& pmRstcWrcfgMask = pmRstcWrcfgFullReset ∧
    v &&& 0x00FFFFCF#32 = initRstc &&& 0x00FFFFCF#32 := by
  dsimp only
  have hClrPwd : pmRstcWrcfgClr &&& pmPasswordMask = pmPasswordMask := by decide
  have hPwdSelf : pmPassword &&& pmPasswordMask = pmPassword := by decide
  have hFullPwd : pmRstcWrcfgFullReset &&& pmPasswordMask = 0#32 := by decide
  have hPwdWrcfg : pmPassword &&& pmRstcWrcfgMask = 0#32 := by decide
  have hClrWrcfg : pmRstcWrcfgClr &&& pmRstcWrcfgMask = 0#32 := by decide
  have hFullWrcfg :
      pmRstcWrcfgFullReset &&& pmRstcWrcfgMask = pmRstcWrcfgFullReset := by
    decide
  have hPwdKeep : pmPassword &&& 0x00FFFFCF#32 = 0#32 := by decide
  have hClrKeep : pmRstcWrcfgClr &&& 0x00FFFFCF#32 = 0x00FFFFCF#32 := by decide
  have hFullKeep : pmRstcWrcfgFullReset &&& 0x00FFFFCF#32 = 0#32 := by decide
  refine ⟨?_, ?_, ?_⟩
  · rw [BitVec.and_or_distrib_right, BitVec.and_or_distrib_right,
      BitVec.and_assoc, hClrPwd, hPwd, hPwdSelf, hFullPwd]
    simp
  · rw [BitVec.and_or_distrib_right, BitVec.and_or_distrib_right,
      BitVec.and_assoc, hClrWrcfg, hPwdWrcfg, hFullWrcfg]
    simp
  · rw [BitVec.and_or_distrib_right, BitVec.and_or_distrib_right,
      BitVec.and_assoc, hClrKeep, hPwdKeep, hFullKeep]
    simp

/-- `WatchdogModel.kick` refines `specValidKickTrace` for all 32-bit inputs. -/
theorem kick_refines_spec (seconds : BitVec 32) (initRstc : BitVec 32)
    (hPwd : validRstcReadback initRstc) :
    specValidKickTrace seconds initRstc (kick seconds initRstc) := by
  unfold specValidKickTrace kick
  rw [clampTicks_refines_spec seconds]
  have hbounds := clampTicks_bounds seconds
  have hwp := wdog_password_preserved (specExpectedTicks seconds) hbounds.2
  have hrstc := rstc_password_and_bits initRstc hPwd
  refine ⟨rfl, ?_, hbounds.1, hbounds.2, hrstc.2.1, hrstc.2.2⟩
  intro ev hev
  simp only [List.mem_cons, List.not_mem_nil, or_false] at hev
  rcases hev with rfl | rfl | rfl | rfl
  · intro _
    exact hwp
  · trivial
  · intro _
    exact hrstc.1
  · trivial

/-- `Design.Kernel.Arch.Arm64.WatchdogModel.rebootNow` refines spec. -/
theorem rebootNow_refines_spec :
    specValidRebootTrace rebootNow := by
  unfold specValidRebootTrace rebootNow
  refine ⟨rfl, ?_⟩
  intro ev hev
  simp only [List.mem_cons, List.not_mem_nil, or_false] at hev
  rcases hev with rfl | rfl | rfl
  · intro _
    decide
  · intro _
    decide
  · trivial

end Design.Kernel.Arch.Arm64.WatchdogProof
