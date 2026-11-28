##
# @file     hil.py
# @brief     Command line entry point for the host HIL runner
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Command line entry point for the board-neutral HIL runner.

Usage:
    python3 tools/hil/hil.py --board boards/rpi400.yaml [--work-dir DIR]

The command cycles the target supply, loads the boot package with the board
backends, evaluates the four feedback milestones, and exits 0 on PASS.
"""

import argparse
import sys
import tempfile

from tools.hil.backends import (
    BackendError,
    ConsoleCollector,
    DmesgCollector,
    LsusbCollector,
    RpibootDeploy,
    UhubctlPower,
    UsbmonCollector,
)
from tools.hil.config import ConfigError, load_board_config
from tools.hil.runner import HilRunner


def build_backends(config, work_dir):
    """Build the backend objects for one board configuration."""
    power_cfg = config["power"]
    power = UhubctlPower(
        hub_location=power_cfg["hub_location"],
        port=power_cfg["port"],
        off_seconds=power_cfg.get("off_seconds", 3.0),
        settle_seconds=power_cfg.get("settle_seconds", 2.0),
    )
    deploy_cfg = config["deploy"]
    deploy = RpibootDeploy(
        firmware_dir=deploy_cfg["firmware_dir"],
        kernel_image=deploy_cfg["kernel_image"],
        package_files=deploy_cfg.get("package", ()),
    )
    tele_cfg = config["telemetry"]
    collectors = {
        "dmesg": DmesgCollector(),
        "usbmon": UsbmonCollector(tele_cfg.get("usbmon_bus", "1")),
        "lsusb": LsusbCollector(
            tele_cfg.get("lsusb", {}).get("vendor_id", "1234"),
            tele_cfg.get("lsusb", {}).get("product_id", "5678"),
        ),
        "console": ConsoleCollector(tele_cfg["console_device"]),
    }
    return power, deploy, collectors


def main(argv=None):
    """Run one HIL boot loop for one board configuration."""
    parser = argparse.ArgumentParser(description="Board-neutral HIL runner")
    parser.add_argument(
        "--board", required=True, help="path to the board YAML configuration"
    )
    parser.add_argument(
        "--work-dir", default=None, help="directory for the boot package"
    )
    args = parser.parse_args(argv)

    try:
        config = load_board_config(args.board)
    except ConfigError as exc:
        print(f"[FAIL] {exc}", file=sys.stderr)
        return 2

    work_dir = args.work_dir or tempfile.mkdtemp(prefix="hil-")
    try:
        power, deploy, collectors = build_backends(config, work_dir)
    except BackendError as exc:
        print(f"[FAIL] {exc}", file=sys.stderr)
        return 2

    runner = HilRunner(config, power, deploy, collectors, work_dir)
    try:
        passed = runner.run_boot_loop()
    except BackendError as exc:
        print(f"[FAIL] {exc}", file=sys.stderr)
        return 1

    print("[OK] HIL boot loop passed" if passed else "[FAIL] HIL milestones")
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
