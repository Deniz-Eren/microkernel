# Standard Devices

System servers register well-known device paths with `sysproc` (PID 1, channel
1). Applications access most devices through standard `libc` file and socket
functions rather than raw IPC messages.

## Active Ring 3 System Servers

| Path | Server | Role and Backend |
| --- | --- | --- |
| *(PID 1, ch 1)* | `sysproc` | System name registry and boot info |
| `/dev/vfs` | `vfsserv` | VFS (`bootfs`, `tmpfs`, `ext2` via `/dev/blk`) |
| `/dev/tty` | `ttyserv` | Serial console and PTYs (16550 / PL011) |
| `/dev/pipe` | `pipeserv` | POSIX pipes and FIFOs |
| `/dev/sock` | `sockserv` | `AF_UNIX` sockets and `SCM_RIGHTS` |
| `/dev/blk` | `blkdrv` | Block storage (virtio-blk x86-64, EMMC2 arm64) |
| `/dev/net` | `netserv` | TCP/IP stack and loopback (`e1000` `x86-64`) |
| `/dev/rtc` | `rtcdrv` | Clock IRQs (CMOS RTC / BCM2711 Timer) |
| `/dev/echo` | `ipcserv` | Reference synchronous IPC echo service |
| *(CDC-ACM)* | `usbserv` | USB 2.0 device stack (BCM2711 DWC2 PIO) |

## See Also

- [Ring 3 Driver Model](driver-model.md)
- [Processes, IPC Servers, and Reserved
  IDs](../programming/processes-and-ipc.md)
