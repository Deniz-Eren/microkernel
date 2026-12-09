##
# @file     CMakeLists.txt
# @brief    BCM2711 hardware specification manifest audits
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

formal_add_manifest_audit(
    NAME bcm2711_pm_watchdog
    SPEC_FILE Canonical/BCM2711/PMWatchdog.lean
    MANIFEST docs/skills/arm64-bcm2711-hw/references/arm64-bcm2711-manifest.tsv
)
