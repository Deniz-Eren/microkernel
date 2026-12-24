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
# QEMU 9.0, with BCM2711 System Timer GIC routing, PCIe, and GENET added in
# QEMU 11.2). Build a minimal upstream QEMU aarch64-softmmu (TCG only) for the
# ARM64 boot tests; qemu-system-x86_64 stays the Debian package. Build libslirp
# from source first so the ARM64 QEMU supports SLIRP user networking with
# hostfwd for the arm64 network transport tests.
RUN set -eux; \
    curl -fsSL -o /tmp/py312.tar.gz \
        https://github.com/astral-sh/python-build-standalone/releases/download/20261201/cpython-3.12.16%2B20261201-x86_64-unknown-linux-gnu-install_only.tar.gz; \
    echo "ed82eead6b80ced86c75b6c7ecaa204e2dc4cb5b780eea0475f68414595afe55  /tmp/py312.tar.gz" | sha256sum -c -; \
    tar -C /tmp -xzf /tmp/py312.tar.gz; \
    curl -fsSL -o /tmp/qemu.tar.xz https://download.qemu.org/qemu-11.2.0-rc2.tar.xz; \
    echo "2f242d8d7da9732b5c807653b3793e25dfba8863211d9aa1c0775fc4e0831178  /tmp/qemu.tar.xz" | sha256sum -c -; \
    tar -C /tmp -xJf /tmp/qemu.tar.xz; \
    curl -fsSL -o /tmp/libslirp.tar.gz \
        https://gitlab.freedesktop.org/slirp/libslirp/-/archive/v4.9.0/libslirp-v4.9.0.tar.gz; \
    echo "e744a32767668fe80e3cb3bd75d10d501f981e98c26a1f318154a97e99cdac22  /tmp/libslirp.tar.gz" \
        | sha256sum -c -; \
    tar -C /tmp -xzf /tmp/libslirp.tar.gz; \
    cd /tmp/libslirp-v4.9.0; \
    meson setup build -Dprefix=/usr/local --buildtype=release \
        --default-library static; \
    ninja -C build; \
    ninja -C build install; \
    cd /tmp/qemu-11.2.0-rc2; \
    sed -i 's/static const struct {/const struct {/g' \
        hw/arm/fsl-imx8mm.c hw/arm/fsl-imx8mp.c; \
    PKG_CONFIG_PATH=/usr/local/lib64/pkgconfig ./configure \
        --python=/tmp/python/bin/python3 \
        --target-list=aarch64-softmmu --without-default-features \
        --enable-slirp --prefix=/usr/local; \
    make -j"$(nproc)"; \
    make install; \
    cd /; rm -rf /tmp/qemu-11.2.0-rc2 /tmp/qemu.tar.xz /tmp/python \
        /tmp/py312.tar.gz /tmp/libslirp-v4.9.0 /tmp/libslirp.tar.gz; \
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

# Install pinned Lean 4 toolchain (matching formal/lean-toolchain) for offline
# formal/ builds into build/formal/ (ADR_0063, WDR_0017).
RUN set -eux; \
    apt-get update && apt-get install -y --no-install-recommends zstd \
        && rm -rf /var/lib/apt/lists/*; \
    curl -fsSL -o /tmp/lean4.tar.zst \
        https://github.com/leanprover/lean4/releases/download/v4.36.0/lean-4.36.0-linux.tar.zst; \
    echo "2b7ab1ed8b92d2e6abfaf41344823b510064dbc9c0260cac73eb496ab2dea6eb  /tmp/lean4.tar.zst" \
        | sha256sum -c -; \
    mkdir -p /opt/lean; \
    tar --zstd --strip-components=1 -C /opt/lean -xf /tmp/lean4.tar.zst; \
    rm -f /tmp/lean4.tar.zst; \
    /opt/lean/bin/lean --version; \
    /opt/lean/bin/lake --version

# Append /opt/lean/bin after system paths so Lean's bundled clang/lld/llvm-ar
# never shadow the container's LLVM 14 toolchain.
ENV PATH="${PATH}:/opt/lean/bin"

# Doxygen and Graphviz build source documentation and Sphinx link targets.
RUN set -eux; \
    apt-get update && apt-get install -y --no-install-recommends \
        doxygen \
        graphviz \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /workspace
CMD ["/bin/bash"]
