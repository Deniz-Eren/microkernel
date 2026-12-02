# System Administration

This section covers operating `microkernel` in virtual machines and on target
hardware, including storage, consoles, networking, OpenSSH, and Raspberry Pi 400
bring-up.

- [Boot Archive and Persistent Storage](boot-and-storage.md): `boot.tar` layout,
  `tmpfs`, and writable `ext2` mounts on `/mnt`.
- [Serial Consoles and PTY Terminals](terminals.md): Serial line setup,
  `ttyserv`, and pseudo-terminals for interactive sessions.
- [Networking and OpenSSH Setup](networking-and-ssh.md): `netserv`,
  host-to-guest port forwarding, and `sshd` configuration.
- [Raspberry Pi 400 Hardware Setup](raspberry-pi-400.md): Single-cable USB-C
  `RPIBOOT` and hardware watchdog recovery.

```{toctree}
:maxdepth: 2

boot-and-storage
terminals
networking-and-ssh
raspberry-pi-400
```
