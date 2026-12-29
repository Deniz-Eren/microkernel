##
# @file     CMakeLists.txt
# @brief    POSIX.1-2024 header, symbol, async-signal-safety, and cancel CTests
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

add_test(
    NAME posix.headers
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/test_headers.py"
        --cc "${CMAKE_C_COMPILER}"
        --target "${MICROKERNEL_TARGET_TRIPLE}"
        --clang-include "${CLANG_RESOURCE_DIR}/include"
        --sysroot "${SYSROOT_DIR}/usr/include"
        --manifest "${CMAKE_CURRENT_SOURCE_DIR}/issue8-manifest.tsv"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    posix.headers
    PROPERTIES LABELS "posix;libc"
)

add_test(
    NAME posix.symbol_diff
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/test_symbol_diff.py"
        --cc "${CMAKE_C_COMPILER}"
        --target "${MICROKERNEL_TARGET_TRIPLE}"
        --clang-include "${CLANG_RESOURCE_DIR}/include"
        --sysroot "${SYSROOT_DIR}/usr/include"
        --nm "${CMAKE_NM}"
        --libc "${SYSROOT_DIR}/usr/lib/libc.a"
        --manifest "${CMAKE_CURRENT_SOURCE_DIR}/issue8-manifest.tsv"
        --bin-cmake "${CMAKE_SOURCE_DIR}/bin/CMakeLists.txt"
        --boot-tar "${CMAKE_BINARY_DIR}/boot.tar"
        --report "${CMAKE_BINARY_DIR}/posix-symbol-diff.txt"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    posix.symbol_diff
    PROPERTIES LABELS "posix;libc"
)

add_test(
    NAME posix.async_signal_safe
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/test_async_signal_safe.py"
        --objdump "${CMAKE_OBJDUMP}"
        --libc "${SYSROOT_DIR}/usr/lib/libc.a"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    posix.async_signal_safe
    PROPERTIES LABELS "posix;sig"
)

add_test(
    NAME posix.cancellation
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/test_cancellation.py"
        --objdump "${CMAKE_OBJDUMP}"
        --libc "${SYSROOT_DIR}/usr/lib/libc.a"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    posix.cancellation
    PROPERTIES LABELS "posix;libc"
)
