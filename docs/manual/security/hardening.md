# Service Isolation, SSH Keys, and Auditing

Follow these operational rules when administering `microkernel` systems and
network services.

## Service Isolation and Least Privilege

- Grant `CAP_SYS_INTR` only to Ring 3 device driver servers that interact
  directly with hardware (`ttyserv`, `blkdrv`, `netserv`, `rtcdrv`, `usbserv`).
- Keep application servers, shells, and network daemons without hardware
  capabilities.
- Run network services over `/dev/net` and isolate remote sessions inside
  dedicated PTYs allocated by `ttyserv`.

## Entropy and OpenSSH Keys

- Kernel entropy comes from `SYS_GETENTROPY` (`getentropy()` in `libc`), which
  feeds OpenSSL (`libcrypto.so.3`) and `ssh-keygen`.
- Generate fresh host keys with `ssh-keygen` on target deployments rather than
  reusing build-time test keys.

## Build-Time Boundary Auditing

The automated test suite enforces key security invariants on every build:

- `arch.microkernel_boundary` verifies that no unapproved system calls, Ring 0
  policy modules, or production `SYS_DEBUG_LOG` calls enter the tree.
- `posix.headers` and `posix.symbol_diff` check public ABI cleanliness.

## See Also

- [Networking and OpenSSH Setup](../administration/networking-and-ssh.md)
- [Ring 0/3 Boundary and Capabilities](privilege-model.md)
