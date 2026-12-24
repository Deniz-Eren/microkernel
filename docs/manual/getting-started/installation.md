# Installation and Build Setup

`microkernel` compiles inside an isolated Podman container (`microkernel-dev`)
so the host toolchain never affects target binaries.

## Prerequisites

- Linux host with `podman` (or a compatible OCI container runtime) and `git`.
- At least 4 GiB of free disk space for the container image and build trees.

## Initialize the Container Environment

1. Clone the repository and enter the workspace root.
2. Build the container image:

```bash
./scripts/env.sh init
```

3. Compile the `x86-64` operating system image (`kernel.elf`, `boot.tar`, and
   `microkernel.iso`):

```bash
./scripts/env.sh build-code
```

4. Compile the `arm64` target (`build/arm64/kernel.elf` and `boot.tar`):

```bash
./scripts/env.sh --arch arm64 build-code
```

## Build Output Layout

| Path | Description |
| --- | --- |
| `build/x86-64/microkernel.iso` | Bootable Multiboot2 GRUB ISO (`x86-64`) |
| `build/x86-64/boot.tar` | Uncompressed `ustar` archive of Ring 3 files |
| `build/x86-64/sysroot/` | Target headers and libraries (`usr/`) |
| `build/arm64/kernel.elf` | `arm64` EL1 kernel for QEMU `-M raspi4b` |
| `build/docs/html/` | Sphinx-Needs traceability HTML (`docs`) |
| `build/docs/doxygen/html/` | Doxygen source HTML (`docs-doxygen`) |
| `build/docs/doxygen-links.json` | Doxygen source link map |
| `build/docs/manual-html/` | Standalone HTML manual (`docs-manual`) |
| `build/air/` | Disposable AIR review HTML app (`air` skill) |

## See Also

- [First Boot and Shell Usage](first-boot.md)
- [Building and Testing New Programs](testing-programs.md)
