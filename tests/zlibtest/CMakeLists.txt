##
# @file     CMakeLists.txt
# @brief    Build configuration for the Ring 3 sysroot zlib verification test
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

if(MICROKERNEL_BUILD_ZLIB)
    # Dynamic executable: ET_DYN PIE with PT_INTERP=/boot/ld.so and DT_NEEDED
    # libz.so.1 plus libc.so, verifying the shared sysroot zlib end to end.
    microkernel_add_user_dynamic_executable(zlibtest test_zlib.c)
    target_link_libraries(zlibtest PRIVATE "${ZLIB_SO_OUT}")
    add_dependencies(zlibtest zlibso)

    if(NOT MICROKERNEL_COVERAGE)
        add_test(
            NAME libc.zlib
            COMMAND
                "${Python3_EXECUTABLE}"
                "${CMAKE_SOURCE_DIR}/tests/boot/test_zlib.py"
                --sysroot "${SYSROOT_DIR}"
                --boot-tar "${CMAKE_BINARY_DIR}/boot.tar"
                --elf-machine "${MICROKERNEL_ELF_MACHINE_NAME}"
                --readelf llvm-readelf
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        )
        set_tests_properties(
            libc.zlib
            PROPERTIES LABELS "libc"
        )
    endif()
endif()
