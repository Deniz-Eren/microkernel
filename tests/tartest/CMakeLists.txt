##
# @file     CMakeLists.txt
# @brief    Build configuration for the Ring 3 sysroot tar verification test
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

if(MICROKERNEL_BUILD_TAR)
    microkernel_add_user_dynamic_executable(tartest test_tar.c)

    if(NOT MICROKERNEL_COVERAGE)
        add_test(
            NAME libc.tar
            COMMAND
                "${Python3_EXECUTABLE}"
                "${CMAKE_SOURCE_DIR}/tests/boot/test_tar.py"
                --sysroot "${SYSROOT_DIR}"
                --boot-tar "${CMAKE_BINARY_DIR}/boot.tar"
                --elf-machine "${MICROKERNEL_ELF_MACHINE_NAME}"
                --readelf llvm-readelf
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        )
        set_tests_properties(
            libc.tar
            PROPERTIES LABELS "libc"
        )
    endif()
endif()
