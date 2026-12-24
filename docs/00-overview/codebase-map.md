# Codebase Map and Implementation Rules

This reference gives the core build paths, memory layout, startup flow, and
checklists for `microkernel`. Read this map before you examine the repository so
you know the core layout rules.

## Build Targets and Output Paths

- Root `CMakeLists.txt` reads `config/PROJECT_VERSION`, sets project options,
  and delegates every stage to modular CMake files:
  `cmake/{UserTargets,KernelTargets,Ports,BootImages}.cmake`,
  `libc/CMakeLists.txt` (`libc/ldso/CMakeLists.txt`), `servers/CMakeLists.txt`,
  `bin/CMakeLists.txt`, `kernel/CMakeLists.txt`, `sdk/CMakeLists.txt`, and
  `tests/CMakeLists.txt` (which delegates to `tests/kernel/`, `tests/boot/`,
  `tests/posix/`, `tests/sdk/`, `tests/arch/`, `tests/coverage/`, `tests/hil/`,
  and each `tests/<suite>/`).
- `bin/CMakeLists.txt` compiles the shell (`sh`) and Ring 3 utilities with
  `microkernel_add_user_dynamic_executable`.
- `cmake/Ports.cmake` includes `cmake/zlib.cmake`, `cmake/openssl.cmake`,
  `cmake/tzcode.cmake`, `cmake/tar.cmake`, and `cmake/openssh.cmake` for the
  Ring 3 sysroot.
- `formal/CMakeLists.txt` builds `tools/llvm-lean/` into
  `build/formal/llvm-lean` and includes mirrored leaf `CMakeLists.txt` files
  (`formal/Canonical/BCM2711/`, `formal/Design/Kernel/Arch/Arm64/`). It lifts
  LLVM IR into `build/formal/ir/` and `build/formal/lake-ws/Extracted/`,
  compiles `Common`, `Canonical`, `Extracted`, `Design`, and `ExportNeeds`, and
  emits `build/formal/needs.json` plus mirrored headers under
  `build/formal/vectors/` (`WDR_0017`, `ADR_0063`, `ADR_0064`, `ADR_0065`).
- Key build outputs stay in symmetric `build/<arch>/` trees (`build/x86-64/` and
  `build/arm64/`):
  - Kernel ELFs: production `build/x86-64/kernel.elf` and
    `build/arm64/kernel.elf`, plus Ring 0 verification kernels
    `build/x86-64/kernel-test.elf` and `build/arm64/kernel-test.elf` linked from
    the same unmodified `kernel_objs` (`ADR_0066`, test sources under
    `tests/kernel/arch/<arch>/`)
  - Boot archive and ISOs: `build/x86-64/boot.tar`,
    `build/x86-64/microkernel.iso` (production), and
    `build/x86-64/microkernel-test.iso` (Ring 0 verification)
  - Dynamic linker and C library: `build/x86-64/ld.so`,
    `build/x86-64/libc.so.<ver>` (with `.M.m`, `.M`, and `libc.so` symlinks),
    `build/x86-64/sysroot/usr/lib/libc.a.<ver>` (with `.M.m`, `.M`, and `libc.a`
    symlinks)
  - Shared port libraries: versioned `libz.so.1.3.1`, `libcrypto.so.3.0.15`,
    `libssl.so.3.0.15` (plus `.a` archives and minor/major/raw symlinks) under
    `build/<arch>/sysroot/usr/lib/`
  - Host Debian SDK packages (`./scripts/env.sh [--arch <arch>] package`):
    `build/<arch>/packages/microkernel-dev-<arch>_<ver>_all.deb` and
    `microkernel-ports-dev-<arch>_<ver>_all.deb` (`ADR_0067`)
  - Ring 3 test executables: `build/x86-64/tests/<name>/<name>` (for example
    `build/x86-64/tests/zlibtest/zlibtest`)
