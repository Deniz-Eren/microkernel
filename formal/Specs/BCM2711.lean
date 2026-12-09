-- Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
-- SPDX-License-Identifier: MIT

import Specs.BCM2711.PMWatchdog

namespace Specs.BCM2711

/-- All fine-grained `SWR_` items declared under `formal/Specs/BCM2711/`. -/
def allNeeds : List Specs.FormalNeed :=
  Specs.BCM2711.PMWatchdog.pmWatchdogNeeds

end Specs.BCM2711
