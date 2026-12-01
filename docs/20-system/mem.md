# System and Software Requirements — MEM

The `MEM` domain includes the physical memory allocator, virtual memory, the W^X
rule, safe user memory copy, and POSIX.1-2024 memory mapping.

```{sys} Isolate kernel and user memory with W^X protection
:id: SYS_MEM_0001
:status: active

The system must control physical memory and virtual memory in isolated address
spaces. It must obey the W^X rule and examine page permissions before each user
memory copy.
```

```{swr} Control physical frames and kernel heap
:id: SWR_MEM_0001
:status: active
:derives: SYS_MEM_0001

The memory subsystem must monitor usable RAM in a physical bitmap allocator. It
must allocate kernel heap memory for kernel data structures
({need}`SYS_MEM_0001`).
```

```{swr} Use 4-level page tables and W^X rule
:id: SWR_MEM_0002
:status: active
:derives: SYS_MEM_0001

The virtual memory manager must keep 4-level `x86-64` PML4 page tables for each
process. It must map each page as writable or executable, not the two together
({need}`SYS_MEM_0001`).
```

```{swr} Make a copy of user memory with SMAP-safe permission checks
:id: SWR_MEM_0003
:status: active
:derives: SYS_MEM_0001

The kernel must make a copy of data between kernel buffers and user address
spaces through the HHDM. It must examine page table entries and write
permissions with SMAP active ({need}`SYS_MEM_0001`).
```

```{swr} Give POSIX.1-2024 Base memory mapping interfaces
:id: SWR_MEM_0004
:status: active
:posix: XBD/sys/mman.h (BASE), XSH/mmap (BASE)
:derives: SYS_MEM_0001
:traces: BDR_0003, ADR_0003

`<sys/mman.h>` ([sys/mman.h][hdr-mman]) must give mandatory Issue 8 Base
functions `mmap` ([mmap][fn-mmap]), `mprotect`, `msync`, and `munmap`. These
functions must use `VMMap`, `VMUnmap`, and `VMCloneCow` and obey the W^X rule
({need}`SYS_MEM_0001`).
```

```{swr} Put optional POSIX memory locking and shared memory behind macros
:id: SWR_MEM_0005
:status: active
:posix: XBD/sys/mman.h (ML, MLR, SHM)
:derives: SYS_MEM_0001
:traces: BDR_0003, ADR_0003, ADR_0017

`<sys/mman.h>` ([sys/mman.h][hdr-mman]) must put `mlock`/`munlock` (`MLR`),
`mlockall`/`munlockall` (`ML`), and `shm_open`/`shm_unlink` (`SHM`) behind
`_POSIX_MEMLOCK_RANGE`, `_POSIX_MEMLOCK`, and `_POSIX_SHARED_MEMORY_OBJECTS` in
`<unistd.h>` ({need}`SYS_MEM_0001`).
```

```{swr} Give thread-safe malloc, free, and realloc heap on mmap
:id: SWR_MEM_0006
:status: active
:posix: XSH/malloc (BASE), XSH/free (BASE), XSH/realloc (BASE)
:derives: SYS_MEM_0001
:traces: BDR_0003, ADR_0003, ADR_0015

The user-space heap in `<stdlib.h>` must allocate pages through `mmap`, release
blocks through `free` and `munmap`, and lock access for concurrent threads
safely ({need}`SYS_MEM_0001`).
```

```{swr} Map the arm64 boot and kernel windows with VMSAv8-64 tables
:id: SWR_MEM_0007
:status: active
:derives: SYS_MEM_0001
:traces: ADR_0024

The `arm64` boot code must build 4 KiB `VMSAv8-64` level 0 to level 3 tables
before it enables the MMU. It must map the boot region as an identity transition
window for the MMU switch. It must map the kernel image at the higher-half base
in `TTBR1_EL1` and all RAM as the higher-half direct map. It must map the
BCM2711 device window as Device-nGnRnE blocks ({need}`SYS_MEM_0001`).
```

```{swr} Supply the arm64 frame allocator and kernel heap
:id: SWR_MEM_0008
:status: active
:derives: SYS_MEM_0001
:traces: ADR_0024

The `arm64` kernel must start the bitmap frame allocator with 4 KiB frames from
the boot memory HAL map. It must grow the kernel heap window through
`vmm_map_heap_page` ({need}`SYS_MEM_0001`).
```

```{swr} Enforce W^X and copy-on-write in the arm64 VMM HAL
:id: SWR_MEM_0009
:status: active
:derives: SYS_MEM_0001
:traces: ADR_0024, WDR_0011

The `arm64` VMM HAL must translate semantic protection flags into `VMSAv8-64`
descriptors with `PXN`, `UXN`, and `AP` bits. It must keep kernel pages writable
and non-executable or read-only and executable. It must give each user space a
`TTBR0_EL1` root with create, switch, and destroy operations. It must invalidate
translations with `TLBI`. It must resolve copy-on-write data aborts through
`ESR_EL1` and `FAR_EL1` ({need}`SYS_MEM_0001`).
```

[hdr-mman]:
  https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/sys_mman.h.html
[fn-mmap]:
  https://pubs.opengroup.org/onlinepubs/9799919799/functions/mmap.html
