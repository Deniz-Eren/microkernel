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
RUN set -eux; \
    for t in ar nm objcopy objdump ranlib readelf size strings strip clang-format clang-tidy; do \
        if ! command -v "llvm-$t" >/dev/null 2>&1; then \
            for v in 14 15 16 17 18 19 20; do \
                if [ -e "/usr/bin/llvm-$t-$v" ]; then ln -sf "/usr/bin/llvm-$t-$v" "/usr/bin/llvm-$t"; break; fi; \
            done; \
        fi; \
    done

# Build LLVM compiler-rt 14.0.6 bare-metal builtins for aarch64-unknown-none-elf
# with -fPIC so arm64 libc (fp128 long double, 128-bit int, outline atomics) and
# shared libc.so link cleanly without hand-written soft-float routines.
RUN set -eux; \
    curl -fsSL -o /tmp/compiler-rt.tar.xz \
        https://github.com/llvm/llvm-project/releases/download/llvmorg-14.0.6/compiler-rt-14.0.6.src.tar.xz; \
    echo "88df303840ca8fbff944e15e61c141226fe79f5d2b8e89fb024264d77841a02e  /tmp/compiler-rt.tar.xz" \
        | sha256sum -c -; \
    tar -C /tmp -xJf /tmp/compiler-rt.tar.xz; \
    cmake -S /tmp/compiler-rt-14.0.6.src/lib/builtins -B /tmp/crt-build -G Ninja \
        -DCMAKE_SYSTEM_NAME=Generic \
        -DCMAKE_SYSTEM_PROCESSOR=aarch64 \
        -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
        -DCMAKE_C_COMPILER=clang \
        -DCMAKE_ASM_COMPILER=clang \
        -DCMAKE_AR=/usr/bin/llvm-ar \
        -DCMAKE_RANLIB=/usr/bin/llvm-ranlib \
        -DCMAKE_C_COMPILER_TARGET=aarch64-unknown-none-elf \
        -DCMAKE_ASM_COMPILER_TARGET=aarch64-unknown-none-elf \
        -DCMAKE_C_FLAGS="-target aarch64-unknown-none-elf -fPIC -ffreestanding -O2" \
        -DCMAKE_ASM_FLAGS="-target aarch64-unknown-none-elf -fPIC" \
        -DCOMPILER_RT_BAREMETAL_BUILD=ON \
        -DCOMPILER_RT_DEFAULT_TARGET_ONLY=ON \
        -DCOMPILER_RT_OS_DIR=baremetal \
        -DLLVM_CONFIG_PATH=/usr/bin/llvm-config; \
    ninja -C /tmp/crt-build; \
    RES_DIR="$(clang -print-resource-dir)"; \
    mkdir -p "${RES_DIR}/lib/baremetal"; \
    cp /tmp/crt-build/lib/baremetal/libclang_rt.builtins-aarch64.a \
        "${RES_DIR}/lib/baremetal/"; \
    llvm-nm -g --defined-only \
        "${RES_DIR}/lib/baremetal/libclang_rt.builtins-aarch64.a" \
        | grep -q '__addtf3'; \
    rm -rf /tmp/compiler-rt-14.0.6.src /tmp/crt-build /tmp/compiler-rt.tar.xz

WORKDIR /workspace
CMD ["/bin/bash"]
