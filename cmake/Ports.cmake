##
# @file     Ports.cmake
# @brief    Group A out-of-tree Ring 3 sysroot ports orchestrator (WDR_0012)
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

if(MICROKERNEL_BUILD_USERLAND)
    # Group A out-of-tree ports (WDR_0012). zlib, OpenSSL, tzcode, tar, and
    # openssh build for x86-64 and arm64 (ADR_0024).
    include("${CMAKE_SOURCE_DIR}/cmake/zlib.cmake")
    include("${CMAKE_SOURCE_DIR}/cmake/openssl.cmake")
    include("${CMAKE_SOURCE_DIR}/cmake/tzcode.cmake")
    include("${CMAKE_SOURCE_DIR}/cmake/tar.cmake")
    include("${CMAKE_SOURCE_DIR}/cmake/openssh.cmake")

    set(CMAKE_C_LINK_EXECUTABLE
        "${CMAKE_LINKER} <LINK_FLAGS> <OBJECTS> <LINK_LIBRARIES> -o <TARGET>")
endif()
