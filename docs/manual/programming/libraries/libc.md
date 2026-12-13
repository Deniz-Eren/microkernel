# C Standard and POSIX.1-2024 Library (libc)

`libc` provides both static (`libc.a`) and shared (`libc.so`) libraries in
`build/<arch>/sysroot/usr/lib/`, targeting C17 and POSIX.1-2024 (IEEE Std
1003.1-2024) interfaces.

## Major Header Groups

- **Core C17 and math:** `<ctype.h>`, `<errno.h>`, `<fenv.h>`, `<inttypes.h>`,
  `<limits.h>`, `<math.h>`, `<setjmp.h>`, `<stdint.h>`, `<stdio.h>`,
  `<stdlib.h>`, `<string.h>`, `<wchar.h>`, `<wctype.h>`.
- **Files, VFS, and IPC:** `<dirent.h>`, `<fcntl.h>`, `<fnmatch.h>`, `<glob.h>`,
  `<poll.h>`, `<sys/select.h>`, `<sys/stat.h>`, `<sys/statvfs.h>`, `<unistd.h>`.
- **Processes and terminals:** `<signal.h>`, `<spawn.h>`, `<sys/resource.h>`,
  `<sys/times.h>`, `<sys/wait.h>`, `<termios.h>`.
- **Networking and sockets:** `<arpa/inet.h>`, `<netdb.h>`, `<netinet/in.h>`,
  `<sys/socket.h>`, `<sys/un.h>`.
- **Dynamic loading and time:** `<dlfcn.h>`, `<locale.h>`, `<regex.h>`,
  `<time.h>`, `<sys/time.h>`.
- **Native microkernel APIs:** `<sys/ipc.h>`, `<sys/intr.h>`,
  `<sys/microkernel.h>`, `<sys/proc.h>`, `<sys/vm.h>`.

## Inspecting Exported Symbols

List all symbols exported by `libc.so` inside the container:

```bash
./scripts/env.sh libc-exports
./scripts/env.sh libc-exports '^pthread_'
```

## Terminal Line Discipline Constants

`<termios.h>` defines the output flags `OPOST`, `ONLCR`, `OCRNL`, `ONOCR`,
`ONLRET`, `TABDLY`, `TAB0`, and `TAB3`, and the `OXTABS` alias for `TAB3`. They
target the output mode constants from IEEE Std 1003.1-2024. With `OPOST` set and
`TABDLY` set to `TAB3`, the terminal server expands `\t` to spaces at 8-column
tab stops. In non-canonical mode, the terminal server applies the four `VMIN`
and `VTIME` timing cases from XBD Chapter 11. It also applies the `IXON`,
`IXANY`, and `IXOFF` flow control modes.

## File Durability

`fsync` targets the `fsync` interface from IEEE Std 1003.1-2024 and is a
cancellation point. On an ext2 file or directory under `/mnt`, `fsync` commits
the data blocks, the inode, and the filesystem metadata through `/dev/blk`.
`fsync` returns success for `tmpfs` and `bootfs` regular files and directories.
It rejects invalid or closed descriptors with `EBADF` and non-syncable
descriptors such as pipes, sockets, FIFOs, and terminals with `EINVAL`.

## Wide Character Column Widths

`<wchar.h>` declares `wcwidth` and `wcswidth`. They target the `wcwidth` and
`wcswidth` interfaces from IEEE Std 1003.1-2024. They follow the active
`LC_CTYPE` locale (`C` or `C.UTF-8`).

In the `C` locale, `wcwidth(wc)` returns `0` for `L'\0'` and `1` for ASCII
printable codes (`0x20` to `0x7E`). It returns `-1` for all other codes in the
`C` locale.

In `C.UTF-8`, `wcwidth(wc)` returns `0` for `L'\0'`, combining marks, and format
characters. It returns `1` for narrow printable characters such as ASCII and box
drawing. It returns `2` for East Asian wide and fullwidth characters. It returns
`-1` for non-printable codes.

`wcswidth(pwcs, n)` inspects at most `n` wide characters. It stops at the null
wide character code. It returns `-1` when an inspected character is not
printable in the active `LC_CTYPE` locale. Otherwise it returns the total column
count. Neither function changes `errno`.

```{note}
POSIX® is a registered trademark of the Institute of Electrical and Electronic
Engineers, Inc. `libc` targets interfaces from IEEE Std 1003.1-2024 and does not
set `errno` to `0` on successful calls.
```

## See Also

- [Threads, Signals, and Futexes](threads-and-sync.md)
- [Dynamic Linking and Shared Libraries](../../architecture/dynamic-linking.md)
