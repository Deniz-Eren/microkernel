##
# @file     config.py
# @brief    Board configuration loader for the host HIL runner
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Board configuration loader for the board-neutral HIL runner.

The loader reads one YAML file per board and validates the sections that the
pluggable backends need. The power section selects the reboot backend with
`reboot_mode`: `watchdog` (target hardware watchdog self-reset with `RPIBOOT`
re-entry polling) or `uhubctl` (host USB `VBUS` power cycling). See WDR_0011 and
ADR_0061 for the workflow decision.
"""

import yaml


class ConfigError(Exception):
    """Raised when a board configuration file is missing or invalid."""


REBOOT_MODES = frozenset({"watchdog", "uhubctl"})
DEPLOY_BACKENDS = frozenset({"rpiboot"})

_REQUIRED_SECTIONS = ("board", "power", "deploy", "telemetry")
_REQUIRED_POWER_KEYS = ("reboot_mode",)
_REQUIRED_UHUBCTL_KEYS = ("hub_location", "port")
_REQUIRED_DEPLOY_KEYS = ("backend", "firmware_dir", "kernel_image")
_REQUIRED_TELEMETRY_KEYS = ("console_device",)


def load_board_config(path):
    """Load and validate a board YAML configuration file.

    Returns the parsed configuration dictionary. Raises ConfigError when the
    file is missing, is not valid YAML, or lacks required sections or keys.
    """
    try:
        with open(path, "r", encoding="utf-8") as handle:
            config = yaml.safe_load(handle)
    except FileNotFoundError as exc:
        raise ConfigError(f"board config not found: {path}") from exc
    except yaml.YAMLError as exc:
        raise ConfigError(f"invalid YAML in {path}: {exc}") from exc

    if not isinstance(config, dict):
        raise ConfigError(f"board config {path} must be a YAML mapping")

    for section in _REQUIRED_SECTIONS:
        if section not in config:
            raise ConfigError(f"board config {path} lacks section '{section}'")
    for section in ("power", "deploy", "telemetry"):
        if not isinstance(config[section], dict):
            raise ConfigError(f"section '{section}' must be a mapping")

    for key in _REQUIRED_POWER_KEYS:
        if key not in config["power"]:
            raise ConfigError(f"power section lacks key '{key}'")
    for key in _REQUIRED_DEPLOY_KEYS:
        if key not in config["deploy"]:
            raise ConfigError(f"deploy section lacks key '{key}'")
    for key in _REQUIRED_TELEMETRY_KEYS:
        if key not in config["telemetry"]:
            raise ConfigError(f"telemetry section lacks key '{key}'")

    if config["power"]["reboot_mode"] not in REBOOT_MODES:
        raise ConfigError(
            f"unknown reboot mode '{config['power']['reboot_mode']}'"
        )
    if config["deploy"]["backend"] not in DEPLOY_BACKENDS:
        raise ConfigError(
            f"unknown deploy backend '{config['deploy']['backend']}'"
        )
    if config["power"]["reboot_mode"] == "uhubctl":
        for key in _REQUIRED_UHUBCTL_KEYS:
            if key not in config["power"]:
                raise ConfigError(
                    f"uhubctl reboot mode lacks power key '{key}'"
                )
        if not isinstance(config["power"]["port"], int):
            raise ConfigError("power.port must be an integer")

    return config
