##
# @file     CMakeLists.txt
# @brief    Build host llvm-lean LLVM 14 IR-to-Lean 4 extractor
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

find_program(LLVM_CONFIG_EXECUTABLE llvm-config REQUIRED)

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
    COMMAND "${LLVM_CONFIG_EXECUTABLE}" --ldflags
    OUTPUT_VARIABLE _llvm_ldflags_raw
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _llvm_ld_rc
)
execute_process(
    COMMAND "${LLVM_CONFIG_EXECUTABLE}" --libs core irreader support
    OUTPUT_VARIABLE _llvm_libs_raw
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE _llvm_libs_rc
)
if(NOT _llvm_inc_rc EQUAL 0 OR NOT _llvm_cxx_rc EQUAL 0 OR
   NOT _llvm_ld_rc EQUAL 0 OR NOT _llvm_libs_rc EQUAL 0)
    message(FATAL_ERROR "Failed to query llvm-config")
endif()

string(
    REPLACE "-I${_llvm_incdir}" "" _llvm_cxxflags_raw "${_llvm_cxxflags_raw}"
)
separate_arguments(_llvm_cxxflags NATIVE_COMMAND "${_llvm_cxxflags_raw}")
separate_arguments(_llvm_ldflags NATIVE_COMMAND "${_llvm_ldflags_raw}")
separate_arguments(_llvm_libs NATIVE_COMMAND "${_llvm_libs_raw}")

add_executable(llvm-lean llvm_lean.cpp)
target_include_directories(llvm-lean SYSTEM PRIVATE "${_llvm_incdir}")
target_compile_options(
    llvm-lean PRIVATE ${_llvm_cxxflags} -Wall -Wextra -Werror
)
target_link_options(llvm-lean PRIVATE ${_llvm_ldflags})
target_link_libraries(llvm-lean PRIVATE ${_llvm_libs})
set_target_properties(
    llvm-lean
    PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
