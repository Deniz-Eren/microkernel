##
# @file     CMakeLists.txt
# @brief    Out-of-source CMake and CTest build for formal/ and llvm-lifter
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
find_program(LLVM_CONFIG_EXECUTABLE llvm-config REQUIRED)
find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)

set(FORMAL_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
get_filename_component(FORMAL_REPO_ROOT "${FORMAL_SRC_DIR}/.." ABSOLUTE)
set(FORMAL_WS_DIR "${CMAKE_BINARY_DIR}/lake-ws")
set(FORMAL_NEEDS_JSON "${CMAKE_BINARY_DIR}/needs.json")
set(FORMAL_WATCHDOG_VECTORS_H "${CMAKE_BINARY_DIR}/watchdog_vectors.h")
set(FORMAL_WATCHDOG_LL "${CMAKE_BINARY_DIR}/watchdog.ll")
set(FORMAL_EXTRACTED_DIR "${FORMAL_WS_DIR}/Extracted")
set(FORMAL_EXTRACTED_ROOT "${FORMAL_WS_DIR}/Extracted.lean")
set(FORMAL_WATCHDOG_EXTRACTED
    "${FORMAL_EXTRACTED_DIR}/Kernel/Arch/Arm64/Watchdog.lean"
)
set(FORMAL_STAMP "${CMAKE_BINARY_DIR}/lake-build.stamp")
set(FORMAL_CHECK_SCRIPT "${FORMAL_SRC_DIR}/Tools/check_formal.py")
set(ARM64_SKILL_REF_DIR
    "${FORMAL_REPO_ROOT}/docs/skills/arm64-bcm2711-hw/references"
)
set(ARM64_MANIFEST_TSV "${ARM64_SKILL_REF_DIR}/arm64-bcm2711-manifest.tsv")
set(WATCHDOG_C_SRC "${FORMAL_REPO_ROOT}/kernel/arch/arm64/watchdog.c")
set(ARM64_HDR_SRC "${FORMAL_REPO_ROOT}/kernel/arch/arm64/arm64.h")

# Build the fail-closed host LLVM IR-to-Lean extractor using container llvm-dev.
execute_process(
    COMMAND "${LLVM_CONFIG_EXECUTABLE}" --includedir
    OUTPUT_VARIABLE _llvm_incdir
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _llvm_inc_rc
)
execute_process(
    COMMAND "${LLVM_CONFIG_EXECUTABLE}" --cxxflags
    OUTPUT_VARIABLE _llvm_cxxflags_raw
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _llvm_cxx_rc
)
execute_process(
    COMMAND "${LLVM_CONFIG_EXECUTABLE}" --ldflags --libs core irreader support
    OUTPUT_VARIABLE _llvm_ldflags_raw
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _llvm_ld_rc
)
execute_process(
    COMMAND "${CLANG_EXECUTABLE}" -print-resource-dir
    OUTPUT_VARIABLE _clang_res_dir
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _clang_res_rc
)
if(NOT _llvm_inc_rc EQUAL 0 OR NOT _llvm_cxx_rc EQUAL 0 OR
   NOT _llvm_ld_rc EQUAL 0 OR NOT _clang_res_rc EQUAL 0)
    message(FATAL_ERROR "Failed to query llvm-config or clang resource dir")
endif()
string(
    REPLACE "-I${_llvm_incdir}" "" _llvm_cxxflags_raw "${_llvm_cxxflags_raw}"
)
separate_arguments(_llvm_cxxflags NATIVE_COMMAND "${_llvm_cxxflags_raw}")
separate_arguments(_llvm_ldflags NATIVE_COMMAND "${_llvm_ldflags_raw}")

add_executable(
    llvm-lifter
    "${FORMAL_REPO_ROOT}/tools/llvm-lifter/llvm_to_lean.cpp"
)
target_include_directories(llvm-lifter SYSTEM PRIVATE "${_llvm_incdir}")
target_compile_options(
    llvm-lifter PRIVATE ${_llvm_cxxflags} -Wall -Wextra -Werror
)
target_link_options(llvm-lifter PRIVATE ${_llvm_ldflags})

# Stage a symlinked Lake workspace inside CMAKE_BINARY_DIR so Lake never writes
# .lake/ caches or generated Lean files into CMAKE_SOURCE_DIR/formal/.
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

# Emit arm64 LLVM 14 IR from unmodified watchdog.c and lift it into Lean 4.
add_custom_command(
    OUTPUT "${FORMAL_WATCHDOG_LL}"
    COMMAND
        "${CLANG_EXECUTABLE}"
        -target aarch64-unknown-none-elf
        -O3 -DNDEBUG -ffreestanding -nostdlib -nostdinc
        -fno-builtin -fno-stack-protector -fno-pic -fno-pie
        -fno-asynchronous-unwind-tables
        -march=armv8-a -mgeneral-regs-only -std=c17
        "-I${FORMAL_REPO_ROOT}/kernel"
        "-I${FORMAL_REPO_ROOT}/kernel/include"
        "-I${FORMAL_REPO_ROOT}/kernel/arch/arm64"
        "-I${FORMAL_REPO_ROOT}/libc/include"
        "-I${FORMAL_REPO_ROOT}/libc/arch/arm64/include"
        -isystem "${_clang_res_dir}/include"
        -S -emit-llvm
        "${WATCHDOG_C_SRC}"
        -o "${FORMAL_WATCHDOG_LL}"
    DEPENDS "${WATCHDOG_C_SRC}" "${ARM64_HDR_SRC}"
    COMMENT "Emitting arm64 LLVM IR for kernel/arch/arm64/watchdog.c"
    VERBATIM
)

add_custom_command(
    OUTPUT "${FORMAL_WATCHDOG_EXTRACTED}" "${FORMAL_EXTRACTED_ROOT}"
    COMMAND
        "${CMAKE_COMMAND}" -E make_directory
        "${FORMAL_EXTRACTED_DIR}/Kernel/Arch/Arm64"
    COMMAND
        "$<TARGET_FILE:llvm-lifter>"
        --namespace Extracted.Kernel.Arch.Arm64.Watchdog
        "${FORMAL_WATCHDOG_LL}"
        "${FORMAL_WATCHDOG_EXTRACTED}"
    COMMAND
        "${Python3_EXECUTABLE}" "${FORMAL_CHECK_SCRIPT}"
        write-extracted-root "${FORMAL_EXTRACTED_ROOT}"
        Extracted.Kernel.Arch.Arm64.Watchdog
    DEPENDS llvm-lifter "${FORMAL_WATCHDOG_LL}"
    COMMENT "Lifting watchdog.ll into build/formal/lake-ws/Extracted/"
    VERBATIM
)

file(GLOB_RECURSE FORMAL_LEAN_SOURCES
    CONFIGURE_DEPENDS
    "${FORMAL_SRC_DIR}/*.lean"
    "${FORMAL_SRC_DIR}/lakefile.toml"
    "${FORMAL_SRC_DIR}/lean-toolchain"
)

add_custom_command(
    OUTPUT "${FORMAL_STAMP}" "${FORMAL_NEEDS_JSON}"
        "${FORMAL_WATCHDOG_VECTORS_H}"
    COMMAND "${LAKE_EXECUTABLE}" --dir "${FORMAL_WS_DIR}" build
    COMMAND "${LAKE_EXECUTABLE}" --dir "${FORMAL_WS_DIR}" exe export-needs
        "${FORMAL_NEEDS_JSON}"
    COMMAND "${LAKE_EXECUTABLE}" --dir "${FORMAL_WS_DIR}" exe export-vectors
        "${FORMAL_WATCHDOG_VECTORS_H}"
    COMMAND "${CMAKE_COMMAND}" -E touch "${FORMAL_STAMP}"
    DEPENDS
        ${FORMAL_LEAN_SOURCES}
        "${FORMAL_WATCHDOG_EXTRACTED}"
        "${FORMAL_EXTRACTED_ROOT}"
    WORKING_DIRECTORY "${FORMAL_WS_DIR}"
    COMMENT "Building Lean 4 formal targets, needs.json, and test vectors"
    VERBATIM
)

add_custom_target(
    formal
    ALL
    DEPENDS "${FORMAL_STAMP}" "${FORMAL_NEEDS_JSON}"
        "${FORMAL_WATCHDOG_VECTORS_H}"
)

set_property(
    DIRECTORY
    APPEND
    PROPERTY ADDITIONAL_CLEAN_FILES
        "${FORMAL_WS_DIR}/.lake"
        "${FORMAL_WS_DIR}/lake-manifest.json"
        "${FORMAL_EXTRACTED_DIR}"
        "${FORMAL_EXTRACTED_ROOT}"
        "${FORMAL_WATCHDOG_LL}"
        "${FORMAL_NEEDS_JSON}"
        "${FORMAL_WATCHDOG_VECTORS_H}"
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

add_test(
    NAME formal.manifest_audit
    COMMAND
        "${Python3_EXECUTABLE}" "${FORMAL_CHECK_SCRIPT}"
        manifest-audit "${FORMAL_SRC_DIR}" "${ARM64_MANIFEST_TSV}"
    WORKING_DIRECTORY "${FORMAL_REPO_ROOT}"
)
set_tests_properties(
    formal.manifest_audit
    PROPERTIES LABELS "formal;traceability"
)

add_test(
    NAME formal.lifter_fail_closed
    COMMAND
        "${Python3_EXECUTABLE}" "${FORMAL_CHECK_SCRIPT}"
        lifter-fail-closed "$<TARGET_FILE:llvm-lifter>"
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
)
set_tests_properties(
    formal.lifter_fail_closed
    PROPERTIES LABELS "formal"
)
