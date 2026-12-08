# Boot Archive and Persistent Storage

`microkernel` separates immutable boot executables from writable runtime and
persistent filesystems.

## Boot Archive (`boot.tar`)

The bootloader passes `build/<arch>/boot.tar` into memory as an uncompressed
POSIX `ustar` archive.

- **Flat executables:** Leaf entries (such as `ld.so`, `libc.so`, `sh`, and
  system servers) mount read-only under `/boot` (with `/bin` symlinked to
  `/boot`).
- **Hierarchical data:** Subdirectory entries (such as `usr/share/zoneinfo/`)
  mount from `/` inside `vfsserv`.

## Runtime `tmpfs` and Persistent `ext2`

- `/tmp` is an in-memory `tmpfs` directory cleared on reboot.
- `/mnt` mounts an `ext2` block filesystem backed by the Ring 3 `blkdrv` server
  (`/dev/blk`). On `x86-64` QEMU, `blkdrv` uses the `virtio-blk` PCI controller.
  On `arm64` QEMU (`-M raspi4b` with `-drive if=sd`), `blkdrv` probes the
  BCM2711 EMMC2/SDHCI windows and serves the SD card.

Check mounted filesystem space from the shell with `df`:

```sh
df -k
```

## See Also

- [First Boot and Shell Usage](../getting-started/first-boot.md)
- [Standard Devices](../drivers/devices.md)
- [df](../utilities/df.md)
