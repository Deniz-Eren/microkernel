##
# @file     CMakeLists.txt
# @brief    Top-level CMake orchestrator for libc, servers, kernel, and tests
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

cmake_minimum_required(VERSION 3.20)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/config/PROJECT_VERSION"
)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/config/PROJECT_VERSION"
    MICROKERNEL_PROJECT_VERSION LIMIT_COUNT 1
)
string(STRIP "${MICROKERNEL_PROJECT_VERSION}" MICROKERNEL_PROJECT_VERSION)
project(microkernel VERSION "${MICROKERNEL_PROJECT_VERSION}" LANGUAGES C ASM)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(MICROKERNEL_ARCH "x86-64" CACHE STRING
    "Target 64-bit platform (x86-64 or arm64)")
# Architecture files turn this on when the static libc.a + crt0.o stage may
# build without the full userland (arm64, ADR_0024).
set(MICROKERNEL_STATIC_LIBC_SUPPORTED OFF)
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/cmake/arch/${MICROKERNEL_ARCH}.cmake")
    message(FATAL_ERROR
        "Unsupported MICROKERNEL_ARCH='${MICROKERNEL_ARCH}'. "
        "Supported platforms: x86-64, arm64.")
endif()
include("${CMAKE_SOURCE_DIR}/cmake/arch/${MICROKERNEL_ARCH}.cmake")

option(MICROKERNEL_BUILD_USERLAND
    "Build libc, Ring 3 servers, boot.tar, and the boot ISO"
    ${MICROKERNEL_USERLAND_SUPPORTED})
if(MICROKERNEL_BUILD_USERLAND AND NOT MICROKERNEL_USERLAND_SUPPORTED)
    message(FATAL_ERROR
        "MICROKERNEL_BUILD_USERLAND=ON is not yet supported for "
        "MICROKERNEL_ARCH='${MICROKERNEL_ARCH}' (ADR_0024).")
endif()

option(MICROKERNEL_COVERAGE "Enable LLVM source-based code coverage" OFF)
option(MICROKERNEL_BUILD_DOCS
    "Build Sphinx docs inside this arch tree (default OFF: use build/docs/)"
    OFF)
# Host-side CTests build x86_64-pc-linux-gnu binaries (the arm64 freestanding
# syntax check runs from the x86-64 tree), so they stay x86-64-gated; the arm64
# build tree registers only target QEMU and posix CTests.
if(MICROKERNEL_ARCH STREQUAL "x86-64")
    set(MICROKERNEL_HOST_TESTS_DEFAULT ${MICROKERNEL_BUILD_USERLAND})
else()
    set(MICROKERNEL_HOST_TESTS_DEFAULT OFF)
endif()
option(MICROKERNEL_BUILD_HOST_TESTS
    "Build and register host-side CTests (usb.host, hil.runner, arch, coverage)"
    ${MICROKERNEL_HOST_TESTS_DEFAULT})

# Every architecture and build variant keeps its own sysroot inside its build
# tree (build/<arch>/sysroot) so x86-64, arm64, and coverage never collide
# (ADR_0024).
set(SYSROOT_DIR "${CMAKE_BINARY_DIR}/sysroot")
set(MICROKERNEL_FORMAL_BUILD_DIR "${CMAKE_SOURCE_DIR}/build/formal" CACHE PATH
    "Out-of-source Lean 4 formal build directory")

if(MICROKERNEL_COVERAGE)
    set(COV_INSTR_FLAGS
        -fprofile-instr-generate
        -fcoverage-mapping
        -DMICROKERNEL_COVERAGE=1
    )
else()
    set(COV_INSTR_FLAGS "")
endif()

# Clang provides freestanding headers (stdint.h, stddef.h, stdarg.h, ...) in its
# resource dir; we pass -nostdinc and re-add exactly that directory.
execute_process(
    COMMAND ${CMAKE_C_COMPILER} -print-resource-dir
    OUTPUT_VARIABLE CLANG_RESOURCE_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
# Because -nostdinc disables Clang's implicit search paths, clear CMake's
# implicit include list so target_include_directories(...
# ${CLANG_RESOURCE_DIR}/include) is never stripped at generation time.
set(CMAKE_C_IMPLICIT_INCLUDE_DIRECTORIES "")

find_package(Python3 REQUIRED COMPONENTS Interpreter)

# Freestanding fp128 and 128-bit integer builtins for static user executables
# (arm64 links the bare-metal compiler-rt archive; x86-64 needs none).
if(MICROKERNEL_USER_LINK_BUILTINS)
    string(REGEX MATCH "^[^-]+" _microkernel_builtins_arch
                 "${MICROKERNEL_TARGET_TRIPLE}")
    set(MICROKERNEL_BUILTINS_LIB
        "${CLANG_RESOURCE_DIR}/lib/baremetal/")
    string(APPEND MICROKERNEL_BUILTINS_LIB
        "libclang_rt.builtins-${_microkernel_builtins_arch}.a")
endif()

# Link directly with ld.lld (no GCC driver involvement). <LINK_LIBRARIES> is
# empty for the kernel and carries libc.a for userland targets.
set(CMAKE_C_LINK_EXECUTABLE
    "${CMAKE_LINKER} <LINK_FLAGS> <OBJECTS> <LINK_LIBRARIES> -o <TARGET>")

enable_testing()

include("${CMAKE_SOURCE_DIR}/cmake/UserTargets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/KernelTargets.cmake")

# Stages 1 & 2: sysroot headers, libc.a, crt0.o, libc.so, and /boot/ld.so.
add_subdirectory(libc)

# Stage 2/3: Group A out-of-tree ports (zlib, OpenSSL, tzcode, tar, OpenSSH).
include("${CMAKE_SOURCE_DIR}/cmake/Ports.cmake")

# Stage 3: Ring 3 system servers, shell, and POSIX utilities.
if(MICROKERNEL_BUILD_USERLAND)
    add_subdirectory(servers)
    add_subdirectory(bin)
endif()

# Stage 4: shared kernel_objs and production kernel.elf.
add_subdirectory(kernel)

# Verification: kernel-test.elf, Ring 3 test suites, host tests, and CTests.
add_subdirectory(tests)

# Packaging: boot.tar bootfs archive and x86-64 bootable ISOs.
include("${CMAKE_SOURCE_DIR}/cmake/BootImages.cmake")

# Standalone Debian SDK packaging (microkernel-dev-<arch> and ports, ADR_0067).
if(MICROKERNEL_BUILD_USERLAND AND NOT MICROKERNEL_COVERAGE)
    add_subdirectory(sdk)
    include(CPack)
endif()

if(MICROKERNEL_BUILD_DOCS AND NOT MICROKERNEL_COVERAGE)
    add_subdirectory(docs)
endif()
