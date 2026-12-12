# Out-of-Tree SDK Development (`microkernel-dev`)

Third-party developers can build Ring 3 servers, hardware drivers, shared
libraries, and applications on a Debian or Ubuntu workstation without cloning
the `microkernel` repository.

## Package Boundary: Host `.deb` vs. Target `tar`

- **Host-side development SDK (`.deb`):** `microkernel-dev-<arch>_<ver>_all.deb`
  and optional `microkernel-ports-dev-<arch>_<ver>_all.deb` install on the
  developer's Linux host. Both `x86-64` and `arm64` SDK packages are
  `Architecture: all` and co-install cleanly without file conflicts.
- **Target-side runtime packages (`tar`):** `microkernel` does not run `dpkg`.
  Runtime installers deployed onto a `microkernel` target (such as `sshd` and
  other Ring 3 services) must use `tar` archives (`.tar.gz` or `ustar`).

## Build and Install the Host SDK

Build the Debian SDK packages from the repository container:

```bash
./scripts/env.sh package
./scripts/env.sh --arch arm64 package
```

CPack writes versioned packages to `build/<arch>/packages/`:

- `microkernel-dev-<arch>_<version>_all.deb` — core headers, versioned `libc`,
  `crt0.o`, linker scripts, CMake toolchain and config, `microkernel-<arch>-cc`,
  `pkg-config` metadata, example Ring 3 IPC server, and this manual.
- `microkernel-ports-dev-<arch>_<version>_all.deb` — optional `zlib` and OpenSSL
  headers, versioned libraries, and `pkg-config` files.

Install the core SDK (and optional ports SDK) on a Debian or Ubuntu host:

```bash
sudo apt install ./microkernel-dev-x86-64_<version>_all.deb
sudo apt install ./microkernel-ports-dev-x86-64_<version>_all.deb
```

## Installed SDK Layout

| Path (under `/usr/`) | Contents |
| --- | --- |
| `lib/microkernel/<arch>/sysroot/usr/include/` | UAPI and `libc` headers |
| `lib/microkernel/<arch>/sysroot/usr/lib/` | `crt0.o`, versioned libs, `.ld` |
| `lib/microkernel/<arch>/cmake/Microkernel/` | CMake toolchain and config |
| `bin/microkernel-<arch>-cc` | Relocatable Clang + LLD wrapper |
| `share/pkgconfig/microkernel-<arch>*.pc` | `pkg-config` files |
| `share/doc/microkernel-dev-<arch>/manual/` | Installed user manual |
| `share/doc/microkernel-dev-<arch>/examples/` | Standalone IPC server example |

Every library installs with its full version filename and relative symbolic
links for minor, major, and raw names (for example `libc.so` -> `libc.so.0` ->
`libc.so.0.1` -> `libc.so.0.1.0`, and the same chain for `libc.a`, `libz`,
`libcrypto`, and `libssl`).

The sysroot contains no copied Clang compiler headers. Both the CMake config and
`microkernel-<arch>-cc` query your host `clang -print-resource-dir` at build
time so any installed Clang release works.

## Build an Out-of-Tree Ring 3 Server with CMake

Copy the packaged example server to a working directory and build it:

```bash
SDK=/usr/lib/microkernel/x86-64
cp -r /usr/share/doc/microkernel-dev-x86-64/examples/echo-server ./my-server
cmake -S my-server -B my-server/build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$SDK/cmake/Microkernel/MicrokernelToolchain.cmake"
cmake --build my-server/build
```

`find_package(Microkernel REQUIRED)` gives three CMake helpers:

- `microkernel_add_server(name [STATIC|DYNAMIC] SOURCES ...)` — defaults to
  `STATIC` for Ring 3 system servers and drivers.
- `microkernel_add_executable(name [STATIC|DYNAMIC] SOURCES ...)` — defaults to
  `DYNAMIC` (`ET_DYN` PIE with `PT_INTERP=/boot/ld.so`).
- `microkernel_add_shared_library(name [SONAME ...] [VERSION M.m.p] SOURCES
  ...)` — links a `-fPIC` shared library with optional versioned symlink chains.

## Build with `microkernel-<arch>-cc` or Make

Compile static servers, dynamic executables, or shared libraries directly:

```bash
microkernel-x86-64-cc -std=c17 -O2 -Wall -Wextra -o my_serv main.c
microkernel-x86-64-cc --dynamic -std=c17 -O2 -o my_app main.c -lz -lcrypto
```

## See Also

- [Building and Testing New Programs](testing-programs.md)
- [Programming Guide](../programming/index.md)
- [Device Drivers](../drivers/index.md)
