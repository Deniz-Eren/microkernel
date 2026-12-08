##
# @file     CMakeLists.txt
# @brief    Out-of-source CMake and CTest build for the Lean 4 formal/ tree
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

cmake_minimum_required(VERSION 3.20)
project(microkernel_formal LANGUAGES NONE)

include(CTest)
enable_testing()

find_program(LEAN_EXECUTABLE lean REQUIRED)
find_program(LAKE_EXECUTABLE lake REQUIRED)
find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)

set(FORMAL_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set(FORMAL_WS_DIR "${CMAKE_BINARY_DIR}/lake-ws")
set(FORMAL_NEEDS_JSON "${CMAKE_BINARY_DIR}/needs.json")
set(FORMAL_STAMP "${CMAKE_BINARY_DIR}/lake-build.stamp")
set(FORMAL_CHECK_SCRIPT "${FORMAL_SRC_DIR}/Tools/check_formal.py")

# Stage a symlinked Lake workspace inside CMAKE_BINARY_DIR so Lake never writes
# .lake/ caches or build artifacts into CMAKE_SOURCE_DIR/formal/.
file(MAKE_DIRECTORY "${FORMAL_WS_DIR}")
foreach(_entry
    lakefile.toml
    lean-toolchain
    Specs.lean
    Specs
    Models.lean
    Models
    Proofs.lean
    Proofs
    Tools
)
    if(EXISTS "${FORMAL_SRC_DIR}/${_entry}")
        file(CREATE_LINK
            "${FORMAL_SRC_DIR}/${_entry}"
            "${FORMAL_WS_DIR}/${_entry}"
            SYMBOLIC
        )
    endif()
endforeach()

file(GLOB_RECURSE FORMAL_LEAN_SOURCES
    CONFIGURE_DEPENDS
    "${FORMAL_SRC_DIR}/*.lean"
    "${FORMAL_SRC_DIR}/lakefile.toml"
    "${FORMAL_SRC_DIR}/lean-toolchain"
)

add_custom_command(
    OUTPUT "${FORMAL_STAMP}" "${FORMAL_NEEDS_JSON}"
    COMMAND "${LAKE_EXECUTABLE}" --dir "${FORMAL_WS_DIR}" build
    COMMAND "${LAKE_EXECUTABLE}" --dir "${FORMAL_WS_DIR}" exe export-needs
        "${FORMAL_NEEDS_JSON}"
    COMMAND "${CMAKE_COMMAND}" -E touch "${FORMAL_STAMP}"
    DEPENDS ${FORMAL_LEAN_SOURCES}
    WORKING_DIRECTORY "${FORMAL_WS_DIR}"
    COMMENT "Building Lean 4 formal targets and exporting needs.json"
    VERBATIM
)

add_custom_target(
    formal
    ALL
    DEPENDS "${FORMAL_STAMP}" "${FORMAL_NEEDS_JSON}"
)

set_property(
    DIRECTORY
    APPEND
    PROPERTY ADDITIONAL_CLEAN_FILES
        "${FORMAL_WS_DIR}/.lake"
        "${FORMAL_WS_DIR}/lake-manifest.json"
        "${FORMAL_NEEDS_JSON}"
        "${FORMAL_STAMP}"
)

add_test(
    NAME formal.build
    COMMAND "${LAKE_EXECUTABLE}" --dir "${FORMAL_WS_DIR}" build
    WORKING_DIRECTORY "${FORMAL_WS_DIR}"
)
set_tests_properties(
    formal.build
    PROPERTIES LABELS "formal"
)

add_test(
    NAME formal.needs
    COMMAND
        "${Python3_EXECUTABLE}" "${FORMAL_CHECK_SCRIPT}"
        needs "${FORMAL_NEEDS_JSON}"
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
