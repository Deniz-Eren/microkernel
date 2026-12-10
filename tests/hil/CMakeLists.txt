##
# @file     CMakeLists.txt
# @brief    Hardware-in-the-loop runner unit CTest registration
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

add_test(
    NAME hil.runner
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/test_hil.py"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    hil.runner
    PROPERTIES LABELS "hil"
)
