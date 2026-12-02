# Programming Guide

This section explains how to build Ring 3 applications and system servers for
`microkernel`. It covers IPC addressing, reserved IDs, C libraries, and kernel
system calls.

- [Processes, IPC Servers, and Reserved IDs](processes-and-ipc.md): Process
  creation, `sysproc` name registration, allowed IDs, and message passing.
- [System Interfaces and ABI Conventions](interfaces.md): Calling conventions,
  ELF startup, file descriptors, and freestanding C17 rules.
- [Libraries Reference](libraries/index.md): `libc`, threads, signals, futexes,
  and shared libraries (`zlib`, OpenSSL, `libarchive`).
- [System Calls Reference](syscalls/index.md): Direct Ring 0 system calls and
  kernel error codes.

```{toctree}
:maxdepth: 2

processes-and-ipc
interfaces
libraries/index
syscalls/index
```
