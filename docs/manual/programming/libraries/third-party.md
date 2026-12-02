# Shared Libraries (zlib, OpenSSL, libarchive)

In addition to `libc.so`, the `x86-64` build cross-compiles and installs shared
third-party libraries into `build/x86-64/sysroot/usr/lib/` and `boot.tar`.

## Installed Shared Libraries

| Library | SONAME | Purpose |
| --- | --- | --- |
| `zlib` | `libz.so.1` | Deflate and gzip compression |
| OpenSSL Crypto | `libcrypto.so.3` | Cryptographic primitives and key formats |
| OpenSSL TLS | `libssl.so.3` | TLS protocol support |

These libraries support native ports such as OpenSSH (`sshd`, `ssh-keygen`) and
`bsdtar` (`tar`), and are available to user programs compiled against the
sysroot.

## Linking Example

```bash
./scripts/env.sh clang -target x86_64-unknown-none-elf -ffreestanding \
  -nostdlib -fPIE -pie --sysroot=build/x86-64/sysroot \
  -Wl,--dynamic-linker=/boot/ld.so \
  build/x86-64/sysroot/usr/lib/crt0.o app.c \
  -Lbuild/x86-64/sysroot/usr/lib -lcrypto -lz -lc -o build/x86-64/app
```

Verify the resulting `DT_NEEDED` entries with `ldd` or `llvm-readelf -d`.

## See Also

- [Dynamic Linking and Shared Libraries](../../architecture/dynamic-linking.md)
- [ldd](../../utilities/ldd.md)
