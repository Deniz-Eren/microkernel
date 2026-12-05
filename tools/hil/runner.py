##
# @file     runner.py
# @brief    Automatic HIL loop with the four feedback milestones
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""The board-neutral HIL loop from WDR_0011 step 3.

The runner cycles the target supply, builds and loads the boot package, and
evaluates the four feedback milestones: the PHY and `USBRST` handshake in
`dmesg`, the raw `EP0` control capture in `usbmon`, the checkpoint breadcrumbs
in `lsusb -v`, and the bidirectional serial console. Each milestone gives an
automatic `PASS` or error signal to keep the loop automatic.
"""

from tools.hil.backends import BackendError
from tools.hil.backends import LsusbCollector
from tools.hil.backends import WatchdogPower


class HilRunner:
    """Board-neutral HIL runner driven by one board configuration."""

    def __init__(self, config, power, deploy, collectors, work_dir, log=None):
        self.config = config
        self.power = power
        self.deploy = deploy
        self.collectors = collectors
        self.work_dir = work_dir
        self.log = log or (lambda message: None)

    def build_and_load(self):
        """Build the boot package and load it into target RAM."""
        package_dir = self.deploy.build_package(self.work_dir)
        self.log(f"loaded boot package from {package_dir}")
        return self.deploy.load(package_dir)

    def _check_dmesg(self, collector):
        text = collector.collect()
        pattern = self.config.get("milestones", {}).get(
            "dmesg_pattern", "new high-speed USB device"
        )
        return (pattern in text, f"dmesg pattern '{pattern}'")

    def _check_usbmon(self, collector):
        text = collector.collect()
        minimum = int(
            self.config.get("milestones", {}).get("usbmon_setup_count", 1)
        )
        count = text.count("S Co:")
        return (count >= minimum, f"usbmon EP0 control submits ({count})")

    def _check_lsusb(self, collector):
        text = collector.collect()
        bcd = LsusbCollector.parse_bcd_device(text)
        return (bcd is not None, f"lsusb bcdDevice checkpoint ({bcd})")

    def _check_console(self, collector):
        text = collector.collect()
        pattern = self.config.get("milestones", {}).get(
            "console_pattern", "[OK]"
        )
        return (pattern in text, f"console marker '{pattern}'")

    def _checkers(self):
        return {
            "dmesg": self._check_dmesg,
            "usbmon": self._check_usbmon,
            "lsusb": self._check_lsusb,
            "console": self._check_console,
        }

    def collect_milestones(self):
        """Evaluate the milestones and return a name to (ok, detail) map."""
        results = {}
        checkers = self._checkers()
        for name, collector in self.collectors.items():
            checker = checkers.get(name)
            if checker is None:
                results[name] = (False, "no milestone checker")
                continue
            try:
                results[name] = checker(collector)
            except BackendError as exc:
                results[name] = (False, str(exc))
        return results

    def run_boot_loop(self):
        """Run one full supply cycle, deploy, and milestone evaluation.

        Returns True when the deploy succeeds and every milestone passes.
        """
        dmesg = self.collectors.get("dmesg")
        if dmesg is not None and hasattr(dmesg, "mark_baseline"):
            try:
                dmesg.mark_baseline()
            except BackendError:
                pass

        usbmon = self.collectors.get("usbmon")
        if isinstance(self.power, WatchdogPower):
            self.log("waiting for target watchdog self-reset into RPIBOOT")
        else:
            self.log("cycling target supply")
        self.power.cycle()
        if usbmon is not None and hasattr(usbmon, "start"):
            usbmon.start()
        try:
            self.log("building and loading the boot package")
            if not self.build_and_load():
                return False
        finally:
            if usbmon is not None and hasattr(usbmon, "stop"):
                usbmon.stop()
        results = self.collect_milestones()
        passed = True
        for name, (ok, detail) in results.items():
            state = "PASS" if ok else "FAIL"
            self.log(f"milestone {name}: {state} ({detail})")
            passed = passed and ok
        return passed
