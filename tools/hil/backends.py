##
# @file     backends.py
# @brief     Pluggable power, deployer, and telemetry backends for the HIL loop
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Modular backends for the board-neutral HIL runner.

The module gives the supply backend (`uhubctl`), the image deployer backend
(`rpiboot`), and the telemetry collectors (`dmesg`, `usbmon`, `lsusb`, and the
console device). Every backend runs an injectable command function so tests
substitute fake hardware. See WDR_0011 for the workflow decision.
"""

import os
import shutil
import subprocess
import time


class BackendError(Exception):
    """Raised when a backend command fails or a device is not found."""


def default_run(command, timeout=None):
    """Run a command and return (returncode, stdout, stderr)."""
    result = subprocess.run(
        command,
        capture_output=True,
        text=True,
        timeout=timeout,
        check=False,
    )
    return result.returncode, result.stdout, result.stderr


class PowerBackend:
    """Interface for target 5 V supply control."""

    def off(self):
        """Disconnect the target supply."""
        raise NotImplementedError

    def on(self):
        """Connect the target supply."""
        raise NotImplementedError


class UhubctlPower(PowerBackend):
    """Supply backend that switches a hub port with `uhubctl`."""

    def __init__(
        self, hub_location, port, off_seconds=3.0, settle_seconds=2.0,
        run_fn=None,
    ):
        self.hub_location = str(hub_location)
        self.port = int(port)
        self.off_seconds = float(off_seconds)
        self.settle_seconds = float(settle_seconds)
        self.run_fn = run_fn or default_run
        if shutil.which("uhubctl") is None:
            raise BackendError("uhubctl is not installed on the host")

    def _switch(self, action):
        command = [
            "uhubctl",
            "-l",
            self.hub_location,
            "-p",
            str(self.port),
            "-a",
            action,
        ]
        code, out, err = self.run_fn(command)
        if code != 0:
            raise BackendError(
                f"uhubctl {action} failed: {err.strip() or out.strip()}"
            )

    def off(self):
        self._switch("off")

    def on(self):
        self._switch("on")
        if self.settle_seconds > 0:
            time.sleep(self.settle_seconds)

    def cycle(self):
        """Disconnect, wait, and reconnect the target supply."""
        self.off()
        if self.off_seconds > 0:
            time.sleep(self.off_seconds)
        self.on()


class DeployBackend:
    """Interface for loading the boot package into target RAM."""

    def build_package(self, work_dir):
        """Assemble the boot package and return its directory path."""
        raise NotImplementedError

    def load(self, package_dir):
        """Load the package into target RAM and return True on success."""
        raise NotImplementedError


class RpibootDeploy(DeployBackend):
    """Deployer backend that loads the package with `rpiboot`."""

    def __init__(self, firmware_dir, kernel_image, package_files=(),
                 run_fn=None):
        self.firmware_dir = firmware_dir
        self.kernel_image = kernel_image
        self.package_files = list(package_files)
        self.run_fn = run_fn or default_run
        if shutil.which("rpiboot") is None:
            raise BackendError("rpiboot is not installed on the host")

    def build_package(self, work_dir):
        """Copy the firmware blobs and the kernel image into a package dir."""
        os.makedirs(work_dir, exist_ok=True)
        for name in self.package_files:
            src = os.path.join(self.firmware_dir, name)
            if not os.path.isfile(src):
                raise BackendError(f"missing firmware blob: {src}")
            dst = os.path.join(work_dir, os.path.basename(name))
            shutil.copyfile(src, dst)
        kernel_src = os.path.join(self.firmware_dir, self.kernel_image)
        if not os.path.isfile(kernel_src):
            raise BackendError(f"missing kernel image: {kernel_src}")
        shutil.copyfile(
            kernel_src, os.path.join(work_dir, self.kernel_image)
        )
        return work_dir

    def load(self, package_dir):
        command = ["rpiboot", "-d", package_dir]
        code, out, err = self.run_fn(command, timeout=120)
        if code != 0:
            raise BackendError(
                f"rpiboot failed: {err.strip() or out.strip()}"
            )
        return True


class TelemetryCollector:
    """Interface for one telemetry source."""

    def collect(self):
        """Return the collected telemetry as text."""
        raise NotImplementedError


class DmesgCollector(TelemetryCollector):
    """Collector for host kernel ring buffer messages."""

    def __init__(self, run_fn=None, timeout=5.0):
        self.run_fn = run_fn or default_run
        self.timeout = timeout

    def collect(self):
        code, out, err = self.run_fn(["dmesg", "--color=never"],
                                     timeout=self.timeout)
        if code != 0:
            raise BackendError(f"dmesg failed: {err.strip()}")
        return out


class UsbmonCollector(TelemetryCollector):
    """Collector for the raw USB bus capture of one bus."""

    def __init__(self, bus, run_fn=None, timeout=5.0):
        self.bus = str(bus)
        self.run_fn = run_fn or default_run
        self.timeout = timeout

    def collect(self):
        path = f"/sys/kernel/debug/usb/usbmon/{self.bus}u"
        code, out, err = self.run_fn(["cat", path], timeout=self.timeout)
        if code != 0:
            raise BackendError(
                f"usbmon read of {path} failed: {err.strip()}"
            )
        return out


class LsusbCollector(TelemetryCollector):
    """Collector for the USB descriptor dump of one vendor and product."""

    def __init__(self, vendor_id, product_id, run_fn=None, timeout=5.0):
        self.vendor_id = str(vendor_id)
        self.product_id = str(product_id)
        self.run_fn = run_fn or default_run
        self.timeout = timeout

    def collect(self):
        device = f"{self.vendor_id}:{self.product_id}"
        code, out, err = self.run_fn(
            ["lsusb", "-v", "-d", device], timeout=self.timeout
        )
        if code != 0:
            raise BackendError(f"lsusb -v -d {device} failed: {err.strip()}")
        return out

    @staticmethod
    def parse_bcd_device(text):
        """Return the bcdDevice value from an `lsusb -v` dump as text."""
        for line in text.splitlines():
            if "bcdDevice" in line:
                return line.split("bcdDevice")[1].strip()
        return None


class ConsoleCollector(TelemetryCollector):
    """Collector for the CDC-ACM console device stream."""

    def __init__(self, device, read_bytes=4096, open_fn=None):
        self.device = device
        self.read_bytes = read_bytes
        self.open_fn = open_fn or self._open_console

    @staticmethod
    def _open_console(device):
        try:
            return open(device, "rb", buffering=0)
        except OSError as exc:
            raise BackendError(f"cannot open console {device}: {exc}") from exc

    def collect(self):
        with self.open_fn(self.device) as stream:
            data = stream.read(self.read_bytes)
        if data is None:
            return ""
        return data.decode("utf-8", errors="replace")
