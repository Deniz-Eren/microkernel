#!/usr/bin/env bash
##
# @file     build-agent.sh
# @brief    Run pre-commit gates: format, text, STE, build, QEMU, lint, CTest
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

# Unified pre-commit gate for microkernel. Exit code is 0 only when every gate
# passes: clang-format, docs-traceability-setup check_text.py, optional
# ste-writing-skill (tools/check_ste.py), symmetric x86-64 and arm64 builds
# (auto-configured from scratch when missing) with Sphinx -W, QEMU tests,
# clang-tidy across both architectures, and CTest across both build trees.
set -uo pipefail
cd "$(dirname "$0")/.."

ENV=./scripts/env.sh
# The arm64 CTest step runs the full QEMU boot suite with the two-boot
# persistence tests (roughly 14 minutes), so the per-command container timeout
# must cover the whole step.
export MICROKERNEL_CONTAINER_TIMEOUT="${MICROKERNEL_CONTAINER_TIMEOUT:-2400}"
DEFAULT_TRACE_DIR="$HOME/.agents/skills/docs-traceability-setup"
SKILL_DIR="${DOCS_TRACEABILITY_SKILL:-$DEFAULT_TRACE_DIR}"
CHECK_TEXT="$SKILL_DIR/scripts/check_text.py"

snapshot_worktree_tree() {
    local git_index tmp_idx tree
    git_index="$(git rev-parse --git-path index 2>/dev/null || true)"
    tmp_idx="$(mktemp)"
    if [ -n "$git_index" ] && [ -f "$git_index" ]; then
        cp "$git_index" "$tmp_idx"
    else
        rm -f "$tmp_idx"
    fi
    tree="$(
        GIT_INDEX_FILE="$tmp_idx" git add -A &&
            GIT_INDEX_FILE="$tmp_idx" git write-tree
    )"
    rm -f "$tmp_idx"
    printf '%s\n' "$tree"
}

STAMP_FILE="$(git rev-parse --git-path .build-agent-pass 2>/dev/null || true)"
TREE_BEFORE=""
HEAD_BEFORE=""
if [ -n "$STAMP_FILE" ]; then
    rm -f "$STAMP_FILE"
    TREE_BEFORE="$(snapshot_worktree_tree 2>/dev/null || true)"
    HEAD_BEFORE="$(git rev-parse HEAD 2>/dev/null || true)"
fi

if ! ./scripts/formatter-agent.sh; then
    echo "BUILD: FAIL (format step)"
    exit 1
fi

echo "==> text (docs-traceability-setup)"
if [ ! -f "$CHECK_TEXT" ]; then
    echo "BUILD: FAIL (missing check_text.py at $CHECK_TEXT)"
    exit 1
fi
TEXT_LOG="$(mktemp)"
if ! python3 "$CHECK_TEXT" --root . > "$TEXT_LOG" 2>&1; then
    echo "BUILD: FAIL (check_text step; log: $TEXT_LOG)"
    head -30 "$TEXT_LOG"
    exit 1
fi

echo "==> ste (ste-writing-skill)"
DEFAULT_STE_DIR="$HOME/.agents/skills/ste-writing-skill"
STE_SKILL_DIR="${STE_WRITING_SKILL:-$DEFAULT_STE_DIR}"
if [ -f "$STE_SKILL_DIR/scripts/ste_check.py" ] && \
   [ -f "$STE_SKILL_DIR/data/dict.json" ]; then
    STE_LOG="$(mktemp)"
    if ! python3 tools/check_ste.py --root . > "$STE_LOG" 2>&1; then
        echo "BUILD: FAIL (ste step; log: $STE_LOG)"
        head -40 "$STE_LOG"
        exit 1
    fi
else
    echo "STE: SKIP (ste-writing-skill not installed at $STE_SKILL_DIR)"
fi

echo "==> build (formal)"
FORMAL_BUILD_LOG="$(mktemp)"
if ! "$ENV" formal > "$FORMAL_BUILD_LOG" 2>&1; then
    echo "BUILD: FAIL (formal build step; log: $FORMAL_BUILD_LOG)"
    tail -30 "$FORMAL_BUILD_LOG"
    exit 1
fi

echo "==> build (x86-64)"
BUILD_LOG="$(mktemp)"
if ! "$ENV" --arch x86-64 build > "$BUILD_LOG" 2>&1; then
    echo "BUILD: FAIL (x86-64 build step; log: $BUILD_LOG)"
    tail -30 "$BUILD_LOG"
    exit 1
fi

echo "==> build (arm64)"
ARM_BUILD_LOG="$(mktemp)"
if ! "$ENV" --arch arm64 build > "$ARM_BUILD_LOG" 2>&1; then
    echo "BUILD: FAIL (arm64 build step; log: $ARM_BUILD_LOG)"
    tail -30 "$ARM_BUILD_LOG"
    exit 1
