##
# @file     hil.py
# @brief    Command line entry point for the host HIL runner
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Command line entry point for the board-neutral HIL runner.

Usage:
    python3 tools/hil/hil.py --board boards/rpi400.yaml [--work-dir DIR]
                             [--kernel-elf build/arm64/kernel.elf]

The command runs the configured reboot backend (`watchdog` RPIBOOT re-entry wait
or `uhubctl` 5 V VBUS cycling), loads the boot package with the board deployer,
evaluates the four feedback milestones, and exits 0 on PASS.
"""

import argparse
import os
import subprocess
import sys
import tempfile

_REPO_ROOT = os.path.abspath(
    os.path.join(os.path.dirname(__file__), "..", "..")
)
if _REPO_ROOT not in sys.path:
    sys.path.insert(0, _REPO_ROOT)

from tools.hil.backends import (  # noqa: E402
    BackendError,
    ConsoleCollector,
    DmesgCollector,
    LsusbCollector,
    RpibootDeploy,
    UhubctlPower,
    UsbmonCollector,
    WatchdogPower,
)
from tools.hil.config import ConfigError, load_board_config  # noqa: E402
from tools.hil.runner import HilRunner  # noqa: E402


def _default_popen(cmd):
    return subprocess.Popen(
        cmd,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )


def build_backends(config, kernel_elf=None):
    """Build the backend objects for one board configuration."""
    power_cfg = config["power"]
    mode = power_cfg["reboot_mode"]
    if mode == "watchdog":
        power = WatchdogPower(
            device_id=power_cfg.get("rpiboot_device", "0a5c:2711"),
            wait_seconds=power_cfg.get("reentry_wait_seconds", 60.0),
            poll_interval=power_cfg.get("reentry_poll_interval", 1.0),
        )
    elif mode == "uhubctl":
        power = UhubctlPower(
            hub_location=power_cfg["hub_location"],
            port=power_cfg["port"],
            usb3_hub_location=power_cfg.get("usb3_hub_location"),
            usb3_port=power_cfg.get("usb3_port"),
            off_seconds=power_cfg.get("off_seconds", 3.0),
            settle_seconds=power_cfg.get("settle_seconds", 2.0),
        )
    else:
        raise BackendError(f"unsupported reboot mode {mode}")

    deploy_cfg = config["deploy"]
    if deploy_cfg["backend"] == "rpiboot":
        elf_path = kernel_elf or deploy_cfg.get("kernel_elf")
        deploy = RpibootDeploy(
            firmware_dir=deploy_cfg["firmware_dir"],
            kernel_image=deploy_cfg["kernel_image"],
            package_files=deploy_cfg.get("package", ()),
            kernel_elf=elf_path,
        )
    else:
        raise BackendError(
            f"unsupported deploy backend {deploy_cfg['backend']}"
        )

    tele_cfg = config["telemetry"]
    collectors = {
        "dmesg": DmesgCollector(),
        "usbmon": UsbmonCollector(
            tele_cfg.get("usbmon_bus", "1"), popen_fn=_default_popen
        ),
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
    parser.add_argument(
        "--kernel-elf",
        default=None,
        help="arm64 kernel ELF converted to kernel8.img with llvm-objcopy",
    )
    args = parser.parse_args(argv)

    try:
        config = load_board_config(args.board)
    except ConfigError as exc:
        print(f"[FAIL] {exc}", file=sys.stderr)
        return 2

    try:
        power, deploy, collectors = build_backends(
            config, kernel_elf=args.kernel_elf
        )
    except BackendError as exc:
        print(f"[FAIL] {exc}", file=sys.stderr)
        return 2

    if args.work_dir:
        runner = HilRunner(
            config, power, deploy, collectors, args.work_dir, log=print
        )
        try:
            passed = runner.run_boot_loop()
        except BackendError as exc:
            print(f"[FAIL] {exc}", file=sys.stderr)
            return 1
    else:
        with tempfile.TemporaryDirectory(prefix="hil-") as tmp_dir:
            runner = HilRunner(
                config, power, deploy, collectors, tmp_dir, log=print
            )
            try:
                passed = runner.run_boot_loop()
            except BackendError as exc:
                print(f"[FAIL] {exc}", file=sys.stderr)
                return 1

    print("[OK] HIL boot loop passed" if passed else "[FAIL] HIL milestones")
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
