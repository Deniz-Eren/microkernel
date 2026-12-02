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

Network services such as OpenSSH (`sshd`) allocate pseudo-terminal pairs with
`posix_openpt()`, `grantpt()`, `unlockpt()`, and `ptsname()` to attach remote
shells to isolated PTY devices.

## See Also

- [Networking and OpenSSH Setup](networking-and-ssh.md)
- [Standard Devices](../drivers/devices.md)
- [sh](../utilities/sh.md)
