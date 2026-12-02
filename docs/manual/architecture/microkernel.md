# Microkernel Design and Ring Isolation

`microkernel` keeps Ring 0 small and places all operating system services in
isolated Ring 3 processes.

```mermaid
flowchart TD
    APP["Ring 3 Applications (sh, utilities, sshd)"]
    SRV["Ring 3 Servers (sysproc, vfsserv, ttyserv, netserv, blkdrv)"]
    KRN["Ring 0 Microkernel (SMP, IPC, VMM, signals, clocks, futexes)"]
    HW["Hardware (CPU, MMU, APIC/GIC, timers, devices)"]

    APP -->|"Synchronous IPC (SendMsg)"| SRV
    APP -->|"System calls"| KRN
    SRV -->|"System calls and CAP_SYS_INTR"| KRN
    KRN -->|"Privileged control"| HW
```

## Ring 0 Responsibilities

Ring 0 (`kernel/`) provides only mechanisms that require CPU privilege:

- 256-level preemptive SMP thread scheduling and inter-processor interrupts.
- Synchronous message passing, scatter-gather IPC copies, and 8-byte pulses.
- Physical and virtual memory management (`W^X`, copy-on-write, shared memory).
- Signal delivery, futexes, POSIX clocks, and interval timers.
- Controlled hardware access (`CAP_SYS_INTR`, IRQ pulses, MMIO, DMA, and PCI).
- Lightweight file-descriptor slot dispatch and system-call entry.

## Ring 3 Responsibilities

All policy, state, and hardware drivers run in unprivileged Ring 3 processes:

- Name registry (`sysproc`, PID 1) and virtual filesystem (`vfsserv`).
- Terminal line discipline and PTYs (`ttyserv`), pipes (`pipeserv`), and Unix
  domain sockets (`sockserv`).
- Block storage (`blkdrv`), TCP/IP networking (`netserv`), real-time clock
  (`rtcdrv`), and USB device stack (`usbserv`).
- The C library (`libc.a` / `libc.so`), dynamic linker (`/boot/ld.so`), command
  shell (`sh`), and utilities.

## See Also

- [Synchronous IPC and Channels](ipc.md)
- [Ring 3 Driver Model](../drivers/driver-model.md)
- [Privilege Model and Capabilities](../security/privilege-model.md)
