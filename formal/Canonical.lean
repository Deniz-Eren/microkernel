-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

import Common.Trace
import Canonical.BCM2711

namespace Canonical

/-- All fine-grained `SWR_` requirements declared across `formal/Canonical/`. -/
def allNeeds : List Common.FormalNeed :=
  Canonical.BCM2711.allNeeds

end Canonical
