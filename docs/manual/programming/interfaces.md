# System Interfaces and ABI Conventions

`microkernel` compiles user space in freestanding C17 and follows standard
64-bit platform ABIs on both supported architectures.

## Platform Calling and System Call ABIs

| Arch | ABI | Trap | Num | Arguments (`a0`..`a5`) | Ret |
| --- | --- | --- | --- | --- | --- |
| `x86-64` | SysV AMD64 | `syscall` | `RAX` | `RDI,RSI,RDX,R10,R8,R9` | `RAX` |
| `arm64` | `AAPCS64` | `svc #0` | `X8` | `X0,X1,X2,X3,X4,X5` | `X0` |

User programs normally call wrapper functions in `libc` or `<sys/*.h>` rather
than emitting raw system-call instructions.

## Process Startup and Standard File Descriptors

- The kernel pre-opens file descriptors `0` (`stdin`), `1` (`stdout`), and `2`
  (`stderr`) as `FD_KIND_CONSOLE` for every new process.
- `crt0.o` receives `argc`, `argv`, `envp`, and the ELF auxiliary vector
  (`__auxv`), initializes `libc`, and calls `main()`.
- Production programs must write normal output to file descriptors `1` and `2`
  so pipes, file redirection, and SSH PTYs work correctly. Do not call
  `SYS_DEBUG_LOG` from production servers or utilities.

## Main Stack Size

The default Ring 3 main stack is `64 KiB` (`MAIN_STACK_SIZE`). Allocate large
buffers on the heap (`malloc`, `calloc`) instead of placing multi-kilobyte
arrays on the stack.

## See Also

- [Building and Testing New Programs](../getting-started/testing-programs.md)
- [Libraries Reference](libraries/index.md)
- [System Calls Reference](syscalls/index.md)
