-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

import Common.Trace
import Canonical.BCM2711.PMWatchdog

namespace Canonical.BCM2711

/-- All fine-grained `SWR_` items declared under `formal/Canonical/BCM2711/`. -/
def allNeeds : List Common.FormalNeed :=
  Canonical.BCM2711.PMWatchdog.pmWatchdogNeeds

end Canonical.BCM2711