fi

echo "==> build (docs)"
rm -rf build/docs/doctrees
DOCS_BUILD_LOG="$(mktemp)"
if ! "$ENV" docs > "$DOCS_BUILD_LOG" 2>&1; then
    echo "BUILD: FAIL (docs build step; log: $DOCS_BUILD_LOG)"
    tail -30 "$DOCS_BUILD_LOG"
    exit 1
fi

echo "==> test (x86-64)"
TEST_LOG="$(mktemp)"
if ! "$ENV" --arch x86-64 test --timeout 120 \
    --expect-file scripts/qemu-expects.txt \
    > "$TEST_LOG" 2>&1; then
    echo "BUILD: FAIL (x86-64 test step; log: $TEST_LOG)"
    tail -20 "$TEST_LOG"
    exit 1
fi
TESTS="$(grep -c '^\[OK\]' "$TEST_LOG" || true)"
echo "tests: $TESTS [OK] expectations matched"

echo "==> lint (x86-64 and arm64)"
LINT_LOG="$(mktemp)"
TIDY_X64="run-clang-tidy -p build/x86-64 -quiet \$(find include kernel libc"
TIDY_X64="$TIDY_X64 servers bin tests -path '*/arch/arm64' -prune -o"
TIDY_X64="$TIDY_X64 \( -name '*.c' -o -name '*.h' \) -print)"
TIDY_ARM="run-clang-tidy -p build/arm64 -quiet \$(find kernel/arch/arm64"
TIDY_ARM="$TIDY_ARM kernel/lib tests/kernel/arch/arm64 tests/kernel/include"
TIDY_ARM="$TIDY_ARM \( -name '*.c' -o -name '*.h' \))"
"$ENV" bash -c "$TIDY_X64 && $TIDY_ARM" > "$LINT_LOG" 2>&1
if grep -qE 'warning:|error:' "$LINT_LOG"; then
    echo "BUILD: FAIL (lint findings; log: $LINT_LOG)"
    grep -E 'warning:|error:' "$LINT_LOG" | head -20
    exit 1
fi

echo "==> ctest (x86-64)"
CTEST_X64_LOG="$(mktemp)"
if ! "$ENV" ctest --test-dir build/x86-64 --output-on-failure \
    > "$CTEST_X64_LOG" 2>&1; then
    echo "BUILD: FAIL (x86-64 ctest step; log: $CTEST_X64_LOG)"
    tail -30 "$CTEST_X64_LOG"
    exit 1
fi
grep -E 'tests passed|Total Test time' "$CTEST_X64_LOG" || true

echo "==> ctest (arm64)"
CTEST_ARM_LOG="$(mktemp)"
if ! "$ENV" ctest --test-dir build/arm64 --output-on-failure \
    > "$CTEST_ARM_LOG" 2>&1; then
    echo "BUILD: FAIL (arm64 ctest step; log: $CTEST_ARM_LOG)"
    tail -30 "$CTEST_ARM_LOG"
    exit 1
fi
grep -E 'tests passed|Total Test time' "$CTEST_ARM_LOG" || true

echo "==> ctest (formal)"
CTEST_FORMAL_LOG="$(mktemp)"
if ! "$ENV" ctest --formal > "$CTEST_FORMAL_LOG" 2>&1; then
    echo "BUILD: FAIL (formal ctest step; log: $CTEST_FORMAL_LOG)"
    tail -30 "$CTEST_FORMAL_LOG"
    exit 1
fi
grep -E 'tests passed|Total Test time' "$CTEST_FORMAL_LOG" || true

echo "==> ctest (docs)"
CTEST_DOCS_LOG="$(mktemp)"
if ! "$ENV" ctest --test-dir build/docs --output-on-failure \
    > "$CTEST_DOCS_LOG" 2>&1; then
    echo "BUILD: FAIL (docs ctest step; log: $CTEST_DOCS_LOG)"
    tail -30 "$CTEST_DOCS_LOG"
    exit 1
fi
grep -E 'tests passed|Total Test time' "$CTEST_DOCS_LOG" || true

if [ -n "$STAMP_FILE" ] && [ -n "$TREE_BEFORE" ] && [ -n "$HEAD_BEFORE" ]; then
    TREE_AFTER="$(snapshot_worktree_tree 2>/dev/null || true)"
    HEAD_AFTER="$(git rev-parse HEAD 2>/dev/null || true)"
    if [ "$TREE_AFTER" = "$TREE_BEFORE" ] &&
       [ "$HEAD_AFTER" = "$HEAD_BEFORE" ]; then
        {
            printf 'tree=%s\n' "$TREE_AFTER"
            printf 'head=%s\n' "$HEAD_AFTER"
            printf 'timestamp=%s\n' "$(date +%s)"
        } > "$STAMP_FILE"
    fi
fi

echo "BUILD: PASS"
