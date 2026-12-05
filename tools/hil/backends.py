##
# @file     backends.py
# @brief    Pluggable power, deployer, and telemetry backends for the HIL loop
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

"""Modular backends for the board-neutral HIL runner.

The module gives the reboot backends (`watchdog` and `uhubctl`), the image
deployer backend (`rpiboot`), and the telemetry collectors (`dmesg`, `usbmon`,
`lsusb`, and the console device). Every backend runs an injectable command
function so tests substitute fake hardware. See WDR_0011 for the workflow
decision.
"""

import os
import select
import shutil
import subprocess
import time

try:
    import termios
except ImportError:  # pragma: no cover
    termios = None


TIMEOUT_RC = 124


class BackendError(Exception):
    """Raised when a backend command fails or a device is not found."""


def default_run(command, timeout=None):
    """Run a command and return (returncode, stdout, stderr).

    On timeout, returns (124, partial_stdout, partial_stderr) so streaming
    collectors (such as usbmon) keep their captured output instead of crashing.
    """
    try:
        result = subprocess.run(
            command,
            capture_output=True,
            text=True,
            timeout=timeout,
            check=False,
        )
        return result.returncode, result.stdout, result.stderr
    except subprocess.TimeoutExpired as exc:
        out = exc.stdout or ""
        err = exc.stderr or ""
        if isinstance(out, bytes):
            out = out.decode("utf-8", errors="replace")
        if isinstance(err, bytes):
            err = err.decode("utf-8", errors="replace")
        return TIMEOUT_RC, out, err


class PowerBackend:
    """Interface for target 5 V supply control."""

    def off(self):
        """Disconnect the target supply."""
        raise NotImplementedError

    def on(self):
        """Connect the target supply."""
        raise NotImplementedError


class WatchdogPower(PowerBackend):
    """Reboot backend for target hardware watchdog self-reset.

    The target `_start` code arms its hardware watchdog, so the host never cuts
    5 V `VBUS`. When a test completes, hangs, or faults, the watchdog resets the
    SoC and the target re-enters Boot ROM `RPIBOOT` RAM-load mode while supply
    stays connected. The backend polls `lsusb` until the `RPIBOOT` device
    re-appears. See WDR_0011 option A.
    """

    def __init__(
        self,
        device_id="0a5c:2711",
        wait_seconds=60.0,
        poll_interval=1.0,
        run_fn=None,
    ):
        self.device_id = str(device_id)
        self.wait_seconds = float(wait_seconds)
        self.poll_interval = float(poll_interval)
        self.run_fn = run_fn or default_run
        if shutil.which("lsusb") is None:
            raise BackendError("lsusb is not installed on the host")

    def off(self):
        """Do nothing: watchdog resets keep 5 V `VBUS` connected."""

    def on(self):
        """Do nothing: watchdog resets keep 5 V `VBUS` connected."""

    def is_enumerated(self):
        """Return True when the RPIBOOT device is visible on the host bus."""
        code, out, err = self.run_fn(["lsusb"], timeout=5.0)
        if code != 0:
            raise BackendError(f"lsusb failed: {err.strip() or out.strip()}")
        return self.device_id.lower() in out.lower()

    def wait_for_rpiboot(self, wait_seconds=None):
        """Poll until the target re-enters `RPIBOOT` or the wait expires."""
        limit = self.wait_seconds if wait_seconds is None else float(
            wait_seconds
        )
        deadline = time.monotonic() + max(0.0, limit)
        while True:
            if self.is_enumerated():
                return True
            if time.monotonic() >= deadline:
                raise BackendError(
                    f"target {self.device_id} did not re-enter RPIBOOT "
                    f"within {limit} s"
                )
            if self.poll_interval > 0:
                time.sleep(self.poll_interval)

    def cycle(self):
        """Wait for the target watchdog self-reset into `RPIBOOT` mode."""
        self.wait_for_rpiboot()