- Documentation outputs stay under `build/docs/`. `build/docs/html/` holds the
  Sphinx-Needs site, and `build/docs/doxygen/html/` holds Doxygen source pages.
  `build/docs/doxygen/doxygen.tag` is the Doxygen tagfile, and
  `build/docs/doxygen-links.json` maps source paths to Doxygen pages.
  `build/docs/needs/needs.json` and `build/docs/needs/needs-links.json` hold the
  Sphinx-Needs model and stable need links. `build/docs/manual-html/` holds the
  standalone manual, and `build/air/` holds the disposable AIR review app. The
  `air` skill generator writes native Sphinx-Needs and Doxygen links from these
  maps. Use `--needs-json`, `--sphinx-html-base`, `--doxygen-tagfile` or
  `--doxygen-links-json`, and `--doxygen-html-base` when you generate
  `build/air/`. Canonical AIR review records stay in `docs/70-validation/air/`.
  Start at [AIR Validation Records](../70-validation/air/index.md) for the AIR
  YAML workflow, schema validation, HTML generation, and handover.

## Arm64 Toolchain and ABI Notes

- Use `./scripts/env.sh --arch arm64 build-code`, `./scripts/env.sh --arch arm64
  test` (with `--verbose`, `--dump <sec>`, or `--expect <regex>`),
  `./scripts/env.sh --arch arm64 test-fast '<phrase>'`, and `./scripts/env.sh
  --arch arm64 ctest` for `arm64` work. Never start
  `tests/boot/test_arm64_boot.py` directly on the host because it needs
  container `llvm-objcopy` and `qemu-system-aarch64`. On `x86-64`,
  `./scripts/env.sh test --dump <sec>` also dumps raw serial output cleanly. The
  `build-code` command builds `kernel.elf` and also builds `boot_tar` once that
  target exists.
- Always pass joined `-z<opt>` flags (such as `-zmax-page-size=4096` and
  `-znoseparate-code`) in CMake `target_link_options()` because CMake
  deduplicates repeated `-z` tokens.
- Do not put `TSK_` or `RDM_` IDs in code or CMake comments. Sphinx rejects
  non-normative planning IDs in code.
- The container provides LLVM `compiler-rt` bare-metal builtins at `$(clang
  -print-resource-dir)/lib/baremetal/libclang_rt.builtins-aarch64.a` compiled
  with `-fPIC`. Link this archive for `arm64` `fp128` (`long double`) and
  128-bit integer builtins instead of writing soft-float routines.
- Read `docs/skills/arm64-bcm2711-hw/SKILL.md` before you edit `arm64` code, and
  start `python3 docs/skills/arm64-bcm2711-hw/scripts/validate_skill.py
  --audit-repo` before tests.
- When you compile `arm64` `libc`, examine `wint_t` visibility in
  `libc/include/wctype.h` and `libc/include/wchar.h` under freestanding
  `stddef.h`.

## Boot Archive, VFS, and Process Startup

`boot.tar` stores flat leaf names with no directory prefixes (for example
`ld.so`, `libc.so.0`, `sh`, `zlibtest`). The kernel and the Ring 3 VFS server
see those entries through two separate paths:

- **Kernel `execve` and boot spawn:** `find_bootfs_image()` in
  `kernel/core/proc.c` removes `/boot/` or `/bin/` prefixes and finds exact leaf
  names in `boot.tar`. `proc_spawn_init()` in `kernel/core/proc.c` starts all
  Ring 3 servers and test executables during automatic QEMU tests.
- **Ring 3 VFS tree:** `servers/vfsserv/main.c` mounts flat `boot.tar` entries
  in `/boot` and hierarchical entries (such as `usr/share/zoneinfo/...`) from
  `/`. It makes `/tmp`, `/dev`, `/mnt`, `/etc/ld.so.conf`, `/etc/nsswitch.conf`,
  `/usr/bin/` symlinks (for example `ldd`, `getent`, `zdump`, `tzselect`, and
  Group A ports), `/usr/sbin/{ldconfig,zic}`, and `/bin` as a symlink to
  `/boot`. Set `ro_data` (not `data`) on static read-only tmpfs files in
  `vfsserv`. `libc` `execve()` resolves symlinked binaries with `readlink()` on
  `-ENOENT`.

