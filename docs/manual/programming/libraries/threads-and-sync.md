# Threads, Signals, and Futexes

`microkernel` supports multi-threaded Ring 3 processes across SMP cores with
per-thread local storage (`FS.base` on `x86-64`, `TPIDR_EL0` on `arm64`).

## POSIX Threads (`<pthread.h>`)

- **Lifecycle:** `pthread_create()`, `pthread_join()`, `pthread_detach()`,
  `pthread_exit()`, `pthread_self()`, and `pthread_equal()`.
- **Synchronization:** `pthread_mutex_*`, `pthread_cond_*`, `pthread_rwlock_*`,
  `pthread_barrier_*`, `pthread_once()`, and `sem_t` (`<semaphore.h>`), all
  backed by `SYS_FUTEX` (`FUTEX_WAIT` / `FUTEX_WAKE`).
- **Thread-specific data and cancellation:** `pthread_key_create()`,
  `pthread_getspecific()`, `pthread_setspecific()`, `pthread_cancel()`,
  `pthread_setcancelstate()`, `pthread_setcanceltype()`, and
  `pthread_testcancel()`.

## Signals (`<signal.h>`)

- Register handlers with `sigaction()`, control masks with `sigprocmask()` and
  `pthread_sigmask()`, and wait synchronously with `sigwait()`,
  `sigtimedwait()`, and `sigsuspend()`.
- Send signals with `kill()`, `raise()`, `pthread_kill()`, and `sigqueue()`.
- Signal handlers run on the thread stack and restore state through
  `__sigreturn_trampoline` (`SYS_SIGRETURN`).

## Timers and Asynchronous I/O

- High-resolution clocks and timers use `clock_gettime()`, `clock_nanosleep()`,
  `timer_create()`, `timer_settime()`, and `alarm()`.
- `<aio.h>` (`aio_read`, `aio_write`, `aio_fsync`, `aio_error`, `aio_return`,
  `aio_suspend`, `aio_cancel`, `lio_listio`) operates over worker threads in
  Ring 3 `libc`.

## See Also

- [C Standard and POSIX.1-2024 Library (libc)](libc.md)
- [Process, Thread, and IPC System Calls](../syscalls/process-and-ipc.md)
