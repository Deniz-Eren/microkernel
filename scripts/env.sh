#!/usr/bin/env bash
##
# @file     env.sh
# @brief    Podman development container wrapper for build, test, and shell runs
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

# Microkernel Podman environment wrapper.
#
# Usage: ./scripts/env.sh [--arch x86-64|arm64]
#                         <configure|build|build-code|package|formal|docs|lint|
#                          ctest|test|test-fast|run|coverage|clean|next-ids|
#                          task|libc-exports|session-model|check-text|check-ste|
#                          check-fast|check-commit-msg|shell|cmd...>
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE="${MICROKERNEL_DEV_IMAGE:-microkernel-dev}"
ARCH="${MICROKERNEL_ARCH:-x86-64}"

if [ "${1:-}" = "--arch" ]; then
    if [ "$#" -lt 2 ]; then
        echo "[env.sh] error: --arch requires a platform (x86-64 or arm64)" >&2
        exit 2
    fi
    ARCH="$2"
    shift 2
fi

BUILD_DIR="build/${ARCH}"
COV_DIR="build/${ARCH}-cov"
KVM_ARGS=()
if [ "${MICROKERNEL_NO_KVM:-0}" != "1" ] &&
   [ -r /dev/kvm ] && [ -w /dev/kvm ]; then
    KVM_ARGS=(--device /dev/kvm --group-add keep-groups)
fi

ensure_image() {
    if ! podman image exists "$IMAGE"; then
        echo "[env.sh] building container image $IMAGE ..."
        podman build -t "$IMAGE" "$ROOT"
    fi
}

crun() {
    local timeout_sec="${MICROKERNEL_CONTAINER_TIMEOUT:-600}"
    local cname="mk-${ARCH}-$$-${RANDOM}"
    local rc=0
    trap 'podman kill "$cname" >/dev/null 2>&1 || true; exit 130' INT
    trap 'podman kill "$cname" >/dev/null 2>&1 || true; exit 143' TERM HUP
    podman run --rm --init --name "$cname" --timeout "$timeout_sec" \
        "${KVM_ARGS[@]}" \
        -v "$ROOT:/workspace:Z" -w /workspace "$IMAGE" "$@" <&0 &
    local pid=$!
    wait "$pid" || rc=$?
    trap - INT TERM HUP
    return "$rc"
}

crun_tty() {
    local extra=()
    while [ "$#" -gt 0 ] && [ "$1" = "--podman-arg" ]; do
        extra+=("$2")
        shift 2
    done
    if [ -t 0 ] && [ -t 1 ]; then
        podman run --rm --init -it "${KVM_ARGS[@]}" "${extra[@]}" \
            -v "$ROOT:/workspace:Z" -w /workspace "$IMAGE" "$@"
    else
        podman run --rm --init -i "${KVM_ARGS[@]}" "${extra[@]}" \
            -v "$ROOT:/workspace:Z" -w /workspace "$IMAGE" "$@"
    fi
}

configure_arch() {
    local arch="$1"
    shift
    local bdir="build/${arch}"
    ensure_image
    crun cmake -S . -B "$bdir" -G Ninja \
        -DMICROKERNEL_ARCH="$arch" \
        -DCMAKE_TOOLCHAIN_FILE="cmake/clang-${arch}.cmake" \
        -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
        -DDOCS_AUTO_INSTALL=ON "$@"
}

ensure_configured() {
    local arch="$1"
    if [ ! -f "$ROOT/build/${arch}/build.ninja" ]; then
        configure_arch "$arch"
    fi
}

ensure_formal_vectors() {
    if [ ! -f "$ROOT/build/formal/build.ninja" ]; then
        crun cmake -S formal -B build/formal -G Ninja
    fi
    crun cmake --build build/formal
}