```mermaid
flowchart TD
    TAR["build/x86-64/boot.tar (flat leaf names + usr/share/zoneinfo tree)"]
    KEXEC["kernel/core/proc.c (find_bootfs_image strips /boot/ and /bin/)"]
    VFS["servers/vfsserv/main.c (/boot, /tmp, /dev, /mnt, /bin -> /boot)"]
    SCHED["kernel/core/sched.c (pre-opens fd 0, 1, 2 as FD_KIND_CONSOLE)"]
    LIBC["Ring 3 libc (write -> /dev/tty or /dev/pipe IPC)"]
    LDSO["Freestanding /boot/ld.so (no libc; uses ldso_fd_write IPC)"]

    TAR --> KEXEC
    TAR --> VFS
    KEXEC --> SCHED
    SCHED --> LIBC
    SCHED --> LDSO
```

## File Descriptors, Syscalls, and Freestanding Debug Output

- `kernel/core/sched.c` initializes `fd 0`, `fd 1`, and `fd 2` to
  `FD_KIND_CONSOLE` for each new process.
- Regular Ring 3 programs write to `stdout` through `libc/src/fd.c` and
  `libc/src/tty.c`, which send IPC messages to `/dev/tty` or `/dev/pipe`.
- `/boot/ld.so` (`libc/ldso/ldso.c`) is freestanding and does not link `libc`.
  Production output (such as `ldd`) must use `ldso_fd_write(1/2, ...)` so pipes,
  file redirection, and SSH PTYs work. Use `SYS_DEBUG_LOG` only for temporary
  debug lines (remove before commit) or fatal pre-VFS errors.
  `arch.microkernel_boundary` rejects `SYS_DEBUG_LOG` in `bin/` and `servers/`.
- Syscall numbers (`SYS_*`) stay in `include/sys/microkernel.h`.
- Inline syscall wrappers (`__sys0` through `__sys5`) stay in
  `include/arch/<arch>/sys/arch/syscall.h`.
- FD table operations (`FD_OP_*`, `FD_KIND_*`) stay in `include/sys/fd.h`.

## User Virtual Memory and Fault Rules

- `ELF_DYN_BASE` (`0x400000`) is the load bias for `ET_DYN` primary executables
  (defined in `kernel/include/kernel/elf.h`).
- `ELF_INTERP_BASE` (`0x18000000`) is the load bias for `/boot/ld.so` when it
  loads as `PT_INTERP`. When `/boot/ld.so` starts directly as a primary binary
  (for example `/boot/ldd`), `AT_BASE` is `0` and `ld.so` calculates its own
  bias from `AT_PHDR`.
- `build/x86-64/libc.so` has undefined `GLOBAL` symbols `main` and
  `__sigreturn_trampoline` (given by `crt0.o` in the primary binary). Trace
  modes without a loaded primary binary must skip relocation (`g_trace_only`).
- `USER_MMAP_BASE` (`0x20000000`) is the start address for `VMMap` anonymous
  allocations (defined in `kernel/core/vmm.c`).
- `MAIN_STACK_TOP` (`0x700000000000`) and `MAIN_STACK_SIZE` (`64 KiB`,
  `0x6fffffff0000..0x700000000000`) define the Ring 3 main stack in
  `kernel/core/proc.c`. A page fault with `cr2` just below `0x6fffffff0000` is a
  main stack overflow. For third-party ports, use upstream heap-allocation flags
  (such as `-DALL_STATE` in `tzcode`) as an alternative to Ring 0 stack changes.
- `vmm_handle_page_fault()` in `kernel/core/vmm.c` handles only copy-on-write
  writes on present pages (`(err & 0x7) == 0x7`). Other Ring 3 page faults write
  `!!! kernel exception` and stop the virtual machine.
- Use `llvm-addr2line` in the container to map a fault `rip` to source code as
  an alternative to manual disassembly offsets:
  - Ring 0 (`rip >= 0xFFFFFFFF80000000`): `./scripts/env.sh llvm-addr2line -e
    build/x86-64/kernel.elf -f -i 0x<rip>`
  - Ring 3 `ET_DYN`: subtract `0x400000` (or `0x18000000` for `PT_INTERP`) and
    start `./scripts/env.sh llvm-addr2line -e build/x86-64/<elf> -f -i
    0x<offset>`.

## Checklist: Add a Ring 3 Utility or QEMU Test

