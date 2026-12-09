-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

import Common.Trace
import Design.Kernel

namespace Design

/-- All fine-grained `SWR_` requirements declared across `formal/Design/`. -/
def allNeeds : List Common.FormalNeed :=
  Design.Kernel.allNeeds

end Design
