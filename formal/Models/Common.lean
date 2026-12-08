-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

namespace Models

/-- Hardware memory-barrier kinds modeled in explicit driver traces. -/
inductive BarrierKind where
  | dsbSy
  | dsbIshst
  | isb
  deriving Repr, DecidableEq

/-- One observable MMIO or barrier event in a Ring 0 or Ring 3 driver model. -/
inductive MemEvent where
  | mmioRead (addr : BitVec 64) (val : BitVec 32)
  | mmioWrite (addr : BitVec 64) (val : BitVec 32)
  | barrier (kind : BarrierKind)
  deriving Repr, DecidableEq

end Models
