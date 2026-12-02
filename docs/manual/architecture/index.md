# System Architecture

This section describes the core design of `microkernel`, including privilege
separation, message passing, virtual memory, and dynamic linking.

- [Microkernel Design and Ring Isolation](microkernel.md): Responsibilities of
  Ring 0 and isolated Ring 3 system servers.
- [Synchronous IPC and Channels](ipc.md): Message passing, scatter-gather IOVs,
  pulses, and priority inheritance.
- [Virtual Memory, W^X, and Shared Memory](memory.md): Address space layout,
  copy-on-write `fork`, and `SHM` objects.
- [Dynamic Linking and Shared Libraries](dynamic-linking.md): `/boot/ld.so`,
  `libc.so`, `dlopen`, and `ldconfig`.

```{toctree}
:maxdepth: 2

microkernel
ipc
memory
dynamic-linking
```
