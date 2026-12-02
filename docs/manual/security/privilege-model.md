# Ring 0/3 Boundary and Capabilities

`microkernel` reduces the Ring 0 trusted computing base by running filesystems,
network stacks, and device drivers in separate unprivileged Ring 3 processes.

## Fault Containment

A memory error or crash in `vfsserv`, `netserv`, `ttyserv`, or a hardware driver
stays inside its own address space. It cannot corrupt kernel memory or unrelated
user processes.

## Hardware Capability (`CAP_SYS_INTR`)

Ordinary user programs cannot access hardware registers, I/O ports, PCI
configuration space, or interrupt lines. The kernel requires `CAP_SYS_INTR` (`1u
<< 0`) before allowing these system calls:

- `SYS_INTR_ATTACH_EVENT` and `SYS_INTR_UNMASK`
- `SYS_IOPL_SET` (`x86-64` port I/O)
- `SYS_VM_MAP_MMIO`, `SYS_DMA_ALLOC`, and `SYS_PCI_CFG`

Calls without `CAP_SYS_INTR` fail with `-EPERM`.

## Process Credentials and Resource Limits

Processes carry real and effective `uid`/`gid` values, supplementary groups (up
to `PROC_NGROUPS_MAX = 8`), `nice` priorities (`-20` to `19`), and per-process
resource limits managed through `SYS_PROC_CRED` and `SYS_PROC_RLIMIT`.

## See Also

- [W^X Enforcement and Address-Space Isolation](memory-protection.md)
- [Ring 3 Driver Model](../drivers/driver-model.md)
