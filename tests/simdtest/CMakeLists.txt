##
# @file     CMakeLists.txt
# @brief    Build the Ring 3 SIMD/FP context isolation and ABI test
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

file(GLOB SIMDTEST_ARCH_SRCS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/arch/${MICROKERNEL_ARCH}/*.c"
)

microkernel_add_user_executable(simdtest
    ${SIMDTEST_ARCH_SRCS}
)