class UhubctlPower(PowerBackend):
    """Supply backend that switches a hub port with `uhubctl`.

    On dual-tier USB 3.x hubs the port exists once in the USB 2.0 hub and once
    in the USB 3.0 companion hub. Set `usb3_hub_location` and `usb3_port` to
    switch both tiers so `VBUS` actually drops.
    """

    def __init__(
        self,
        hub_location,
        port,
        usb3_hub_location=None,
        usb3_port=None,
        off_seconds=3.0,
        settle_seconds=2.0,
        run_fn=None,
    ):
        self.hub_location = str(hub_location)
        self.port = int(port)
        self.usb3_hub_location = (
            None if usb3_hub_location is None else str(usb3_hub_location)
        )
        self.usb3_port = None if usb3_port is None else int(usb3_port)
        self.off_seconds = float(off_seconds)
        self.settle_seconds = float(settle_seconds)
        self.run_fn = run_fn or default_run
        if (self.usb3_hub_location is None) != (self.usb3_port is None):
            raise BackendError(
                "usb3_hub_location and usb3_port must be set together"
            )
        if shutil.which("uhubctl") is None:
            raise BackendError("uhubctl is not installed on the host")

    def _targets(self):
        targets = [(self.hub_location, self.port)]
        if self.usb3_hub_location is not None:
            targets.append((self.usb3_hub_location, self.usb3_port))
        return targets

    def _switch(self, action):
        for location, port in self._targets():
            command = [
                "uhubctl",
                "-l",
                location,
                "-p",
                str(port),
                "-a",
                action,
            ]
            code, out, err = self.run_fn(command)
            if code != 0:
                raise BackendError(
                    f"uhubctl {action} failed on {location} port {port}: "
                    f"{err.strip() or out.strip()}"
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

    def __init__(
        self,
        firmware_dir,
        kernel_image,
        package_files=(),
        kernel_elf=None,
        objcopy="llvm-objcopy",
        run_fn=None,
    ):
        self.firmware_dir = firmware_dir
        self.kernel_image = kernel_image
        self.package_files = list(package_files)
        self.kernel_elf = kernel_elf
        self.objcopy = objcopy
        self.run_fn = run_fn or default_run
        if shutil.which("rpiboot") is None:
            raise BackendError("rpiboot is not installed on the host")

    def build_package(self, work_dir):
        """Copy firmware blobs and prepare kernel image into package dir."""
        os.makedirs(work_dir, exist_ok=True)
        for name in self.package_files:
            src = os.path.join(self.firmware_dir, name)
            if not os.path.isfile(src):
                raise BackendError(f"missing firmware blob: {src}")
            dst = os.path.join(work_dir, os.path.basename(name))
            shutil.copyfile(src, dst)
        kernel_dst = os.path.join(work_dir, self.kernel_image)
        if self.kernel_elf:
            if not os.path.isfile(self.kernel_elf):
                raise BackendError(f"missing kernel ELF: {self.kernel_elf}")
            code, out, err = self.run_fn(
                [self.objcopy, "-O", "binary", self.kernel_elf, kernel_dst]
            )
            if code != 0:
                raise BackendError(
                    f"objcopy failed: {err.strip() or out.strip()}"
                )
        else:
            kernel_src = os.path.join(self.firmware_dir, self.kernel_image)
            if not os.path.isfile(kernel_src):
                raise BackendError(f"missing kernel image: {kernel_src}")
            shutil.copyfile(kernel_src, kernel_dst)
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
        self._baseline_lines = 0

    def _read_raw(self):
        code, out, err = self.run_fn(
            ["dmesg", "--color=never"], timeout=self.timeout
        )
        if code != 0:
            raise BackendError(f"dmesg failed: {err.strip()}")
        return out

    def mark_baseline(self):
        """Record current ring buffer length so stale messages are ignored."""
        self._baseline_lines = len(self._read_raw().splitlines())

    def collect(self):
        text = self._read_raw()
        if self._baseline_lines <= 0:
            return text
        lines = text.splitlines()
        if len(lines) < self._baseline_lines:
            return text
        return "\n".join(lines[self._baseline_lines :])


class UsbmonCollector(TelemetryCollector):
    """Collector for raw USB bus capture of one streaming usbmon bus."""

    def __init__(self, bus, run_fn=None, timeout=5.0, popen_fn=None):
        self.bus = str(bus)
        self.run_fn = run_fn or default_run
        self.timeout = timeout
        self.popen_fn = popen_fn
        self._proc = None
        self._captured = None

    def _path(self):
        return f"/sys/kernel/debug/usb/usbmon/{self.bus}u"

    def start(self):
        """Start streaming capture in the background when popen_fn is used."""
        self._captured = None
        if self.popen_fn is None:
            return
        self._proc = self.popen_fn(["cat", self._path()])

    def stop(self):
        """Stop background capture and store its accumulated output."""
        if self._proc is None:
            return
        proc = self._proc
        self._proc = None
        if proc.poll() is None:
            proc.terminate()
        try:
            out, _ = proc.communicate(timeout=2.0)
        except subprocess.TimeoutExpired:
            proc.kill()
            out, _ = proc.communicate(timeout=2.0)
        if isinstance(out, bytes):
            out = out.decode("utf-8", errors="replace")
        self._captured = out or ""

    def collect(self):
        if self._captured is not None:
            return self._captured
        path = self._path()
        code, out, err = self.run_fn(["cat", path], timeout=self.timeout)
        if code not in (0, TIMEOUT_RC):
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

    def __init__(
        self,
        device,
        read_bytes=4096,
        open_fn=None,
        wait_timeout=5.0,
        read_timeout=2.0,
        poll_interval=0.1,
    ):
        self.device = device
        self.read_bytes = read_bytes
        self.open_fn = open_fn
        self.wait_timeout = float(wait_timeout)
        self.read_timeout = float(read_timeout)
        self.poll_interval = float(poll_interval)

    @staticmethod
    def _configure_tty(fd):
        if termios is None or not os.isatty(fd):
            return
        attrs = termios.tcgetattr(fd)
        # Raw mode: disable echo, canonical buffering, and signal chars.
        attrs[0] &= ~(
            termios.IGNBRK
            | termios.BRKINT
            | termios.PARMRK
            | termios.ISTRIP
            | termios.INLCR
            | termios.IGNCR
            | termios.ICRNL
            | termios.IXON
        )
        attrs[1] &= ~termios.OPOST
        attrs[2] |= termios.CS8 | termios.CREAD | termios.CLOCAL
        attrs[3] &= ~(
            termios.ECHO
            | termios.ECHONL
            | termios.ICANON
            | termios.ISIG
            | termios.IEXTEN
        )
        attrs[6][termios.VMIN] = 0
        attrs[6][termios.VTIME] = 0
        termios.tcsetattr(fd, termios.TCSANOW, attrs)

    def _open_with_wait(self):
        opener = self.open_fn or self._open_console
        deadline = time.monotonic() + max(0.0, self.wait_timeout)
        last_err = None
        while True:
            try:
                return opener(self.device)
            except BackendError as exc:
                last_err = exc
                if time.monotonic() >= deadline:
                    raise last_err
                if self.poll_interval > 0:
                    time.sleep(self.poll_interval)

    @staticmethod
    def _open_console(device):
        try:
            fd = os.open(device, os.O_RDONLY | os.O_NONBLOCK)
        except OSError as exc:
            raise BackendError(f"cannot open console {device}: {exc}") from exc
        try:
            ConsoleCollector._configure_tty(fd)
            return os.fdopen(fd, "rb", buffering=0)
        except OSError as exc:
            os.close(fd)
            raise BackendError(f"cannot setup console {device}: {exc}") from exc

    def collect(self):
        with self._open_with_wait() as stream:
            if self.open_fn is not None:
                data = stream.read(self.read_bytes)
                if data is None:
                    return ""
                return data.decode("utf-8", errors="replace")
            fd = stream.fileno()
            buf = bytearray()
            deadline = time.monotonic() + max(0.1, self.read_timeout)
            while len(buf) < self.read_bytes:
                rem = deadline - time.monotonic()
                if rem <= 0:
                    break
                ready, _, _ = select.select([fd], [], [], min(rem, 0.2))
                if not ready:
                    continue
                chunk = os.read(fd, self.read_bytes - len(buf))
                if not chunk:
                    break
                buf.extend(chunk)
        return bytes(buf).decode("utf-8", errors="replace")
