##
# @file     CMakeLists.txt
# @brief    Microkernel boundary enforcement CTest registration (CNV_0007)
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

add_test(
    NAME arch.microkernel_boundary
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/test_microkernel_boundary.py"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    arch.microkernel_boundary
    PROPERTIES LABELS "arch;docs"
)
