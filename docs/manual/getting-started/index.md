# Getting Started

This section shows how to prepare the build environment, boot `microkernel` in
QEMU, use the command shell, and test new Ring 3 programs.

- [Installation and Build Setup](installation.md): Container environment,
  toolchains, and target builds for `x86-64` and `arm64`.
- [First Boot and Shell Usage](first-boot.md): Interactive boot in QEMU, boot
  filesystem layout, and basic shell commands.
- [Building and Testing New Programs](testing-programs.md): Compiling dynamic
  Ring 3 binaries and verifying them in headless QEMU.
- [Out-of-Tree SDK Development](sdk-development.md): Installing
  `microkernel-dev-<arch>` `.deb` packages and building standalone Ring 3
  servers outside the repository.

```{toctree}
:maxdepth: 2

installation
first-boot
testing-programs
sdk-development
```
