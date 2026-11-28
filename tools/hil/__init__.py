##
# @file     __init__.py
# @brief     Board-neutral host HIL runner package
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Board-neutral host Hardware-in-the-Loop (HIL) runner.

The package gives the board configuration loader, the pluggable power, deployer,
and telemetry backends, and the automatic milestone loop from WDR_0011. One YAML
file per board (for example `boards/rpi400.yaml`) gives the board parameters.
See ADR_0061 for the Ring 3 USB console decision.
"""
