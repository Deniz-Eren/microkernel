# Kernel Return Values and Error Codes

Raw Ring 0 system calls return a non-negative result on success or a negative
error code (`-errno`) on failure.

## Conversion in `libc`

Standard C and POSIX functions in `libc` check the raw system call return value.
When the value is negative, `libc` stores `-ret` in the thread-local `errno`
variable and returns `-1` (or `NULL` for pointer-returning functions). `libc`
never clears `errno` to `0` on success.

## Common Kernel Error Codes (`<sys/errno.h>`)

| Code | Meaning | Typical Cause |
| --- | --- | --- |
| `EPERM` | Not permitted | Missing `CAP_SYS_INTR` or privilege |
| `ENOENT` | No such entry | Unknown bootfs image, path, or SHM name |
| `ESRCH` | No such process | Target PID or channel owner missing |
| `EINTR` | Interrupted call | Signal interrupted blocking IPC or wait |
| `EBADF` | Bad handle | Invalid `fd`, `chanid`, `connid`, or `msgid` |
| `ENOMEM` | Out of memory | Physical allocator or heap exhausted |
| `EACCES` | Access denied | Protected memory or access check failed |
| `EFAULT` | Bad address | Pointer outside valid lower-half memory |
| `EINVAL` | Invalid argument | Unaligned pointer, `W^X` fault, or bad flag |
| `EAGAIN` | Try again | Non-blocking wait or full pulse queue |

## See Also

- [Process, Thread, and IPC System Calls](process-and-ipc.md)
- [Memory, Signal, Clock, and Hardware System Calls](memory-and-io.md)
