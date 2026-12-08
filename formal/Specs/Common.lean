-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

namespace Specs

/-- Hardware memory-barrier kinds used in canonical hardware specifications. -/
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

end Specs
