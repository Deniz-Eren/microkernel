# Memory, Signal, Clock, and Hardware System Calls

All numbers below come from `<sys/microkernel.h>`.

## Virtual Memory and Shared Memory

| Num | Name | Purpose |
| --- | --- | --- |
| `15` | `SYS_VM_MAP` | Map user pages (`VMMap`, strict `W^X`) |
| `16` | `SYS_VM_UNMAP` | Unmap user virtual address range |
| `17` | `SYS_VM_CLONE_COW` | Clone pages copy-on-write into child |
| `29` | `SYS_VM_PROTECT` | Update permissions (rejects `W\|X`) |
| `49`, `50` | `SYS_SHM_OP`, `SHM_MAP` | Manage and map shared memory objects |
| `51` | `SYS_VM_MLOCK` | Lock or unlock virtual memory pages |

## Signals, Clocks, Timers, and File Descriptors

| Num | Name | Purpose |
| --- | --- | --- |
| `22`, `23` | `INJECT_SIG`, `SIGRETURN` | Signal delivery and frame restore |
| `26,27,47` | `SIGACTION`, `PROCMASK`, `PENDING` | Handlers and masks |
| `58,64-66` | `KILL`, `TIMEDWAIT`, `SUSPEND`, `QUEUE` | Signal delivery/wait |
| `30`–`33` | `CLOCK_*` | Clocks, resolution, and nanosleep |
| `34`–`38`, `56` | `TIMER_*`, `ALARM` | Per-process POSIX timers and alarms |
| `46` | `SYS_FD_OP` | Kernel FD ops and `ProcList` |
| `48`, `52` | `GETENTROPY`, `SYS_STATS` | Kernel CSPRNG and system stats |

## Privileged Hardware Access (`CAP_SYS_INTR`)

| Num | Name | Purpose |
| --- | --- | --- |
| `11`, `12` | `INTR_ATTACH_EVENT`, `UNMASK` | Bind IRQ pulse and unmask line |
| `25` | `SYS_IOPL_SET` | Grant `x86-64` Ring 3 port I/O |
| `59`–`61` | `VM_MAP_MMIO`, `DMA_ALLOC`, `PCI_CFG` | MMIO, DMA, PCI config |

```{note}
`SYS_DEBUG_LOG` (`0`) and `SYS_COV_WRITE` (`53`) are reserved for early
bootstrap diagnostics and LLVM coverage collection. Production servers and
utilities must not call `SYS_DEBUG_LOG`.
```

## See Also

- [Kernel Return Values and Error Codes](error-codes.md)
- [Ring 3 Driver Model](../../drivers/driver-model.md)
