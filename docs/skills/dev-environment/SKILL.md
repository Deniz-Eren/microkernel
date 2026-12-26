---
name: dev-environment
description: >-
  Initialize, enter, and use the isolated development environment of
  microkernel. Use this skill before you compile, do tests, lint, or format
  code, when you add dependencies, or when environment problems occur.
---

# Development Environment

**Type:** Container (Podman, one image `microkernel-dev`, which `scripts/env.sh`
controls)

The image contains Clang, LLD, LLVM `compiler-rt` `aarch64` bare-metal builtins
(`libclang_rt.builtins-aarch64.a`), CMake, Ninja, and Lean 4 (`v4.36.0` with
`lake`). It also contains GRUB tools, xorriso, mtools, QEMU, Python 3, Doxygen,
and Graphviz. Podman mounts the project directory at `/workspace` in the
container.

## Initial Configuration

1. Install Podman on the host. All build tools operate only in the container.
   The host must have only Podman, git, and bash.
2. Start the configure command. On the first start, this script makes the
   container image and configures the build directory:

```bash
./scripts/env.sh configure
```

## Commands

| Command | Task |
| --- | --- |
| `./scripts/env.sh configure [args]` | Configure `build/<arch>/` |
| `./scripts/env.sh build [args]` | Configure if needed and build |
| `./scripts/env.sh build-code [args]` | Fast C/ISO build (skips Sphinx) |
| `./scripts/env.sh formal [args]` | Build `formal/` into `build/formal/` |
| `./scripts/env.sh docs [args]` | Build `formal/`, Doxygen, and `build/docs/` |
| `./scripts/env.sh lint [paths]` | Run `clang-tidy` on `build/<arch>/` |
| `./scripts/env.sh ctest [args]` | Run CTest (`--formal`/`--docs`/`arch`) |
| `./scripts/env.sh test [args]` | Start QEMU ([cmake](../cmake/SKILL.md)) |
| `./scripts/env.sh test-fast '<re>'` | Fast QEMU test (`--fail-on-fail`) |
| `./scripts/env.sh coverage` | LLVM coverage for `x86-64` or `--arch arm64` |
| `./scripts/env.sh next-ids` | Write next free traceability IDs |
| `./scripts/env.sh task TSK_NNNN` | Write one task and its plan if present |
| `./scripts/env.sh libc-exports [re]` | List exported `libc.so` symbols |
| `./scripts/env.sh check-text` | Start `check_text.py --root .` |
| `./scripts/env.sh check-ste` | Start `tools/check_ste.py --root .` |
| `./scripts/env.sh check-fast` | All format, text, STE, and unit checks |
| `./scripts/env.sh clean` | Remove `build/` and legacy directories |
| `./scripts/env.sh shell` | Interactive shell (no arguments) |
| `./scripts/enter-dev.sh` | Same as `env.sh shell` |
| `./scripts/env.sh <cmd...>` | Start a specified command in the container |

Give commands directly to `./scripts/env.sh <cmd...>` (for example
`./scripts/env.sh llvm-readelf -d build/x86-64/ld.so`). Do not give commands to
`./scripts/env.sh shell`, and do not give host `/tmp/...` paths to container
commands (Podman mounts only the repository root at `/workspace`). Remove
container-created directories under `build/` with `./scripts/env.sh rm -rf` or
`./scripts/env.sh clean`.

For build, test, and lint procedures, start `scripts/build-agent.sh` (refer to
the [cmake skill](../cmake/SKILL.md)).

## Documentation Build and Link Outputs

`./scripts/env.sh docs` builds `build/docs/html/`, `build/docs/doxygen/html/`,
`build/docs/doxygen/doxygen.tag`, `build/docs/doxygen-links.json`,
`build/docs/manual-html/`, `build/docs/needs/needs.json`, and
`build/docs/needs/needs-links.json`. The `docs` target depends on
`docs-doxygen-links` and `docs-needs`. CTest `docs.doxygen` builds Doxygen as
fixture `docs_doxygen`, and CTest `docs.doxygen.links` sets fixture
`docs_doxygen_links` for `docs.html`, `docs.needs`, and `docs.audit`.

After the `air` skill generates `build/air/`, use its native external link
options for Sphinx-Needs and Doxygen links. Build the docs first so
`build/docs/needs/needs.json` and `build/docs/doxygen/doxygen.tag` exist. Pass
`--needs-json build/docs/needs/needs.json`, `--sphinx-html-base ../docs/html`,
`--doxygen-tagfile build/docs/doxygen/doxygen.tag`, and `--doxygen-html-base
../docs/doxygen` to the `air` generator.

## Dependencies

`Containerfile` specifies the apt tool packages. To add a dependency:

1. Add the package to `Containerfile`.
2. Make the image again with `podman build -t microkernel-dev .`, or remove the
   image and start an `env.sh` command.
3. Add an entry to `docs/THIRD-PARTY-NOTICES.md`.

The `MICROKERNEL_DEV_IMAGE` parameter sets the image name (default
`microkernel-dev`). When `/dev/kvm` is accessible on the host, `scripts/env.sh`
passes `--device /dev/kvm` and `--group-add keep-groups` into the container. The
`x86-64` QEMU tests then use KVM with automatic TCG fallback. Set
`MICROKERNEL_NO_KVM=1` to force software TCG.

## Problem Resolution

- **`image not found` on first start:** `env.sh` makes the image automatically.
  Make sure that Podman operates without root problems (`podman info`).
- **Missing tool in container:** Add the package to `Containerfile` and make the
  image again (refer to Dependencies). Doxygen and Graphviz are in
  `Containerfile` for the docs build, so an older `microkernel-dev` image must
  be rebuilt with `podman build -t microkernel-dev .`.
- **Expired cache after a toolchain change:** Start `./scripts/env.sh clean`,
  then start `configure` and `build`.
- **Container cannot write to `/workspace`:** Examine the SELinux volume option
  `:Z` in `scripts/env.sh`.
