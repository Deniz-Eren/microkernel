# Microkernel Manual

This manual documents `microkernel` for end users, programmers, and system
administrators. User space targets interfaces from POSIX.1-2024 (IEEE Std
1003.1-2024 / ISO/IEC/IEEE 9945:2026).

```{note}
POSIX® is a registered trademark of the Institute of Electrical and Electronic
Engineers, Inc. This operating system targets interfaces from IEEE Std
1003.1-2024 and makes no claim of official certification.
```

## Audience Guide

- **End users:** Start with [Getting Started](getting-started/index.md) and the
  [Utilities Reference](utilities/index.md).
- **System administrators:** Read [System
  Administration](administration/index.md), [Device Drivers](drivers/index.md),
  and the [Security Guide](security/index.md).
- **Programmers:** Read [System Architecture](architecture/index.md), the
  [Programming Guide](programming/index.md), and [Device
  Drivers](drivers/index.md).

## Manual Sections

- [Getting Started](getting-started/index.md): Build setup, first boot, shell
  operation, and testing new user programs.
- [System Architecture](architecture/index.md): Microkernel boundary, Ring 0 and
  Ring 3 isolation, IPC, memory layout, and dynamic linking.
- [System Administration](administration/index.md): Boot archives, persistent
  storage, consoles, networking, OpenSSH, and Raspberry Pi 400 hardware.
- [Device Drivers](drivers/index.md): Ring 3 driver model, standard `/dev/`
  services, and writing new drivers.
- [Programming Guide](programming/index.md): Process creation, IPC servers,
  reserved IDs, C libraries, and kernel system calls.
- [Security Guide](security/index.md): Privilege boundaries, capabilities, W^X
  memory protection, and service hardening.
- [Utilities Reference](utilities/index.md): Command documentation and shell
  built-in commands.

```{toctree}
:maxdepth: 2
:caption: Manual Contents

getting-started/index
architecture/index
administration/index
drivers/index
programming/index
security/index
utilities/index
```
