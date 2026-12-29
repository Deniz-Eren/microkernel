---
name: cmake
description: >-
  Configure, compile, do tests of, and clean the microkernel project with CMake
  in the build container. Use this skill when you compile the system, do the
  tests, add a user executable, or change the four-step build.
---

# CMake Build

The build operates in the container (refer to the [dev-environment
skill](../dev-environment/SKILL.md)). The toolchain is Clang for `x86-64`
(`cmake/clang-x86-64.cmake`, `cmake/arch/x86-64.cmake`,
`-DMICROKERNEL_ARCH=x86-64`) and `arm64` (`cmake/clang-arm64.cmake`,
`cmake/arch/arm64.cmake`, `-DMICROKERNEL_ARCH=arm64`). `CMakePresets.json`
defines presets for both platforms. The C standard is C17 with warnings as
errors. Each architecture builds into `build/<arch>/` with its own
`build/<arch>/sysroot/`.

## Commands

| Command | Task |
| --- | --- |
| `./scripts/env.sh configure` | Configure `build/<arch>/` (Ninja) |
| `./scripts/env.sh build` | Configure if needed and build |
| `./scripts/env.sh build-code` | Fast C and ISO/kernel build |
| `./scripts/env.sh formal [args]` | Build `formal/` into `build/formal/` |
| `./scripts/env.sh docs [args]` | Build Doxygen and `build/docs/` |
| `./scripts/env.sh test` | Start the QEMU test harness |
| `./scripts/env.sh ctest [args]` | Run CTest (`--formal`/`--docs`/`arch`) |
| `./scripts/env.sh test-fast '<re>'` | Fast QEMU test (`--fail-on-fail`) |
| `./scripts/env.sh check-fast` | All format, text, STE, and checks |
| `./scripts/env.sh libc-exports [re]` | List exported `libc.so` symbols |
| `./scripts/env.sh coverage` | Make `build/<arch>-cov/` coverage |
| `./scripts/env.sh clean` | Remove `build/` and legacy dirs |

Pass `--arch arm64` (or `MICROKERNEL_ARCH=arm64`) before a command to target
`build/arm64/`.

For each step of work, start `scripts/build-agent.sh`. This script compiles,
does tests, and does static analysis across `x86-64` and `arm64`, and it writes
only the summary and errors.

## The four steps

Each step gives its output to the next step:

1. **Headers.** CMake installs public UAPI headers from `include/` and C17 /
   POSIX.1-2024 headers from `libc/include/` into
   `build/<arch>/sysroot/usr/include` (Clang freestanding headers are passed via
   `-isystem` at compile time, never copied into the sysroot).
2. **C library.** Clang compiles `libc` into versioned
   `build/<arch>/sysroot/usr/lib/libc.a.<ver>` and `build/<arch>/libc.so.<ver>`
   (with minor, major, and raw symlinks), compiles `crt0.S` into
   `build/<arch>/sysroot/usr/lib/crt0.o`, and compiles `/boot/ld.so`.
3. **User executables.** Ring 3 utilities and dynamic tests link dynamically to
   `libc.so` through `microkernel_add_user_dynamic_executable` and `/boot/ld.so`
   (early Ring 3 servers link statically with
   `microkernel_add_user_executable`). `scripts/mk_boot_tar.py` puts the
   binaries and libraries into `build/<arch>/boot.tar` (ustar).
4. **Kernel and ISO.** `kernel/CMakeLists.txt` compiles shared `kernel_objs` and
   links production `build/<arch>/kernel.elf` with
   `kernel/arch/<arch>/linker.ld`. `tests/kernel/CMakeLists.txt` links
   `build/<arch>/kernel-test.elf` from the same `kernel_objs` plus
   `tests/kernel/arch/<arch>/*.c`. On `x86-64`, `cmake/BootImages.cmake` builds
   `build/x86-64/microkernel.iso` (production) and
   `build/x86-64/microkernel-test.iso` (verification).

## Modular CMake layout

Root `CMakeLists.txt` delegates each subsystem to its own `CMakeLists.txt` or
`cmake/` module:

- `cmake/UserTargets.cmake`, `cmake/KernelTargets.cmake`, `cmake/Ports.cmake`,
  and `cmake/BootImages.cmake` hold shared helpers, ports, and image packaging.
- `libc/CMakeLists.txt` and `libc/ldso/CMakeLists.txt` build sysroot headers,
  `libc.a`, `crt0.o`, `libc.so`, and `/boot/ld.so`.
- `servers/CMakeLists.txt` and `bin/CMakeLists.txt` build Ring 3 servers and
  utilities.
- `kernel/CMakeLists.txt` builds `kernel_objs` and production `kernel.elf`.
- `tests/CMakeLists.txt` delegates to `tests/kernel/`, `tests/boot/`,
  `tests/posix/`, `tests/arch/`, `tests/coverage/`, `tests/hil/`, and each Ring
  3 suite under `tests/<suite>/`.
