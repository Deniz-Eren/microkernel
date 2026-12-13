# Serial Consoles and PTY Terminals

All interactive terminal I/O passes through the Ring 3 terminal server
(`ttyserv`, registered as `/dev/tty`).

## Hardware Serial Consoles

- **`x86-64`:** Uses the 16550 UART (`COM1`, port `0x3F8`, IRQ 4) at 115200
  baud.
- **`arm64`:** Uses the BCM2711 PL011 UART (`0xFE201000`, GIC SPI 121) at 115200
  baud (48 MHz reference clock). On physical Raspberry Pi 400 hardware without a
  UART cable, `usbserv` provides a USB CDC-ACM serial console (`/dev/ttyACM0` on
  the host).

## Line Discipline and Pseudo-Terminals

`ttyserv` provides POSIX `termios` line discipline features (`ICANON`, `ECHO`,
`ISIG`, `OPOST`, `ONLCR`, `ICRNL`) and job-control process groups (`tcsetpgrp`,
`SIGWINCH`, `SIGHUP`).

In non-canonical mode, `ttyserv` enforces the four `VMIN` and `VTIME` cases from
XBD Chapter 11 with `VTIME` in tenths of a second:

- `VMIN == 0, VTIME == 0`: `read()` returns immediately with the available
  bytes, or `0` when the queue is empty.
- `VMIN == 0, VTIME > 0`: `read()` waits until one byte arrives or `VTIME * 100
  ms` elapse, and returns `0` on timeout.
- `VMIN > 0, VTIME == 0`: `read()` blocks until at least `VMIN` bytes are
  available.
- `VMIN > 0, VTIME > 0`: the first byte starts the inter-byte timer, and each
  further byte restarts it. `read()` returns when `VMIN` bytes arrive or the
  timer expires. A bare `Esc` returns after the timeout. A fast escape sequence
  returns all of its bytes together, and bytes with gaps shorter than `VTIME`
  return together.

`ttyserv` also provides:

- `IXON` output control: `VSTOP` (Ctrl-S) suspends output and `VSTART` (Ctrl-Q),
  or any character with `IXANY`, resumes it. `VSTOP` and `VSTART` are consumed
  and never reach the reader. With `IXANY`, the restarting character also
  continues as input. Suspended writes hold their bytes on the terminal and
  flush when output resumes. `tcflow()` with `TCOON` and `tcflush()` resume
  suspended output.
- `IXOFF` input control: the server sends `VSTOP` when the input queue rises
  above its high water mark and `VSTART` after the queue drains to its low water
  mark.
- `OXTABS` (`TABDLY` with `TAB3`) under `OPOST`: the server expands `\t` to
  spaces at 8-column tab stops and tracks the output column (`\r` and `\n` reset
  the column, `\b` decrements it). With `OPOST` clear, output bytes pass through
  unchanged.

Network services such as OpenSSH (`sshd`) allocate pseudo-terminal pairs with
`posix_openpt()`, `grantpt()`, `unlockpt()`, and `ptsname()` to attach remote
shells to isolated PTY devices.

## See Also

- [Networking and OpenSSH Setup](networking-and-ssh.md)
- [Standard Devices](../drivers/devices.md)
- [sh](../utilities/sh.md)
