# Libraries Reference

This section documents the standard C library (`libc`), concurrency and signal
APIs, and shared libraries installed in the target sysroot.

- [C Standard and POSIX.1-2024 Library (libc)](libc.md): Public headers, file
  I/O, formatting, math, and runtime linking.
- [Threads, Signals, and Futexes](threads-and-sync.md): `pthreads`, TLS,
  cancellation, asynchronous I/O, and synchronization primitives.
- [Shared Libraries (zlib, OpenSSL, libarchive)](third-party.md): Dynamically
  linked third-party libraries available in the sysroot.

```{toctree}
:maxdepth: 2

libc
threads-and-sync
third-party
```