- `docs/CMakeLists.txt` builds Sphinx HTML, the standalone manual, Doxygen
  source HTML, `needs.json`, and the Doxygen link map.

## Test harness

`tests/test_runner.py` boots `build/x86-64/microkernel-test.iso` (or
`build/arm64/kernel-test.elf` with `--arch arm64`) headless in QEMU. It reads
serial output and checks regex patterns from `scripts/qemu-expects.txt` or
`--expect`. The manifest supports `@x86-64` and `@arm64` line tags. Exit code 0
shows that all patterns matched before the timeout:

```bash
./scripts/env.sh test --timeout 120 \
    --expect '\[OK\] PMM/VMM/APIC initialized' \
    --expect 'name resolved /dev/echo' \
    --expect 'signal handler entered'
```

- Give each milestone pattern with one `--expect` option.
- A kernel panic or a missing pattern gives exit code 1.
- A milestone is completed only when its test gives exit code 0 (refer to
  [docs/records/CONVENTIONS.md](../../records/CONVENTIONS.md), `CNV_0006`).
- For harness information and error diagnosis, refer to
  [docs/60-verification/qemu-harness.md](../../60-verification/qemu-harness.md)
  and the [qemu-debug skill](../qemu-debug/SKILL.md).

## Add a user executable

1. Make `tests/<name>/main.c` and `tests/<name>/CMakeLists.txt` based on
   `tests/sigtest/`.
2. In `tests/CMakeLists.txt`, add `add_subdirectory(<name>)`. The
   `microkernel_add_user_executable` function adds the executable to `boot.tar`
   automatically.
3. Add the copyright header to each new file (refer to
   [docs/records/CONVENTIONS.md](../../records/CONVENTIONS.md), `CNV_0003`).
4. Always pass joined `-z<opt>` linker flags (such as `-zmax-page-size=4096` and
   `-znoseparate-code`) in `target_link_options()` because CMake deduplicates
   repeated `-z` tokens.
5. Start the build agent.

## Static analysis

The configure step exports `build/<arch>/compile_commands.json`, which the
linter uses:

```bash
./scripts/env.sh bash -c "run-clang-tidy -p build/x86-64 -quiet <files...>"
```

Refer to the [clang-tidy skill](../clang-tidy/SKILL.md) for the checks and
suppression rules.

## Formal vectors, documents, and traceability

On `arm64`, `tests/kernel/CMakeLists.txt` includes generated headers from
`build/formal/vectors/`. Run `./scripts/env.sh formal` before a clean `arm64`
`kernel-test.elf` build so those vector headers exist.

Architecture-independent Sphinx traceability documents build one time into
`build/docs/html` through `docs/CMakeLists.txt` with CTest checks (unit tests,
HTML build, `needs.json` output, and model check). `DOCS_AUTO_INSTALL` defaults
to `ON` so clean container builds create `build/docs/venv` automatically when
Sphinx is absent.

The docs build also runs Doxygen into `build/docs/doxygen/html/`. It writes
`build/docs/doxygen/doxygen.tag` and converts it to
`build/docs/doxygen-links.json` with
`tools/traceability/doxygen_tagfile_to_links.py`.
`config/sphinx/source_links.py` links `need-code-trace` source references to the
Doxygen pages, and `config/sphinx/needs_links.py` writes
`build/docs/needs/needs-links.json`. The `docs` target depends on
`docs-doxygen-links` and `docs-needs`, so `./scripts/env.sh docs` also writes
`build/docs/needs/needs.json`.

CTest `docs.doxygen` builds Doxygen as fixture `docs_doxygen`. CTest
`docs.doxygen.links` converts the tagfile and sets fixture `docs_doxygen_links`.
CTest `docs.html`, `docs.needs`, and `docs.audit` require that fixture.

After the `air` skill generates `build/air/`, use its native external link
options for Sphinx-Needs and Doxygen links. Build the docs first with
`./scripts/env.sh docs` so `build/docs/needs/needs.json` and
`build/docs/doxygen/doxygen.tag` exist. Pass `--needs-json
build/docs/needs/needs.json`, `--sphinx-html-base ../docs/html`,
`--doxygen-tagfile build/docs/doxygen/doxygen.tag`, and `--doxygen-html-base
../docs/doxygen` to the `air` generator.

```bash
./scripts/env.sh formal
./scripts/env.sh ctest --formal
./scripts/env.sh docs
./scripts/env.sh ctest --test-dir build/docs --output-on-failure
```

`formal/CMakeLists.txt` stages a symlinked Lake workspace inside
`build/formal/lake-ws/` and emits `build/formal/needs.json` for Sphinx-Needs
external ingestion. The rules and model layout are in
[docs/00-overview/authoring.md](../../00-overview/authoring.md).
