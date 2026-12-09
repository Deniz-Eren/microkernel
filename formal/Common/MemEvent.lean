-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

namespace Common

/-- Hardware memory-barrier kinds used in MMIO interaction traces. -/
inductive BarrierKind where
  | dsbSy
  | dsbIshst
  | isb
  deriving Repr, DecidableEq

/-- One observable MMIO or barrier event in a hardware interaction trace. -/
inductive MemEvent where
  | mmioRead (addr : BitVec 64) (val : BitVec 32)
  | mmioWrite (addr : BitVec 64) (val : BitVec 32)
  | barrier (kind : BarrierKind)
  deriving Repr, DecidableEq

end Common
