# Building and Testing New Programs

User programs compile as freestanding C17 ELF binaries against the target
sysroot (`build/<arch>/sysroot/`).

## Build a Ring 3 Utility with CMake

1. Add your C source file under `bin/utils/` (or a subdirectory of `bin/`).
2. Register the target in `bin/CMakeLists.txt` with
   `microkernel_add_user_dynamic_executable`:

```cmake
microkernel_add_user_dynamic_executable(hello utils/hello.c)
```

3. Rebuild the user-space binaries and `boot.tar`:

```bash
./scripts/env.sh build-code
```

The build links the executable dynamically against `libc.so` with `/boot/ld.so`
as its ELF interpreter and packs it into `boot.tar`.

## Compile a Program Directly with the Sysroot

You can also invoke Clang inside the container against the installed `x86-64`
sysroot:

```bash
./scripts/env.sh clang -target x86_64-unknown-none-elf -ffreestanding \
  -nostdlib -fPIE -pie --sysroot=build/x86-64/sysroot \
  -Wl,--dynamic-linker=/boot/ld.so \
  build/x86-64/sysroot/usr/lib/crt0.o hello.c \
  -Lbuild/x86-64/sysroot/usr/lib -lc -o build/x86-64/hello
```

## Verify in Headless QEMU

Run the full automated QEMU serial test suite:

```bash
./scripts/env.sh test
```

For fast debugging of a specific test line, pass a unique `[OK]` string to
`test-fast`:

```bash
./scripts/env.sh test-fast 'hello test passed'
```

For `arm64` QEMU `-M raspi4b` tests, run:

```bash
./scripts/env.sh --arch arm64 test
```

## See Also

- [Out-of-Tree SDK Development](sdk-development.md)
- [Programming Guide](../programming/index.md)
- [Dynamic Linking and Shared Libraries](../architecture/dynamic-linking.md)
- [ldd](../utilities/ldd.md)