case "${1:-shell}" in
    configure)
        shift
        configure_arch "$ARCH" "$@"
        ;;
    build)
        shift
        ensure_image
        if [ "$ARCH" = "arm64" ]; then
            ensure_formal_vectors
        fi
        ensure_configured "$ARCH"
        crun cmake --build "$BUILD_DIR" "$@"
        ;;
    build-code)
        shift
        ensure_image
        if [ "$ARCH" = "arm64" ]; then
            ensure_formal_vectors
        fi
        ensure_configured "$ARCH"
        if [ "$ARCH" = "x86-64" ]; then
            crun cmake --build "$BUILD_DIR" --target iso --target iso_test "$@"
        elif grep -q '^build boot_tar:' "$ROOT/$BUILD_DIR/build.ninja" \
            2>/dev/null; then
            crun cmake --build "$BUILD_DIR" --target kernel.elf \
                --target kernel-test.elf --target boot_tar "$@"
        else
            crun cmake --build "$BUILD_DIR" --target kernel.elf \
                --target kernel-test.elf "$@"
        fi
        ;;
    formal)
        shift
        ensure_image
        if [ ! -f "$ROOT/build/formal/build.ninja" ]; then
            crun cmake -S formal -B build/formal -G Ninja
        fi
        crun cmake --build build/formal "$@"
        ;;
    docs)
        shift
        ensure_image
        if [ ! -f "$ROOT/build/formal/build.ninja" ]; then
            crun cmake -S formal -B build/formal -G Ninja
        fi
        crun cmake --build build/formal
        if [ ! -f "$ROOT/build/docs/build.ninja" ]; then
            crun cmake -S docs -B build/docs -G Ninja -DDOCS_AUTO_INSTALL=ON
        fi
        crun rm -rf build/docs/doctrees build/docs/manual-doctrees
        crun cmake --build build/docs "$@"
        ;;
    lint)
        shift
        ensure_image
        if [ "$ARCH" = "arm64" ]; then
            ensure_formal_vectors
        fi
        ensure_configured "$ARCH"
        if [ "$#" -gt 0 ]; then
            crun run-clang-tidy -p "$BUILD_DIR" -quiet "$@"
        elif [ "$ARCH" = "arm64" ]; then
            crun bash -c 'run-clang-tidy -p build/arm64 -quiet \
                $(find kernel/arch/arm64 kernel/lib tests/kernel/arch/arm64 \
                tests/kernel/include \
                \( -name "*.c" -o -name "*.h" \))'
        else
            crun bash -c 'run-clang-tidy -p build/x86-64 -quiet \
                $(find include kernel libc servers bin tests \
                -path "*/arch/arm64" -prune -o \
                \( -name "*.c" -o -name "*.h" \) -print)'
        fi
        ;;
    package)
        shift
        ensure_image
        if [ "$ARCH" = "arm64" ]; then
            ensure_formal_vectors
        fi
        ensure_configured "$ARCH"
        crun cmake --build "$BUILD_DIR"
        crun cpack -G DEB --config "$BUILD_DIR/CPackConfig.cmake" \
            -B "$BUILD_DIR/packages" "$@"
        ls -lh "$ROOT/$BUILD_DIR/packages/"*.deb
        ;;
    ctest)
        shift
        ensure_image
        if [ -z "${MICROKERNEL_CONTAINER_TIMEOUT:-}" ] && {
            [ "$ARCH" = "arm64" ] || [[ "$*" == *"build/arm64"* ]]
        }; then
            MICROKERNEL_CONTAINER_TIMEOUT=3600
            export MICROKERNEL_CONTAINER_TIMEOUT
        fi
        if [ "${1:-}" = "--docs" ]; then
            shift
            crun ctest --test-dir build/docs --output-on-failure "$@"
        elif [ "${1:-}" = "--formal" ]; then
            shift
            crun ctest --test-dir build/formal --output-on-failure "$@"
        elif [ "${1:-}" = "--test-dir" ]; then
            crun ctest "$@"
        else
            crun ctest --test-dir "$BUILD_DIR" --output-on-failure "$@"
        fi
        ;;
    test)
        shift
        for _arg in "$@"; do
            case "$_arg" in
                /tmp/*|/var/*|/home/*)
                    echo "[env.sh] error: host path '$_arg' is not" \
                        "mounted in the container." >&2
                    echo "[env.sh] hint: use a relative path inside the" \
                        "repo (e.g. build/...), mounted at /workspace." >&2
                    exit 2
                    ;;
            esac
        done
        ensure_image
        if [ "$ARCH" = "arm64" ]; then
            if [ -z "${MICROKERNEL_CONTAINER_TIMEOUT:-}" ]; then
                MICROKERNEL_CONTAINER_TIMEOUT=3000
                export MICROKERNEL_CONTAINER_TIMEOUT
            fi
            crun python3 tests/boot/test_arm64_boot.py \
                --kernel "${BUILD_DIR}/kernel-test.elf" \
                --qemu qemu-system-aarch64 --timeout 2400 "$@"
        else
            crun python3 tests/test_runner.py --arch "$ARCH" "$@"
        fi
        ;;
    test-fast)
        shift
        PAT=""
        FAST_TIMEOUT=""
        EXTRA_ARGS=()
        while [ "$#" -gt 0 ]; do
            case "$1" in
                --)
                    shift
                    if [ "$#" -gt 0 ] && [ -z "$PAT" ]; then
                        PAT="$1"
                        shift
                    fi
                    while [ "$#" -gt 0 ]; do
                        EXTRA_ARGS+=("$1")
                        shift
                    done
                    ;;
                --fail-on-fail)
                    shift
                    ;;
                --expect)
                    if [ "$#" -lt 2 ] || [ -z "$2" ]; then
                        echo "[env.sh] error: --expect requires a regex" >&2
                        exit 2
                    fi
                    if [ -z "$PAT" ]; then
                        PAT="$2"
                    else
                        EXTRA_ARGS+=("--expect=$2")
                    fi
                    shift 2
                    ;;
                --expect=*)
                    _val="${1#*=}"
                    if [ -z "$_val" ]; then
                        echo "[env.sh] error: --expect requires a regex" >&2
                        exit 2
                    fi
                    if [ -z "$PAT" ]; then
                        PAT="$_val"
                    else
                        EXTRA_ARGS+=("--expect=$_val")
                    fi
                    shift
                    ;;
                --timeout)
                    if [ "$#" -lt 2 ] || [ -z "$2" ]; then
                        echo "[env.sh] error: --timeout requires seconds" >&2
                        exit 2
                    fi
                    FAST_TIMEOUT="$2"
                    shift 2
                    ;;
                --timeout=*)
                    _val="${1#*=}"
                    if [ -z "$_val" ]; then
                        echo "[env.sh] error: --timeout requires seconds" >&2
                        exit 2
                    fi
                    FAST_TIMEOUT="$_val"
                    shift
                    ;;
                --iso | --kernel | --boot-tar | --qemu | --objcopy | \
                --blk-img | --expect-file | --cov-out | --extra-qemu-arg | \
                --qemu-arg | --bootargs | --write-dtb | --cpu | --smp | \
                --dump)
                    if [ "$#" -lt 2 ]; then
                        echo "[env.sh] error: $1 requires an argument" >&2
                        exit 2
                    fi
                    EXTRA_ARGS+=("$1=$2")
                    shift 2
                    ;;
                -*)
                    EXTRA_ARGS+=("$1")
                    shift
                    ;;
                *)
                    if [ -z "$PAT" ]; then
                        PAT="$1"
                    else
                        EXTRA_ARGS+=("$1")
                    fi
                    shift
                    ;;
            esac
        done
        if [ -z "$PAT" ]; then
            echo "[env.sh] usage: ./scripts/env.sh test-fast" \
                "'<expect-regex>' [extra test_runner args...]" >&2
            exit 2
        fi
        case "$PAT" in
            *'\[OK\]'*|*'[OK]'*)
                ;;
            *)
                PAT="\\[OK\\].*${PAT}"
                ;;
        esac
        ensure_image
        if [ "$ARCH" = "arm64" ]; then
            FAST_TIMEOUT="${FAST_TIMEOUT:-480}"
            crun python3 tests/boot/test_arm64_boot.py \
                --kernel "${BUILD_DIR}/kernel-test.elf" \
                --qemu qemu-system-aarch64 \
                --timeout "$FAST_TIMEOUT" --fail-on-fail "--expect=$PAT" \
                "${EXTRA_ARGS[@]}"
        else
            FAST_TIMEOUT="${FAST_TIMEOUT:-90}"
            crun python3 tests/test_runner.py --arch "$ARCH" \
                --timeout "$FAST_TIMEOUT" --fail-on-fail "--expect=$PAT" \
                "${EXTRA_ARGS[@]}"
        fi
        ;;
    run)
        shift
        ensure_image
        if [ "$ARCH" = "arm64" ]; then
            ensure_formal_vectors
        fi
        ensure_configured "$ARCH"
        NET_PORTS="${MICROKERNEL_NET_PORTS:-2222:22,8080:8080}"
        PODMAN_PORT_ARGS=()
        HOSTFWD_SPEC=""
        if [ "$NET_PORTS" != "none" ] && [ -n "$NET_PORTS" ]; then
            IFS=',' read -r -a _pairs <<< "$NET_PORTS"
            for _p in "${_pairs[@]}"; do
                _hp="${_p%%:*}"
                _gp="${_p##*:}"
                PODMAN_PORT_ARGS+=(
                    --podman-arg "-p"
                    --podman-arg "127.0.0.1:${_hp}:${_hp}"
                )
                HOSTFWD_SPEC="${HOSTFWD_SPEC},hostfwd=tcp::${_hp}-:${_gp}"
            done
        fi
        if [ "$ARCH" = "arm64" ]; then
            echo "[env.sh] booting interactive arm64 Microkernel shell" \
                "(Ctrl-A X to exit)"
            if [ -n "$HOSTFWD_SPEC" ]; then
                echo "[env.sh] host->guest localhost ports: $NET_PORTS"
            fi
            crun_tty "${PODMAN_PORT_ARGS[@]}" bash -c '
                set -euo pipefail
                BDIR="$1"
                HOSTFWD_SPEC="$2"
                shift 2
                if [ ! -f "${BDIR}/kernel.elf" ] || \
                   [ ! -f "${BDIR}/boot.tar" ]; then
                    cmake --build "${BDIR}" --target kernel.elf \
                        --target boot_tar
                fi
                python3 tests/boot/test_arm64_boot.py \
                    --write-dtb "${BDIR}/run.dtb" --bootargs "init=sh"
                llvm-objcopy -O binary "${BDIR}/kernel.elf" \
                    "${BDIR}/kernel8.img"
                if [ ! -f "${BDIR}/disk.img" ]; then
                    dd if=/dev/zero of="${BDIR}/disk.img" bs=1M count=4 \
                        status=none
                fi
                # The container qemu-system-aarch64 build ships no HMP monitor,
                # so the mux chardev carries the Ctrl-A X escape instead of the
                # mon:stdio backend.
                exec qemu-system-aarch64 -M raspi4b \
                    -kernel "${BDIR}/kernel8.img" -dtb "${BDIR}/run.dtb" \
                    -initrd "${BDIR}/boot.tar" \
                    -drive "file=${BDIR}/disk.img,if=sd,format=raw" \
                    -netdev "user,id=net0${HOSTFWD_SPEC}" \
                    -device usb-net,port=1,netdev=net0 \
                    -chardev stdio,id=ser0,mux=on -serial chardev:ser0 \
                    -display none -no-reboot "$@"
            ' -- "$BUILD_DIR" "$HOSTFWD_SPEC" "$@"
            exit 0
        fi
        echo "[env.sh] booting interactive Microkernel shell (Ctrl-A X to exit)"
        if [ -n "$HOSTFWD_SPEC" ]; then
            echo "[env.sh] host->guest localhost ports: $NET_PORTS"
        fi
        crun_tty "${PODMAN_PORT_ARGS[@]}" bash -c '
            set -euo pipefail
            BDIR="$1"
            HOSTFWD_SPEC="$2"
            shift 2
            if [ ! -f "${BDIR}/kernel.elf" ] || \
               [ ! -f "${BDIR}/boot.tar" ]; then
                cmake --build "$BDIR" --target iso
            fi
            mkdir -p "${BDIR}/iso-sh/boot/grub"
            cat <<EOF > "${BDIR}/iso-sh/boot/grub/grub.cfg"
set timeout=0
set default=0
menuentry "Microkernel (Interactive Shell)" {
    multiboot2 /boot/kernel.elf init=sh
    module2 /boot/boot.tar bootfs
    boot
}
EOF
            cp "${BDIR}/kernel.elf" "${BDIR}/iso-sh/boot/kernel.elf"
            cp "${BDIR}/boot.tar" "${BDIR}/iso-sh/boot/boot.tar"
            grub-mkrescue -o "${BDIR}/microkernel-shell.iso" "${BDIR}/iso-sh" \
                >/dev/null 2>&1
            if [ ! -f "${BDIR}/disk.img" ]; then
                dd if=/dev/zero of="${BDIR}/disk.img" bs=1M count=4 \
                    status=none
            fi
            exec qemu-system-x86_64 -machine q35,accel=kvm:tcg -cpu max \
                -m 256M -smp 2 -cdrom "${BDIR}/microkernel-shell.iso" \
                -drive id=hd0,file="${BDIR}/disk.img",if=none,format=raw \
                -device virtio-blk-pci,drive=hd0,disable-legacy=on \
                -netdev "user,id=net0${HOSTFWD_SPEC}" \
                -device virtio-net-pci,netdev=net0,disable-legacy=on \
                -serial mon:stdio -display none -no-reboot "$@"
        ' -- "$BUILD_DIR" "$HOSTFWD_SPEC" "$@"
        ;;
    coverage)
        shift
        ensure_image
        # The coverage run builds the full instrumented userland and boots the
        # whole QEMU suite (TCG on arm64, roughly 2 to 3 hours), so it needs a
        # long container budget.
        if [ -z "${MICROKERNEL_CONTAINER_TIMEOUT:-}" ]; then
            MICROKERNEL_CONTAINER_TIMEOUT=16200
            export MICROKERNEL_CONTAINER_TIMEOUT
        fi
        if [ "$ARCH" = "arm64" ]; then
            ensure_formal_vectors
        fi
        crun bash -c '
            set -euo pipefail
            ARCH="$1"
            CDIR="$2"
            shift 2
            cmake -S . -B "$CDIR" -G Ninja \
                -DMICROKERNEL_ARCH="$ARCH" \
                -DCMAKE_TOOLCHAIN_FILE="cmake/clang-${ARCH}.cmake" \
                -DMICROKERNEL_COVERAGE=ON \
                -DMICROKERNEL_BUILD_DOCS=OFF "$@"
            cmake --build "$CDIR"
            rm -rf "${CDIR}/coverage"
            mkdir -p "${CDIR}/coverage/raw"
            if [ "$ARCH" = "arm64" ]; then
                # The arm64 coverage boot runs the full Ring 3 suite under QEMU
                # -M raspi4b (TCG, no KVM) and waits for the stresstest
                # COV_OP_DUMP_ALL profile flush. TCG and profile streaming make
                # the instrumented boot roughly 15x slower than x86-64 under
                # KVM, so it needs a multi-hour timeout.
                python3 tests/test_runner.py \
                    --arch arm64 \
                    --kernel "${CDIR}/kernel-test.elf" \
                    --boot-tar "${CDIR}/boot.tar" \
                    --blk-img "${CDIR}/test-blk.img" \
                    --timeout 12600 \
                    --cov-out "${CDIR}/coverage/raw" \
                    --wait-cov
            else
                python3 tests/test_runner.py \
                    --arch "$ARCH" \
                    --iso "${CDIR}/microkernel-test.iso" \
                    --blk-img "${CDIR}/test-blk.img" \
                    --timeout 420 \
                    --expect-file scripts/qemu-expects.txt \
                    --cov-out "${CDIR}/coverage/raw" \
                    --wait-cov
            fi
            python3 tools/coverage/generate_report.py \
                --raw-dir "${CDIR}/coverage/raw" \
                --build-dir "$CDIR" \
                --out-dir "${CDIR}/coverage"
        ' -- "$ARCH" "$COV_DIR" "$@"
        ;;
    clean)
        if podman image exists "$IMAGE"; then
            crun rm -rf build build-cov sysroot
        else
            rm -rf "$ROOT/build" "$ROOT/build-cov" "$ROOT/sysroot"
        fi
        ;;
    libc-exports)
        shift
        LIBC_SO="${BUILD_DIR}/libc.so"
        if [ ! -f "$ROOT/$LIBC_SO" ]; then
            echo "[env.sh] missing ${LIBC_SO}; run" \
                "'./scripts/env.sh --arch ${ARCH} build-code' first." >&2
            exit 1
        fi
        ensure_image
        if [ "$#" -gt 0 ]; then
            crun llvm-nm -D --defined-only -g --format=just-symbols \
                "$LIBC_SO" | sort -u | grep -E "$1"
        else
            crun llvm-nm -D --defined-only -g --format=just-symbols \
                "$LIBC_SO" | sort -u
        fi
        ;;
    next-ids)
        python3 - "$ROOT" << 'PY'
import re, sys
from pathlib import Path

root = Path(sys.argv[1]) / "docs"
pats = [
    ("SWR", re.compile(r":id:\s+(SWR_[A-Z]+)_(\d{4})\b")),
    ("COMP", re.compile(r":id:\s+(COMP_[A-Z]+)_(\d{4})\b")),
    ("VER", re.compile(r":id:\s+(VER_[A-Z]+)_(\d{4})\b")),
    ("ICD", re.compile(r":id:\s+(ICD_[A-Z]+)_(\d{4})\b")),
    ("ADR", re.compile(r":id:\s+(ADR)_(\d{4})\b")),
    ("BDR", re.compile(r":id:\s+(BDR)_(\d{4})\b")),
    ("WDR", re.compile(r":id:\s+(WDR)_(\d{4})\b")),
    ("TSK", re.compile(r":id:\s+(TSK)_(\d{4})\b")),
    ("RDM", re.compile(r":id:\s+(RDM)_(\d{4})\b")),
]
high: dict[str, int] = {}
for p in root.rglob("*.md"):
    txt = p.read_text(encoding="utf-8", errors="ignore")
    for _, rx in pats:
        for m in rx.finditer(txt):
            key, num = m.group(1), int(m.group(2))
            if num > high.get(key, 0):
                high[key] = num
for key in sorted(high):
    print(f"{key}_{high[key] + 1:04d} (last: {key}_{high[key]:04d})")
PY
        ;;
    task)
        shift
        if [ "$#" -lt 1 ]; then
            echo "[env.sh] usage: ./scripts/env.sh task TSK_NNNN" >&2
            exit 2
        fi
        python3 - "$ROOT/docs/records/TASKS.md" \
            "$ROOT/docs/records/tasks" "$1" << 'PY'
import re, sys
from pathlib import Path

lines = Path(sys.argv[1]).read_text(encoding="utf-8").splitlines()
tasks_dir = Path(sys.argv[2])
tid = sys.argv[3]
start = None
for idx, line in enumerate(lines):
    if re.match(rf"^###\s+{re.escape(tid)}\b", line):
        start = idx
        break
if start is None:
    print(f"Task {tid} not found in docs/records/TASKS.md", file=sys.stderr)
    sys.exit(1)
end = len(lines)
for idx in range(start + 1, len(lines)):
    if lines[idx].startswith("### ") or lines[idx].startswith("## "):
        end = idx
        break
for idx in range(start, end):
    print(f"{idx + 1}: {lines[idx]}")
plan = tasks_dir / f"{tid}.md"
if plan.is_file():
    rel = plan.relative_to(Path(sys.argv[1]).resolve().parents[2])
    print(f"\n--- {rel} ---")
    plan_lines = plan.read_text(encoding="utf-8").splitlines()
    for line_no, line in enumerate(plan_lines, 1):
        print(f"{line_no}: {line}")
PY
        ;;
    check-text)
        shift
        DEFAULT_TRACE_DIR="$HOME/.agents/skills/docs-traceability-setup"
        SKILL_DIR="${DOCS_TRACEABILITY_SKILL:-$DEFAULT_TRACE_DIR}"
        CHECK_TEXT="$SKILL_DIR/scripts/check_text.py"
        if [ ! -f "$CHECK_TEXT" ]; then
            echo "[env.sh] missing check_text.py at $CHECK_TEXT" >&2
            exit 1
        fi
        _has_fix=0
        _has_changed=0
        _path_cnt=0
        _args=()
        for _a in "$@"; do
            if [ "$_a" = "--fix" ]; then
                _has_fix=1
                _args+=("$_a")
            elif [ "$_a" = "--changed" ]; then
                _has_changed=1
            else
                _args+=("$_a")
                if [ "${_a#-}" = "$_a" ]; then
                    _path_cnt=$((_path_cnt + 1))
                fi
            fi
        done
        if [ "$_has_changed" -eq 1 ]; then
            while IFS= read -r _p; do
                if [ -n "$_p" ] && [ -f "$ROOT/$_p" ]; then
                    _args+=("$_p")
                    _path_cnt=$((_path_cnt + 1))
                fi
            done < <(git -C "$ROOT" status --porcelain --untracked-files=all \
                | awk '{print $NF}' | grep -v '^build/' || true)
            if [ "$_path_cnt" -eq 0 ]; then
                echo "TEXT: PASS (no changed files)"
                exit 0
            fi
        fi
        if [ "$_has_fix" -eq 1 ] && [ "$_path_cnt" -eq 0 ]; then
            echo "[env.sh] error: 'check-text --fix' requires explicit" \
                "file paths or --changed." >&2
            exit 2
        fi
        _text_rc=0
        python3 "$CHECK_TEXT" --root "$ROOT" "${_args[@]}" || _text_rc=1
        python3 - "$ROOT" "$_has_fix" "${_args[@]}" <<'PY' || _text_rc=1
import subprocess
import sys
from pathlib import Path

root = Path(sys.argv[1]).resolve()
fix = sys.argv[2] == "1"
raw_paths = [a for a in sys.argv[3:] if not a.startswith("-")]
if raw_paths:
    targets = [root / p for p in raw_paths]
else:
    out = subprocess.check_output(["git", "-C", str(root), "ls-files"],
                                  text=True)
    targets = [root / p for p in out.splitlines() if p]

rc = 0
for path in targets:
    if not path.is_file():
        continue
    try:
        data = path.read_bytes()
    except OSError:
        continue
    if not data or b"\x00" in data[:8192]:
        continue
    if not data.endswith(b"\n"):
        if fix:
            path.write_bytes(data + b"\n")
        else:
            rel = path.relative_to(root)
            print(f"{rel}: missing trailing newline (.editorconfig)")
            rc = 1
sys.exit(rc)
PY
        if [ "$_text_rc" -eq 0 ]; then
            echo "TEXT: PASS"
            exit 0
        else
            echo "TEXT: FAIL"
            exit 1
        fi
        ;;
    session-model)
        shift
        python3 - <<'PY'
import json
import os
from pathlib import Path

model = ""
for key in (
    "AGENT_MODEL",
    "AI_MODEL",
    "ANTHROPIC_MODEL",
    "OPENAI_MODEL",
    "GEMINI_MODEL",
    "LLM_MODEL",
):
    val = os.environ.get(key, "").strip()
    if val:
        model = val
        break

if not model:
    for key, val in sorted(os.environ.items()):
        if not key.endswith("_SESSION_FILE") or not val:
            continue
        p = Path(val)
        if not p.is_file():
            continue
        try:
            with p.open("r", encoding="utf-8", errors="ignore") as fh:
                for raw in fh:
                    raw = raw.strip()
                    if not raw or not raw.startswith("{"):
                        continue
                    try:
                        obj = json.loads(raw)
                    except json.JSONDecodeError:
                        continue
                    if not isinstance(obj, dict):
                        continue
                    if obj.get("type") == "model_change" and obj.get("modelId"):
                        model = str(obj["modelId"]).strip()
                    elif obj.get("modelId") and not model:
                        model = str(obj["modelId"]).strip()
                    elif obj.get("model") and not model:
                        model = str(obj["model"]).strip()
        except OSError:
            continue
        if model:
            break

if model:
    print(model)
else:
    print("unknown")
PY
        ;;
    check-ste)
        shift
        exec python3 "$ROOT/tools/check_ste.py" --root "$ROOT" "$@"
        ;;
    check-commit-msg)
        shift
        _fix_msg=0
        if [ "${1:-}" = "--fix" ]; then
            _fix_msg=1
            shift
        fi
        if [ "$#" -ne 1 ] || [ ! -f "$1" ]; then
            echo "[env.sh] usage: ./scripts/env.sh check-commit-msg [--fix]" \
                "<message-file>" >&2
            exit 2
        fi
        if [ "$_fix_msg" -eq 1 ]; then
            python3 - "$1" <<'PY'
import sys, textwrap
path = sys.argv[1]
lines = open(path, encoding="utf-8").read().splitlines()
if not lines:
    sys.exit(0)
out = [lines[0]]
para = []
def flush():
    if para:
        wrapped = textwrap.fill(
            " ".join(para),
            width=80,
            break_long_words=False,
            break_on_hyphens=False,
        )
        out.extend(wrapped.splitlines())
        para.clear()
trailers = (
    "Assisted-by:",
    "Signed-off-by:",
    "Co-authored-by:",
    "BREAKING CHANGE:",
    "- ",
    "* ",
)
for ln in lines[1:]:
    s = ln.strip()
    if not s:
        flush()
        out.append("")
    elif ln.startswith(trailers):
        flush()
        out.append(ln)
    else:
        para.append(s)
flush()
open(path, "w", encoding="utf-8").write("\n".join(out) + "\n")
PY
        fi
        exec "$ROOT/scripts/hooks/commit-msg" "$1"
        ;;
    check-fast)
        shift
        rc=0
        "$ROOT/scripts/formatter-agent.sh" || rc=1
        "$ROOT/scripts/env.sh" check-text || rc=1
        "$ROOT/scripts/env.sh" check-ste || rc=1
        if [ "$rc" -ne 0 ]; then
            echo "CHECK-FAST: FAIL (static format/text/STE gate)"
            exit 1
        fi
        if [ -f "$ROOT/build/x86-64/CTestTestfile.cmake" ]; then
            FAST_RE='^(posix\.symbol_diff|arch\.microkernel_boundary)$'
            ensure_image
            crun ctest --test-dir build/x86-64 --output-on-failure \
                -R "$FAST_RE" || rc=1
        fi
        if [ -f "$ROOT/build/formal/CTestTestfile.cmake" ]; then
            ensure_image
            crun ctest --test-dir build/formal --output-on-failure || rc=1
        fi
        if [ -f "$ROOT/build/docs/CTestTestfile.cmake" ]; then
            ensure_image
            crun ctest --test-dir build/docs --output-on-failure \
                -R '^traceability\.unit$' || rc=1
        fi
        if [ -f "$ROOT/build/arm64/CTestTestfile.cmake" ]; then
            ensure_image
            crun ctest --test-dir build/arm64 --output-on-failure \
                -R '^posix\.symbol_diff$' || rc=1
        fi
        if [ "$rc" -eq 0 ]; then
            echo "CHECK-FAST: PASS"
        else
            echo "CHECK-FAST: FAIL"
        fi
        exit "$rc"
        ;;
    shell)
        shift
        if [ "$#" -gt 0 ]; then
            echo "[env.sh] error: 'env.sh shell' opens an interactive" \
                "shell and takes no arguments." >&2
            echo "[env.sh] hint: omit 'shell' to run a command:" \
                "./scripts/env.sh <cmd...>" >&2
            exit 2
        fi
        ensure_image
        crun_tty bash
        ;;
    *)
        ensure_image
        if [[ "$*" == *qemu-system-* ]] && [ "$1" != "timeout" ]; then
            MICROKERNEL_CONTAINER_TIMEOUT="${MICROKERNEL_CONTAINER_TIMEOUT:-60}"
            export MICROKERNEL_CONTAINER_TIMEOUT
            crun "$@"
        else
            crun "$@"
        fi
        ;;
esac
