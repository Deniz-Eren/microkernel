-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

import Common.Trace
import Design.Kernel.Arch.Arm64.WatchdogSpec
import Design.Kernel.Arch.Arm64.WatchdogModel
import Design.Kernel.Arch.Arm64.WatchdogProof
import Design.Kernel.Arch.Arm64.WatchdogIRProof

namespace Design.Kernel.Arch.Arm64

/-- All fine-grained `SWR_` items under `formal/Design/Kernel/Arch/Arm64/`. -/
def allNeeds : List Common.FormalNeed :=
  Design.Kernel.Arch.Arm64.WatchdogSpec.watchdogNeeds

end Design.Kernel.Arch.Arm64
