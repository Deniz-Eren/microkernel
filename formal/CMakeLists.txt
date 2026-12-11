##
# @file     CMakeLists.txt
# @brief    Out-of-source CMake and CTest orchestrator for formal/ and llvm-lean
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

cmake_minimum_required(VERSION 3.20)
set(CMAKE_CXX_COMPILER "/usr/bin/clang++" CACHE FILEPATH "Host C++ compiler")
project(microkernel_formal LANGUAGES CXX)

include(CTest)
enable_testing()

find_program(LEAN_EXECUTABLE lean REQUIRED)
find_program(LAKE_EXECUTABLE lake REQUIRED)
find_program(CLANG_EXECUTABLE clang PATHS /usr/bin NO_DEFAULT_PATH REQUIRED)
find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)

set(FORMAL_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
get_filename_component(FORMAL_REPO_ROOT "${FORMAL_SRC_DIR}/.." ABSOLUTE)
set(FORMAL_WS_DIR "${CMAKE_BINARY_DIR}/lake-ws")
set(FORMAL_NEEDS_JSON "${CMAKE_BINARY_DIR}/needs.json")
set(FORMAL_COVERAGE_LEAN_JSON "${CMAKE_BINARY_DIR}/coverage-lean.json")
set(FORMAL_META_JSON "${CMAKE_BINARY_DIR}/formal-meta.json")
set(FORMAL_COVERAGE_REPORT "${CMAKE_BINARY_DIR}/formal-coverage.txt")
set(FORMAL_EXTRACTED_DIR "${FORMAL_WS_DIR}/Extracted")
set(FORMAL_EXTRACTED_ROOT "${FORMAL_WS_DIR}/Extracted.lean")
set(FORMAL_STAMP "${CMAKE_BINARY_DIR}/lake-build.stamp")
set(FORMAL_CHECK_SCRIPT "${FORMAL_REPO_ROOT}/tools/formal/check_formal.py")

execute_process(
    COMMAND "${CLANG_EXECUTABLE}" -print-resource-dir
    OUTPUT_VARIABLE FORMAL_CLANG_RES_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _clang_res_rc
)
if(NOT _clang_res_rc EQUAL 0)
    message(FATAL_ERROR "Failed to query clang resource dir")
endif()

# Build the fail-closed host LLVM IR-to-Lean extractor using container llvm-dev.
add_subdirectory(
    "${FORMAL_REPO_ROOT}/tools/llvm-lean"
    "${CMAKE_BINARY_DIR}/llvm-lean-build"
)

# Stage a symlinked Lake workspace inside CMAKE_BINARY_DIR so Lake never writes
# .lake/ caches or generated Lean files into CMAKE_SOURCE_DIR/formal/.
file(MAKE_DIRECTORY "${FORMAL_WS_DIR}")
foreach(_legacy
    Models.lean
    Models
    Proofs.lean
    Proofs
    Tools
    Specs.lean
    Specs
    Kernel.lean
    Kernel
    Servers.lean
    Servers
    Libc.lean
    Libc
    Bin.lean
    Bin
)
    if(IS_SYMLINK "${FORMAL_WS_DIR}/${_legacy}")
        file(REMOVE "${FORMAL_WS_DIR}/${_legacy}")
    endif()
endforeach()

foreach(_entry
    lakefile.toml
    lean-toolchain
    Common.lean
    Common
    Canonical.lean
    Canonical
    Design.lean
    Design
    ExportNeeds.lean
    ExportCoverage.lean
)
    if(EXISTS "${FORMAL_SRC_DIR}/${_entry}")
        file(CREATE_LINK
            "${FORMAL_SRC_DIR}/${_entry}"
            "${FORMAL_WS_DIR}/${_entry}"
            SYMBOLIC
        )
    endif()
endforeach()

include("${FORMAL_SRC_DIR}/cmake/FormalHelpers.cmake")

# Mirrored leaf module directories register lifts, vector exports, and audits.
add_subdirectory(Canonical/BCM2711)
add_subdirectory(Design/Kernel/Arch/Arm64)

formal_finalize()

add_test(
    NAME formal.needs
    COMMAND
        "${Python3_EXECUTABLE}" "${FORMAL_CHECK_SCRIPT}"
        needs "${FORMAL_NEEDS_JSON}"
        --specs-root "${FORMAL_SRC_DIR}/Canonical"
        --specs-root "${FORMAL_SRC_DIR}/Design"
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
)
set_tests_properties(
    formal.needs
    PROPERTIES LABELS "formal;traceability"
)

add_test(
    NAME formal.no_sorry
    COMMAND
        "${Python3_EXECUTABLE}" "${FORMAL_CHECK_SCRIPT}"
        no-sorry "${FORMAL_SRC_DIR}"
    WORKING_DIRECTORY "${FORMAL_SRC_DIR}"
)
set_tests_properties(
    formal.no_sorry
    PROPERTIES LABELS "formal"
)

add_test(
    NAME formal.source_clean
    COMMAND
        "${Python3_EXECUTABLE}" "${FORMAL_CHECK_SCRIPT}"
        source-clean "${FORMAL_SRC_DIR}"
    WORKING_DIRECTORY "${FORMAL_SRC_DIR}"
)
set_tests_properties(
    formal.source_clean
    PROPERTIES LABELS "formal"
)

add_test(
    NAME formal.llvm_lean_fail_closed
    COMMAND
        "${Python3_EXECUTABLE}" "${FORMAL_CHECK_SCRIPT}"
        llvm-lean-fail-closed "$<TARGET_FILE:llvm-lean>"
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
)
set_tests_properties(
    formal.llvm_lean_fail_closed
    PROPERTIES LABELS "formal"
)

add_test(
    NAME formal.coverage
    COMMAND
        "${Python3_EXECUTABLE}" "${FORMAL_CHECK_SCRIPT}"
        coverage
        --repo-root "${FORMAL_REPO_ROOT}"
        --formal-src "${FORMAL_SRC_DIR}"
        --formal-build "${CMAKE_BINARY_DIR}"
        --lean-coverage "${FORMAL_COVERAGE_LEAN_JSON}"
        --needs-json "${FORMAL_NEEDS_JSON}"
        --meta-json "${FORMAL_META_JSON}"
        --report "${FORMAL_COVERAGE_REPORT}"
    WORKING_DIRECTORY "${FORMAL_REPO_ROOT}"
)
set_tests_properties(
    formal.coverage
    PROPERTIES LABELS "formal;coverage;traceability"
)

add_test(
    NAME formal.unit
    COMMAND
        "${Python3_EXECUTABLE}" -m unittest discover
        -s "${FORMAL_REPO_ROOT}/tests/formal" -v
    WORKING_DIRECTORY "${FORMAL_REPO_ROOT}"
)
set_tests_properties(
    formal.unit
    PROPERTIES LABELS "formal;unit"
)
