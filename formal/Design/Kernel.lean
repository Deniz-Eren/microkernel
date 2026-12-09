-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

import Common.Trace
import Design.Kernel.Arch.Arm64

namespace Design.Kernel

/-- All fine-grained `SWR_` items declared under `formal/Design/Kernel/`. -/
def allNeeds : List Common.FormalNeed :=
  Design.Kernel.Arch.Arm64.allNeeds

end Design.Kernel
