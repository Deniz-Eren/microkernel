-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

import Specs.Common
import Specs.Trace
import Specs.TraceProof
import Specs.BCM2711

namespace Specs

/-- All fine-grained `SWR_` requirements declared across `formal/Specs/`. -/
def allFormalNeeds : List FormalNeed :=
  Specs.BCM2711.allNeeds

end Specs
