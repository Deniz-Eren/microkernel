##
# @file     CMakeLists.txt
# @brief    LLVM coverage report generator unit CTest registration
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

add_test(
    NAME coverage.unit
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/test_generate_report.py"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    coverage.unit
    PROPERTIES LABELS "docs;coverage"
)
