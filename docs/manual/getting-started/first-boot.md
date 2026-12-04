# First Boot and Shell Usage

After you build `microkernel`, boot the image in QEMU to reach the interactive
Ring 3 command shell (`sh`).

## Boot in QEMU

Start an interactive `x86-64` or `arm64` session on the serial console:

```bash
./scripts/env.sh run
./scripts/env.sh --arch arm64 run
```

The bootloader loads `kernel.elf` and `boot.tar`. The kernel starts `sysproc`
and the Ring 3 system servers, then launches `/boot/sh` on `/dev/tty`. Press
`Ctrl-A` followed by `X` to exit QEMU.

## Filesystem Layout at Boot

The Ring 3 VFS server (`vfsserv`) mounts these standard directories at boot:

| Directory | Contents |
| --- | --- |
| `/boot` | Flat binaries from `boot.tar` (`ld.so`, `libc.so`, `sh`, servers) |
| `/bin` | Symbolic link to `/boot` |
| `/usr/bin` | Utility symlinks (`ldd`, `getent`, `tar`, `zdump`, `tzselect`) |
| `/usr/sbin` | System tool symlinks (`ldconfig`, `zic`) |
| `/dev` | Virtual device endpoints served through IPC |
| `/tmp` | Writable in-memory temporary filesystem (`tmpfs`) |
| `/mnt` | Persistent `ext2` mount point when a block disk is attached |
| `/etc` | System files (`/etc/ld.so.conf`, `/etc/nsswitch.conf`) |

## Basic Shell Session

Run built-in and external commands from the `$ ` prompt:

```sh
uname -a
df -k
ls /boot
ldd /boot/sh
```

```{note}
`./scripts/env.sh run` requires an interactive terminal. For non-interactive
verification, use `./scripts/env.sh test` or `./scripts/env.sh test-fast`.
```

## See Also

- [Building and Testing New Programs](testing-programs.md)
- [Utilities Reference](../utilities/index.md)
- [sh](../utilities/sh.md)
