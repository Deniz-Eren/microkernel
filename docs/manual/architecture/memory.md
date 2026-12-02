# Virtual Memory, W^X, and Shared Memory

Each process runs in its own isolated 64-bit virtual address space.

## User Virtual Address Map

| Region | Address / Constant | Purpose |
| --- | --- | --- |
| Primary binary | `0x400000` (`ELF_DYN_BASE`) | PIE executable load bias |
| Dynamic linker | `0x18000000` (`ELF_INTERP_BASE`) | `/boot/ld.so` load bias |
| Anonymous maps | `0x20000000` (`USER_MMAP_BASE`) | `VMMap` and `mmap` base |
| Main stack | `0x700000000000` (`MAIN_STACK_TOP`) | `64 KiB` thread stack |
| Kernel half | `>= 0xFFFFFFFF80000000` | Ring 0 code and data |

## Write XOR Execute (W^X)

The kernel enforces strict `W^X` on all user and kernel pages. Any `VMMap()` or
`VMProtect()` call that requests both `VM_PROT_WRITE` and `VM_PROT_EXEC` fails
with `-EINVAL`. Dynamic linkers and loaders must write relocated pages with
read-write permissions, then switch executable segments to read-execute.

## Copy-on-Write and Shared Memory

- **Copy-on-write (`fork`):** `SYS_PROC_FORK` and `VMCloneCow()` share read-only
  physical frames between parent and child. A write fault on a shared page
  allocates a private physical frame on demand.
- **Shared memory (`SHM`):** `SYS_SHM_OP` and `SYS_SHM_MAP` back POSIX
  `shm_open()` and `MAP_SHARED` regions for zero-copy data sharing across
  processes.
- **Page locking:** `SYS_VM_MLOCK` backs `mlock()` and `mlockall()`.

## See Also

- [W^X Enforcement and Address-Space
  Isolation](../security/memory-protection.md)
- [Memory, Signal, Clock, and Hardware System
  Calls](../programming/syscalls/memory-and-io.md)