When you add a native Ring 3 utility in `bin/` or a new QEMU test in `tests/`:

1. Add the source file with the MIT Doxygen header (`CNV_0003`) and a `need::`
   marker (`COMP_` for utilities, `VER_` for tests).
2. Add a new utility in `bin/CMakeLists.txt` with
   `microkernel_add_user_dynamic_executable`. Do not edit
   `tests/posix/issue8-manifest.tsv`. If the utility is not in the POSIX.1-2024
   base set, add it to `NON_POSIX_EXTENSION_UTILITIES` in
   `tests/posix/test_symbol_diff.py`.
3. Put each new utility test in `tests/utilstest/test_<util>.c` with
   `tests/utilstest/test_utils.h`. Put each new shell built-in test in
   `tests/shtest/test_<builtin>.c` with `tests/shtest/test_sh.h` and link it in
   its `CMakeLists.txt`. Only add a new test directory in `tests/CMakeLists.txt`
   and `proc_spawn_init()` in `kernel/core/proc.c` for a distinct boot binary.
   Capture child `stdout` through pipes, files, or PTYs inside the Ring 3 test.
   Add each `[OK]` verdict regex to `scripts/qemu-expects.txt`, mirror it in
   `tests/boot/test_arm64_boot.py`, and add its `VER_` ID to
   `tests/test_runner.py`. Use `./scripts/env.sh test-fast` for non-interactive
   QEMU debugging (`./scripts/env.sh run` needs an interactive TTY).
4. For third-party CMake ports, compile through `FetchContent` and `build-code`
   as an alternative to manual shell compiles. Run upstream script substitutions
   (such as `tzselect.ksh`) during the build.
5. Start `./scripts/env.sh next-ids` to get the next `SWR_`, `COMP_`, and `VER_`
   IDs before you edit `docs/20-system/`, `docs/50-components/`, and
   `docs/60-verification/`.
6. Start `./scripts/formatter-agent.sh --fix`, then `./scripts/env.sh
   check-fast` until clean, then `./scripts/build-agent.sh` before you commit.

## Checklist: Add a Group A CMake Port

When you add an out-of-tree Ring 3 port in `cmake/<pkg>.cmake` (`WDR_0012`):

1. Use `cmake/tzcode.cmake` (simple) or `cmake/openssh.cmake` (custom
   `config.h`) as the model. Pin the release archive with `SHA256` through
   `FetchContent`, and do not keep upstream source in git.
2. Examine upstream sources in `build/x86-64/_deps/<pkg>-src` after configure.
   Do not extract scratch tarballs into `build/` as container root (or use
   `--no-same-owner` and remove them with `./scripts/env.sh rm -rf`).
3. Start `./scripts/env.sh libc-exports` to list exported `libc.so` symbols
   before you write `cmake/<pkg>_config.h`. Make sure that every undefined
   dynamic symbol resolves in `libc.so` and `DT_NEEDED` libraries.
4. Add `include("${CMAKE_SOURCE_DIR}/cmake/<pkg>.cmake")` in `cmake/Ports.cmake`
   and `add_subdirectory(<pkg>test)` in `tests/CMakeLists.txt`. Put CTest
   `libc.<pkg>` (`tests/boot/test_<pkg>.py`) in `tests/<pkg>test/CMakeLists.txt`
   inside `MICROKERNEL_BUILD_<PKG>` and `NOT MICROKERNEL_COVERAGE`. Add the
   `/usr/bin/<name>` symlink in `servers/vfsserv/main.c`, start the test in
   `kernel/core/proc.c`, and update `scripts/qemu-expects.txt`,
   `tests/boot/test_arm64_boot.py`, and `tests/test_runner.py`.
5. Keep the same upstream URL in `cmake/<pkg>.cmake` and
   `docs/THIRD-PARTY-NOTICES.md` (use a canonical URL up to 78 characters for
   the 80-column text check). Write a short Section 2 summary (`Function`,
   `Source`, and `License`) with no `License Notice` block.
6. Start `./scripts/formatter-agent.sh --fix`, then `./scripts/env.sh
   check-fast` until clean, then `./scripts/build-agent.sh` before you commit.
