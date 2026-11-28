# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT

# Microkernel — deterministic Podman build & headless QEMU test environment
FROM debian:bookworm-slim

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        ca-certificates \
        clang \
        clang-format \
        clang-tidy \
        lld \
        llvm \
        llvm-dev \
        cmake \
        ninja-build \
        pkg-config \
        grub-common \
        grub-pc-bin \
        grub-efi-amd64-bin \
        xorriso \
        mtools \
        qemu-system-x86 \
        python3 \
        python3-venv \
        python3-pip \
        e2fsprogs \
        git \
        curl \
        make \
        perl \
        openssh-client \
        xz-utils \
        bzip2 \
        flex \
        bison \
        libglib2.0-dev \
        libpixman-1-dev \
        meson \
    && rm -rf /var/lib/apt/lists/*

# Debian bookworm ships QEMU 7.2, which has no `-M raspi4b` machine (added in
# QEMU 9.0). Build a minimal upstream QEMU aarch64-softmmu (TCG only) for the
# ARM64 boot tests; qemu-system-x86_64 stays the Debian package.
RUN set -eux; \
    curl -fsSL -o /tmp/qemu.tar.xz https://download.qemu.org/qemu-9.2.4.tar.xz; \
    echo "f3cc1c4eabfdb288218ac3e33763dbe9e276d8bc890b867a2335d58de2ddd39a  /tmp/qemu.tar.xz" | sha256sum -c -; \
    tar -C /tmp -xJf /tmp/qemu.tar.xz; \
    cd /tmp/qemu-9.2.4; \
    ./configure --target-list=aarch64-softmmu --without-default-features \
        --prefix=/usr/local; \
    make -j"$(nproc)"; \
    make install; \
    cd /; rm -rf /tmp/qemu-9.2.4 /tmp/qemu.tar.xz; \
    qemu-system-aarch64 --version | head -1 > /dev/null

# Ensure unversioned llvm and clang tool symlinks exist (Debian ships versioned names)

# Ensure unversioned llvm and clang tool symlinks exist (Debian ships versioned names)
RUN set -eux; \
    for t in ar nm objcopy objdump ranlib readelf size strings strip clang-format clang-tidy; do \
        if ! command -v "llvm-$t" >/dev/null 2>&1; then \
            for v in 14 15 16 17 18 19 20; do \
                if [ -e "/usr/bin/llvm-$t-$v" ]; then ln -sf "/usr/bin/llvm-$t-$v" "/usr/bin/llvm-$t"; break; fi; \
            done; \
        fi; \
    done

WORKDIR /workspace
CMD ["/bin/bash"]
