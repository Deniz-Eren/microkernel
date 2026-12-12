##
# @file     CMakeLists.txt
# @brief    CTest verifying microkernel-dev Debian SDK and out-of-tree builds
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

if(MICROKERNEL_BUILD_USERLAND AND NOT MICROKERNEL_COVERAGE)
    add_test(
        NAME sdk.deb_build
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_deb_sdk.py"
            --build-dir "${CMAKE_BINARY_DIR}"
            --arch "${MICROKERNEL_ARCH}"
            --version "${PROJECT_VERSION}"
            --elf-machine "${MICROKERNEL_ELF_MACHINE_NAME}"
            --readelf "llvm-readelf"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        sdk.deb_build
        PROPERTIES LABELS "sdk;libc"
    )
endif()
