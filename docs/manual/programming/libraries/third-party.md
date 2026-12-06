# Shared Libraries (zlib, OpenSSL, libarchive)

In addition to `libc.so`, the `x86-64` and `arm64` builds cross-compile and
install shared third-party libraries into `build/<arch>/sysroot/usr/lib/` and
`boot.tar`.

## Installed Shared Libraries

| Library | SONAME | Purpose |
| --- | --- | --- |
| `zlib` | `libz.so.1` | Deflate and gzip compression |
| OpenSSL Crypto | `libcrypto.so.3` | Cryptographic primitives and key formats |
| OpenSSL TLS | `libssl.so.3` | TLS protocol support |

These libraries support native ports such as OpenSSH (`sshd`, `ssh-keygen`) and
`bsdtar` (`tar`), and are available to user programs compiled against the
sysroot. The `tzcode` port programs (`zic`, `zdump`, and `tzselect`) and `tar`
install into `build/<arch>/sysroot/usr/` and `boot.tar` for both architectures.

## Linking Example

```bash
./scripts/env.sh --arch arm64 clang -target aarch64-unknown-none-elf \
  -ffreestanding -nostdlib -fPIE -pie --sysroot=build/arm64/sysroot \
  -Wl,--dynamic-linker=/boot/ld.so -Wl,-zmax-page-size=4096 \
  build/arm64/sysroot/usr/lib/crt0.o app.c \
  -Lbuild/arm64/sysroot/usr/lib -lcrypto -lz -lc -o build/arm64/app
```

Verify the resulting `DT_NEEDED` entries with `ldd` or `llvm-readelf -d`.

## See Also

- [Dynamic Linking and Shared Libraries](../../architecture/dynamic-linking.md)
- [ldd](../../utilities/ldd.md)
