# W^X Enforcement and Address-Space Isolation

`microkernel` enforces strict hardware page protections on both `x86-64` and
`arm64`.

## Write XOR Execute (`W^X`)

No page can be writable and executable at the same time:

- **Kernel pages:** Kernel `.text` maps read-only and executable. `.data`,
  `.bss`, stacks, and MMIO map non-executable (`NX` on `x86-64`, `PXN | UXN` on
  `arm64`).
- **User pages:** `SYS_VM_MAP` and `SYS_VM_PROTECT` reject `VM_PROT_WRITE |
  VM_PROT_EXEC` with `-EINVAL`. JIT compilers that require `RWX` memory cannot
  operate without switching page permissions cleanly between write and execute
  phases.

## User Pointer Validation

Every system call and IPC copy (`copy_from_user`, `copy_to_user`, `ReadMsgV`,
`WriteMsgV`) validates user pointers. Pointers must stay inside the lower-half
virtual address range without wrapping past `UINT64_MAX`. Out-of-bounds pointers
fail with `-EFAULT`.

## See Also

- [Virtual Memory, W^X, and Shared Memory](../architecture/memory.md)
- [Ring 0/3 Boundary and Capabilities](privilege-model.md)
