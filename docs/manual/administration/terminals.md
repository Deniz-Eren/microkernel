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
`ISIG` for `VINTR`/`VQUIT`/`VSUSP`, `OPOST`, `ONLCR`, `ICRNL`) and job-control
process groups (`tcsetpgrp`, `SIGWINCH`, `SIGHUP`). Under default or BSD
visibility (`_DEFAULT_SOURCE` or `_BSD_SOURCE`), `<termios.h>` also provides
`cfmakeraw()` and the `OXTABS` alias for `TAB3`. `<unistd.h>` defines
`_POSIX_VDISABLE` as `0`.

In non-canonical mode, `ttyserv` enforces the four `VMIN` and `VTIME` cases from
XBD Chapter 11 with `VTIME` in tenths of a second:

- `VMIN == 0, VTIME == 0`: `read()` returns immediately with the available
  bytes, or `0` when the queue is empty.
- `VMIN == 0, VTIME > 0`: `read()` waits until one byte arrives or `VTIME * 100
  ms` elapse, and returns `0` on timeout.
- `VMIN > 0, VTIME == 0`: `read()` blocks until at least `min(VMIN, nbyte)`
  bytes are available (or returns immediately with available bytes under
  `O_NONBLOCK`).
- `VMIN > 0, VTIME > 0`: the first byte starts the inter-byte timer, and each
  further byte restarts it. `read()` returns when `min(VMIN, nbyte)` bytes
  arrive or the timer expires. A bare `Esc` returns after the timeout. A fast
  escape sequence returns all of its bytes together, and bytes with gaps shorter
  than `VTIME` return together.

`ttyserv` also provides:

- `IXON` output control: `VSTOP` (Ctrl-S) suspends output and `VSTART` (Ctrl-Q),
  or any character with `IXANY`, resumes it. `VSTOP` and `VSTART` are consumed
  and never reach the reader. With `IXANY`, the restarting character also
  continues as input. Suspended writes hold their bytes in FIFO order and flush
  when output resumes. `poll(POLLOUT)` stays clear while output is suspended.
  `tcflow()` with `TCOON` resumes suspended output. `tcflush()` with `TCOFLUSH`
  or `TCIOFLUSH` discards buffered and parked output without transmitting it and
  keeps output suspension active.
- `IXOFF` input control: the server sends `VSTOP` when the input queue rises
  above its high water mark. It sends `VSTART` after the queue drains to its low
  water mark or when `IXOFF` is disabled.
- `TAB3` (BSD alias `OXTABS`, under `TABDLY`) with `OPOST`: the server expands
  `\t` to spaces at 8-column tab stops and tracks the output column. `\r` resets
  the column, `\n` resets it when `ONLCR` or `ONLRET` is set, `\b` decrements
  it, and control bytes leave it unchanged. With `OPOST` clear, output bytes
  pass through unchanged.

Network services such as OpenSSH (`sshd`) allocate pseudo-terminal pairs with
`posix_openpt()`, `grantpt()`, `unlockpt()`, and `ptsname()` to attach remote
shells to isolated PTY devices.

## See Also

- [Networking and OpenSSH Setup](networking-and-ssh.md)
- [Standard Devices](../drivers/devices.md)
- [sh](../utilities/sh.md)
