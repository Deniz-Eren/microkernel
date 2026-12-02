# System Calls Reference

Ring 0 exposes 67 system calls (`SYS_DEBUG_LOG = 0` through `SYS_SIGQUEUE = 66`)
defined in `<sys/microkernel.h>`.

- [Process, Thread, and IPC System Calls](process-and-ipc.md): Channels,
  messages, pulses, processes, threads, futexes, and credentials.
- [Memory, Signal, Clock, and Hardware System Calls](memory-and-io.md): Virtual
  memory, `SHM`, signals, clocks, timers, FDs, MMIO, DMA, and PCI.
- [Kernel Return Values and Error Codes](error-codes.md): Negative `errno`
  return conventions and common failure codes.

```{toctree}
:maxdepth: 2

process-and-ipc
memory-and-io
error-codes
```
