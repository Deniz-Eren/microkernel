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

```{swr} Map arm64 identity page tables for the kernel-only build
:id: SWR_MEM_0007
:status: active
:derives: SYS_MEM_0001
:traces: ADR_0024

The `arm64` kernel must identity map its text, data, stack, and BSS with 2 MiB
normal write-back blocks. It must map the BCM2711 device window with Device
memory blocks and enable the MMU after the tables are complete
({need}`SYS_MEM_0001`).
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

[hdr-mman]:
  https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/sys_mman.h.html
[fn-mmap]:
  https://pubs.opengroup.org/onlinepubs/9799919799/functions/mmap.html
