# Networking and OpenSSH Setup

Network protocols and remote login operate completely in Ring 3 through
`netserv` (`/dev/net`) and OpenSSH (`sshd`).

## Ring 3 TCP/IP Stack (`netserv`)

`netserv` owns the network interface hardware and the TCP/IP protocol engine:

- **Loopback (`127.0.0.1`):** Available in all builds for local socket tests and
  inter-service TCP/UDP connections.
- **`x86-64` QEMU NIC:** Drives the Modern VirtIO 1.0 `virtio-net-pci` Ethernet
  device over `SYS_VM_MAP_MMIO`, `SYS_DMA_ALLOC`, and `CAP_SYS_INTR`.
- **`arm64` QEMU NIC:** Drives the QEMU `usb-net` CDC-ECM Ethernet device on the
  BCM2711 DWC2 host controller (`0xFE980000`, GIC-400 SPI 73) with chapter 9
  enumeration and bulk endpoint packetization.
- **Socket routing:** `libc` routes `AF_INET` and `AF_INET6` sockets to
  `/dev/net` and `AF_UNIX` sockets to `sockserv` (`/dev/sock`).

## OpenSSH (`sshd` and `ssh-keygen`)

The x86-64 and arm64 systems ship dynamically linked OpenSSH binaries (`sshd`,
`sshd-session`, and `ssh-keygen`) linked against `libc.so`, `libcrypto.so.3`,
and `libz.so.1`.

1. On first interactive boot, `/boot/sshd-setup` creates host keys (if missing)
   and prepares `/mnt/etc/ssh/`.
2. Start or verify the SSH service over QEMU user-mode networking port
   forwarding (tested automatically by `ipc.sshd_e2e` and `ipc.sshd_e2e_arm64`).

```{warning}
Replace development host keys and test credentials before exposing `sshd` on an
untrusted network.
```

## See Also

- [Service Isolation, SSH Keys, and Auditing](../security/hardening.md)
- [Serial Consoles and PTY Terminals](terminals.md)
