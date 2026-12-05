##
# @file     test_hil.py
# @brief    CTest check for the board-neutral host HIL runner in tools/hil/
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Verify the HIL runner config, backends, collectors, and milestone loop."""

# need:: VER_BOOT_0007

import io
import os
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", ".."))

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

REPO_ROOT = os.path.dirname(os.path.abspath(__file__))
while not os.path.isfile(os.path.join(REPO_ROOT, "CMakeLists.txt")):
    REPO_ROOT = os.path.dirname(REPO_ROOT)
BOARD_CONFIG = os.path.join(REPO_ROOT, "boards", "rpi400.yaml")


class FakeRun:
    """Fake command runner that records commands and returns canned output."""

    def __init__(self, outputs=None, fail_commands=()):
        self.commands = []
        self.outputs = outputs or {}
        self.fail_commands = set(fail_commands)

    def __call__(self, command, timeout=None):
        self.commands.append(list(command))
        key = command[0]
        if key in self.fail_commands:
            return 1, "", "simulated failure"
        out = self.outputs.get(key, "")
        if callable(out):
            out = out(command)
        return 0, out, ""


class TestConfig(unittest.TestCase):
    """Board configuration loader checks."""

    def test_rpi400_config_loads(self):
        config = load_board_config(BOARD_CONFIG)
        self.assertEqual(config["board"], "rpi400")
        self.assertEqual(config["soc"], "bcm2711")
        self.assertEqual(config["power"]["reboot_mode"], "watchdog")
        self.assertEqual(config["power"]["rpiboot_device"], "0a5c:2711")
        self.assertEqual(config["deploy"]["backend"], "rpiboot")
        self.assertEqual(config["telemetry"]["console_device"],
                         "/dev/ttyACM0")

    def test_missing_file(self):
        with self.assertRaises(ConfigError):
            load_board_config("/nonexistent/board.yaml")

    def test_missing_section(self):
        with tempfile.NamedTemporaryFile("w", suffix=".yaml",
                                         delete=False) as handle:
            handle.write("board: x\n")
            path = handle.name
        try:
            with self.assertRaises(ConfigError):
                load_board_config(path)
        finally:
            os.unlink(path)

    def test_unknown_reboot_mode(self):
        with tempfile.NamedTemporaryFile("w", suffix=".yaml",
                                         delete=False) as handle:
            handle.write(
                "board: x\npower: {reboot_mode: relay}\n"
                "deploy: {backend: rpiboot, firmware_dir: d, "
                "kernel_image: k.img}\n"
                "telemetry: {console_device: /dev/ttyACM0}\n"
            )
            path = handle.name
        try:
            with self.assertRaises(ConfigError):
                load_board_config(path)
        finally:
            os.unlink(path)

    def test_watchdog_config_is_minimal(self):
        with tempfile.NamedTemporaryFile("w", suffix=".yaml",
                                         delete=False) as handle:
            handle.write(
                "board: x\npower: {reboot_mode: watchdog}\n"
                "deploy: {backend: rpiboot, firmware_dir: d, "
                "kernel_image: k.img}\n"
                "telemetry: {console_device: /dev/ttyACM0}\n"
            )
            path = handle.name
        try:
            config = load_board_config(path)
        finally:
            os.unlink(path)
        self.assertEqual(config["power"]["reboot_mode"], "watchdog")

    def test_uhubctl_requires_hub_keys(self):
        with tempfile.NamedTemporaryFile("w", suffix=".yaml",
                                         delete=False) as handle:
            handle.write(
                "board: x\npower: {reboot_mode: uhubctl}\n"
                "deploy: {backend: rpiboot, firmware_dir: d, "
                "kernel_image: k.img}\n"
                "telemetry: {console_device: /dev/ttyACM0}\n"
            )
            path = handle.name
        try:
            with self.assertRaises(ConfigError):
                load_board_config(path)
        finally:
            os.unlink(path)

    def test_uhubctl_port_must_be_int(self):
        with tempfile.NamedTemporaryFile("w", suffix=".yaml",
                                         delete=False) as handle:
            handle.write(
                "board: x\n"
                "power: {reboot_mode: uhubctl, hub_location: l, port: '2'}\n"
                "deploy: {backend: rpiboot, firmware_dir: d, "
                "kernel_image: k.img}\n"
                "telemetry: {console_device: /dev/ttyACM0}\n"
            )
            path = handle.name
        try:
            with self.assertRaises(ConfigError):
                load_board_config(path)
        finally:
            os.unlink(path)


def patch_which(case):
    """Make shutil.which report the backend binaries as installed."""
    for name in ("uhubctl", "rpiboot", "lsusb"):
        patcher = mock.patch("tools.hil.backends.shutil.which",
                             return_value=f"/usr/bin/{name}")
        patcher.start()
        case.addCleanup(patcher.stop)


class TestPower(unittest.TestCase):
    """uhubctl supply backend checks."""

    def setUp(self):
        patch_which(self)

    def test_off_on_commands(self):
        fake = FakeRun()
        power = UhubctlPower("1-1.2", 2, off_seconds=0, settle_seconds=0,
                             run_fn=fake)
        power.off()
        power.on()
        self.assertEqual(fake.commands[0],
                         ["uhubctl", "-l", "1-1.2", "-p", "2", "-a", "off"])
        self.assertEqual(fake.commands[1],
                         ["uhubctl", "-l", "1-1.2", "-p", "2", "-a", "on"])

    def test_cycle_order(self):
        fake = FakeRun()
        power = UhubctlPower("h", 3, off_seconds=0, settle_seconds=0,
                             run_fn=fake)
        power.cycle()
        actions = [c[-1] for c in fake.commands]
        self.assertEqual(actions, ["off", "on"])

    def test_failure_raises(self):
        fake = FakeRun(fail_commands={"uhubctl"})
        power = UhubctlPower("h", 1, off_seconds=0, settle_seconds=0,
                             run_fn=fake)
        with self.assertRaises(BackendError):
            power.off()

    def test_missing_binary(self):
        with mock.patch("tools.hil.backends.shutil.which", return_value=None):
            with self.assertRaises(BackendError):
                UhubctlPower("h", 1, run_fn=FakeRun())

    def test_dual_tier_switches_both_hubs(self):
        fake = FakeRun()
        power = UhubctlPower(
            "1-1.2",
            2,
            usb3_hub_location="2-1.2",
            usb3_port=2,
            off_seconds=0,
            settle_seconds=0,
            run_fn=fake,
        )
        power.cycle()
        self.assertEqual(
            fake.commands,
            [
                ["uhubctl", "-l", "1-1.2", "-p", "2", "-a", "off"],
                ["uhubctl", "-l", "2-1.2", "-p", "2", "-a", "off"],
                ["uhubctl", "-l", "1-1.2", "-p", "2", "-a", "on"],
                ["uhubctl", "-l", "2-1.2", "-p", "2", "-a", "on"],
            ],
        )

    def test_dual_tier_failure_names_location(self):
        fake = FakeRun(fail_commands={"uhubctl"})
        power = UhubctlPower(
            "1-1.2",
            2,
            usb3_hub_location="2-1.2",
            usb3_port=2,
            off_seconds=0,
            settle_seconds=0,
            run_fn=fake,
        )
        with self.assertRaises(BackendError) as ctx:
            power.off()
        self.assertIn("1-1.2", str(ctx.exception))

    def test_companion_params_must_be_set_together(self):
        with self.assertRaises(BackendError):
            UhubctlPower("h", 1, usb3_hub_location="2-1.2", off_seconds=0,
                         settle_seconds=0, run_fn=FakeRun())
        with self.assertRaises(BackendError):
            UhubctlPower("h", 1, usb3_port=2, off_seconds=0,
                         settle_seconds=0, run_fn=FakeRun())


RPIBOOT_LSUSB = (
    "Bus 001 Device 002: ID 0a5c:2711 Broadcom Corp BCM2710 Boot\n"
    "Bus 001 Device 001: ID 1d6b:0002 Linux Foundation 2.0 root hub\n"
)


class TestWatchdogPower(unittest.TestCase):
    """Watchdog reboot backend checks with fake `lsusb` output."""

    def setUp(self):
        patch_which(self)

    def test_wait_returns_when_enumerated(self):
        fake = FakeRun(outputs={"lsusb": RPIBOOT_LSUSB})
        power = WatchdogPower(run_fn=fake, poll_interval=0.0)
        self.assertTrue(power.wait_for_rpiboot(wait_seconds=1.0))
        self.assertEqual(fake.commands, [["lsusb"]])

    def test_match_is_case_insensitive(self):
        fake = FakeRun(outputs={"lsusb": "ID 0A5C:2711 Broadcom\n"})
        power = WatchdogPower(run_fn=fake, poll_interval=0.0)
        self.assertTrue(power.wait_for_rpiboot(wait_seconds=1.0))

    def test_wait_times_out(self):
        other = "Bus 001 Device 002: ID 1234:5678 X\n"
        fake = FakeRun(outputs={"lsusb": other})
        power = WatchdogPower(run_fn=fake, poll_interval=0.0)
        with self.assertRaises(BackendError) as ctx:
            power.wait_for_rpiboot(wait_seconds=0)
        self.assertIn("0a5c:2711", str(ctx.exception))

    def test_lsusb_failure_raises(self):
        fake = FakeRun(fail_commands={"lsusb"})
        power = WatchdogPower(run_fn=fake, poll_interval=0.0)
        with self.assertRaises(BackendError):
            power.wait_for_rpiboot(wait_seconds=1.0)

    def test_off_and_on_are_no_ops(self):
        fake = FakeRun(outputs={"lsusb": RPIBOOT_LSUSB})
        power = WatchdogPower(run_fn=fake, poll_interval=0.0)
        power.off()
        power.on()
        power.cycle()
        self.assertEqual(fake.commands, [["lsusb"]])

    def test_missing_lsusb_binary(self):
        with mock.patch("tools.hil.backends.shutil.which", return_value=None):
            with self.assertRaises(BackendError):
                WatchdogPower(run_fn=FakeRun())


class TestDeploy(unittest.TestCase):
    """rpiboot deployer backend checks."""

    def setUp(self):
        patch_which(self)

    def _make_firmware(self, firmware_dir):
        os.makedirs(firmware_dir, exist_ok=True)
        for name in ("bootcode4.bin", "start4.elf", "fixup4.dat",
                     "bcm2711-rpi-400.dtb", "config.txt"):
            with open(os.path.join(firmware_dir, name), "wb") as handle:
                handle.write(name.encode())
        with open(os.path.join(firmware_dir, "kernel8.img"), "wb") as handle:
            handle.write(b"kernel")

    def test_build_package_copies_blobs(self):
        with tempfile.TemporaryDirectory() as tmp:
            firmware_dir = os.path.join(tmp, "fw")
            self._make_firmware(firmware_dir)
            deploy = RpibootDeploy(
                firmware_dir, "kernel8.img",
                package_files=("bootcode4.bin", "start4.elf", "fixup4.dat",
                               "bcm2711-rpi-400.dtb", "config.txt"),
                run_fn=FakeRun(),
            )
            package = deploy.build_package(os.path.join(tmp, "pkg"))
            for name in ("bootcode4.bin", "start4.elf", "fixup4.dat",
                         "bcm2711-rpi-400.dtb", "config.txt", "kernel8.img"):
                self.assertTrue(
                    os.path.isfile(os.path.join(package, name)), name
                )

    def test_build_package_converts_kernel_elf(self):
        with tempfile.TemporaryDirectory() as tmp:
            firmware_dir = os.path.join(tmp, "fw")
            self._make_firmware(firmware_dir)
            elf = os.path.join(tmp, "kernel.elf")
            with open(elf, "wb") as handle:
                handle.write(b"\x7fELF")
            fake = FakeRun()
            deploy = RpibootDeploy(
                firmware_dir,
                "kernel8.img",
                package_files=("bootcode4.bin",),
                kernel_elf=elf,
                run_fn=fake,
            )
            pkg = deploy.build_package(os.path.join(tmp, "pkg"))
            self.assertEqual(
                fake.commands,
                [
                    [
                        "llvm-objcopy",
                        "-O",
                        "binary",
                        elf,
                        os.path.join(pkg, "kernel8.img"),
                    ]
                ],
            )

    def test_missing_blob_raises(self):
        with tempfile.TemporaryDirectory() as tmp:
            firmware_dir = os.path.join(tmp, "fw")
            os.makedirs(firmware_dir)
            deploy = RpibootDeploy(firmware_dir, "kernel8.img",
                                   package_files=("start4.elf",),
                                   run_fn=FakeRun())
            with self.assertRaises(BackendError):
                deploy.build_package(os.path.join(tmp, "pkg"))

    def test_load_invokes_rpiboot(self):
        fake = FakeRun()
        deploy = RpibootDeploy("fw", "kernel8.img", run_fn=fake)
        self.assertTrue(deploy.load("/pkg"))
        self.assertEqual(fake.commands, [["rpiboot", "-d", "/pkg"]])


DMESG_TEXT = (
    "[ 100.1] usb 1-1.2: new high-speed USB device number 5 using xhci_hcd\n"
    "[ 100.2] cdc_acm 1-1.2:1.0: ttyACM0: USB ACM device\n"
)

USBMON_TEXT = (
    "dd5d0080 S Ci:1:001:0 s a3 00 0000 0002 0004 4 <\n"
    "dd5d0280 S Co:1:005:0 s 80 06 0100 0000 0012 18 <\n"
    "dd5d0280 C Ci:1:005:0 0 18 = 12010002\n"
    "dd5d0400 S Co:1:005:0 s 00 05 0005 0000 0000 0 <\n"
    "dd5d0580 S Co:1:005:0 s 80 06 0301 0409 0004 4 <\n"
    "dd5d0700 S Co:1:005:0 s 80 06 0200 0000 0009 9 <\n"
)

LSUSB_TEXT = (
    "Bus 001 Device 005: ID 1234:5678 Microkernel USB CDC-ACM console\n"
    "  bcdUSB               2.00\n"
    "  bDeviceClass            2 Communications\n"
    "  idVendor           0x1234\n"
    "  idProduct          0x5678\n"
    "  bcdDevice            1.00\n"
    "  iProduct            2 USB CDC-ACM console\n"
)


class TestCollectors(unittest.TestCase):
    """Telemetry collector checks with canned host tool output."""

    def test_dmesg_collector(self):
        fake = FakeRun(outputs={"dmesg": DMESG_TEXT})
        self.assertIn("new high-speed USB device",
                      DmesgCollector(run_fn=fake).collect())

    def test_dmesg_baseline_filters_stale_lines(self):
        calls = [DMESG_TEXT, DMESG_TEXT + "[ 200.0] fresh boot event\n"]

        def seq_run(command, timeout=None):
            return 0, calls.pop(0), ""

        col = DmesgCollector(run_fn=seq_run)
        col.mark_baseline()
        delta = col.collect()
        self.assertNotIn("new high-speed USB device", delta)
        self.assertIn("fresh boot event", delta)

    def test_usbmon_collector(self):
        fake = FakeRun(outputs={"cat": USBMON_TEXT})
        text = UsbmonCollector("1", run_fn=fake).collect()
        self.assertEqual(text.count("S Co:1:005:0"), 4)

    def test_usbmon_timeout_keeps_partial_output(self):
        def timeout_run(command, timeout=None):
            return 124, USBMON_TEXT, ""

        text = UsbmonCollector("1", run_fn=timeout_run).collect()
        self.assertEqual(text.count("S Co:1:005:0"), 4)

    def test_lsusb_parse_bcd_device(self):
        self.assertEqual(LsusbCollector.parse_bcd_device(LSUSB_TEXT), "1.00")
        self.assertIsNone(LsusbCollector.parse_bcd_device("no data"))

    def test_lsusb_collector_command(self):
        fake = FakeRun(outputs={"lsusb": LSUSB_TEXT})
        LsusbCollector("1234", "5678", run_fn=fake).collect()
        self.assertEqual(fake.commands,
                         [["lsusb", "-v", "-d", "1234:5678"]])

    def test_console_collector(self):
        stream = io.BytesIO(b"[OK] arm64 GIC timer MMU IPC verified\n")

        def fake_open(device):
            self.assertEqual(device, "/dev/ttyACM0")
            return stream

        text = ConsoleCollector(
            "/dev/ttyACM0", open_fn=fake_open, wait_timeout=0
        ).collect()
        self.assertIn("[OK]", text)

    def test_console_collector_retries_until_ready(self):
        attempts = {"n": 0}

        def delayed_open(device):
            attempts["n"] += 1
            if attempts["n"] < 2:
                raise BackendError("not ready")
            return io.BytesIO(b"[OK] ready\n")

        text = ConsoleCollector(
            "/dev/ttyACM0",
            open_fn=delayed_open,
            wait_timeout=1.0,
            poll_interval=0.0,
        ).collect()
        self.assertEqual(attempts["n"], 2)
        self.assertIn("[OK]", text)


def make_runner(tmp, dmesg_text=DMESG_TEXT, usbmon_text=USBMON_TEXT,
                lsusb_text=LSUSB_TEXT, console_text="[OK] booted\n",
                fail_deploy=False):
    """Build a HilRunner wired to fake backends for one test run."""
    config = load_board_config(BOARD_CONFIG)
    firmware_dir = os.path.join(str(tmp), "fw")
    os.makedirs(firmware_dir, exist_ok=True)
    for name in ("bootcode4.bin", "start4.elf", "fixup4.dat",
                 "bcm2711-rpi-400.dtb", "config.txt", "kernel8.img"):
        with open(os.path.join(firmware_dir, name), "wb") as handle:
            handle.write(name.encode())
    with mock.patch("tools.hil.backends.shutil.which",
                    return_value="/usr/bin/lsusb"):
        power = WatchdogPower(run_fn=FakeRun(outputs={"lsusb": RPIBOOT_LSUSB}),
                              poll_interval=0.0)
    with mock.patch("tools.hil.backends.shutil.which",
                    return_value="/usr/bin/rpiboot"):
        deploy = RpibootDeploy(firmware_dir, "kernel8.img", run_fn=FakeRun(
            fail_commands={"rpiboot"} if fail_deploy else set()))
    dmesg_calls = ["", dmesg_text]
    collectors = {
        "dmesg": DmesgCollector(
            run_fn=lambda cmd, timeout=None: (
                0,
                dmesg_calls.pop(0) if dmesg_calls else dmesg_text,
                "",
            )
        ),
        "usbmon": UsbmonCollector("1", run_fn=FakeRun(outputs={"cat":
                                                               usbmon_text})),
        "lsusb": LsusbCollector("1234", "5678", run_fn=FakeRun(
            outputs={"lsusb": lsusb_text})),
        "console": ConsoleCollector(
            "/dev/ttyACM0",
            open_fn=lambda device: io.BytesIO(console_text.encode()),
            wait_timeout=0,
        ),
    }
    return HilRunner(config, power, deploy, collectors,
                     os.path.join(tmp, "pkg"))


class TestRunner(unittest.TestCase):
    """Milestone loop checks with fake hardware backends."""

    def test_full_loop_passes(self):
        with tempfile.TemporaryDirectory() as tmp:
            runner = make_runner(tmp)
            self.assertTrue(runner.run_boot_loop())

    def test_full_loop_with_uhubctl_power(self):
        with tempfile.TemporaryDirectory() as tmp:
            runner = make_runner(tmp)
            fake = FakeRun()
            with mock.patch("tools.hil.backends.shutil.which",
                            return_value="/usr/bin/uhubctl"):
                runner.power = UhubctlPower(
                    "h",
                    2,
                    usb3_hub_location="h3",
                    usb3_port=2,
                    off_seconds=0,
                    settle_seconds=0,
                    run_fn=fake,
                )
            self.assertTrue(runner.run_boot_loop())
            actions = [(c[2], c[-1]) for c in fake.commands]
            self.assertEqual(
                actions,
                [("h", "off"), ("h3", "off"), ("h", "on"), ("h3", "on")],
            )

    def test_failing_milestone(self):
        with tempfile.TemporaryDirectory() as tmp:
            runner = make_runner(tmp, dmesg_text="nothing relevant")
            self.assertFalse(runner.run_boot_loop())

    def test_deploy_failure(self):
        with tempfile.TemporaryDirectory() as tmp:
            runner = make_runner(tmp, fail_deploy=True)
            with self.assertRaises(BackendError):
                runner.run_boot_loop()

    def test_console_failure_is_reported(self):
        with tempfile.TemporaryDirectory() as tmp:
            runner = make_runner(tmp)
            runner.collectors["console"] = ConsoleCollector(
                "/dev/ttyACM0",
                open_fn=lambda device: (
                    (_ for _ in ()).throw(BackendError("no device"))
                ),
                wait_timeout=0,
            )
            results = runner.collect_milestones()
            ok, detail = results["console"]
            self.assertFalse(ok)
            self.assertIn("no device", detail)

    def test_unknown_collector_reported(self):
        with tempfile.TemporaryDirectory() as tmp:
            runner = make_runner(tmp)
            runner.collectors["mystery"] = object()
            results = runner.collect_milestones()
            self.assertEqual(results["mystery"], (False, "no milestone "
                                                  "checker"))


class TestCli(unittest.TestCase):
    """Command line entry point checks with patched backends."""

    def test_main_passes_with_fake_backends(self):
        from tools.hil import hil

        with tempfile.TemporaryDirectory() as tmp:
            runner = make_runner(tmp)
            with mock.patch.object(hil, "build_backends",
                                   return_value=(runner.power, runner.deploy,
                                                 runner.collectors)):
                self.assertEqual(hil.main(["--board", BOARD_CONFIG]), 0)

    def test_main_fails_on_bad_config(self):
        from tools.hil import hil

        self.assertEqual(
            hil.main(["--board", "/nonexistent/board.yaml"]), 2
        )

    def test_build_backends_watchdog_mode(self):
        from tools.hil import hil

        config = load_board_config(BOARD_CONFIG)
        with mock.patch("tools.hil.backends.shutil.which",
                        return_value="/usr/bin/tool"):
            power, _, _ = hil.build_backends(config)
        self.assertIsInstance(power, WatchdogPower)
        self.assertEqual(power.device_id, "0a5c:2711")
        self.assertEqual(power.wait_seconds, 60.0)
        self.assertEqual(power.poll_interval, 1.0)

    def test_build_backends_uhubctl_mode(self):
        from tools.hil import hil

        with tempfile.NamedTemporaryFile("w", suffix=".yaml",
                                         delete=False) as handle:
            handle.write(
                "board: x\n"
                "power: {reboot_mode: uhubctl, hub_location: '1-1.2', "
                "port: 2, usb3_hub_location: '2-1.2', usb3_port: 2}\n"
                "deploy: {backend: rpiboot, firmware_dir: d, "
                "kernel_image: k.img}\n"
                "telemetry: {console_device: /dev/ttyACM0}\n"
            )
            path = handle.name
        try:
            config = load_board_config(path)
        finally:
            os.unlink(path)
        with mock.patch("tools.hil.backends.shutil.which",
                        return_value="/usr/bin/tool"):
            power, _, _ = hil.build_backends(config)
        self.assertIsInstance(power, UhubctlPower)
        self.assertEqual(power.usb3_hub_location, "2-1.2")
        self.assertEqual(power.usb3_port, 2)

    def test_cli_direct_invocation_imports_cleanly(self):
        import subprocess

        res = subprocess.run(
            [
                sys.executable,
                os.path.join(REPO_ROOT, "tools", "hil", "hil.py"),
                "--board",
                "/nonexistent/board.yaml",
            ],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(res.returncode, 2)
        self.assertIn("board config not found", res.stderr)


if __name__ == "__main__":
    unittest.main()
