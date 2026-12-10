##
# @file     CMakeLists.txt
# @brief    Build the kernel, the C library, user programs, and the boot ISO
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

cmake_minimum_required(VERSION 3.20)
project(microkernel C ASM)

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

#------------------------------------------------------------------------------
# Stage 1: install public headers into the sysroot
#------------------------------------------------------------------------------
file(GLOB_RECURSE PUBLIC_HEADERS CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/libc/include/*.h
    ${CMAKE_SOURCE_DIR}/libc/arch/${MICROKERNEL_ARCH}/include/*.h)
# Freestanding compiler headers (stdint.h, stddef.h, stdarg.h, ...) are vendored
# into the sysroot so every component compiles against it uniformly.
add_custom_target(install_headers
    COMMAND ${CMAKE_COMMAND} -E make_directory ${SYSROOT_DIR}/usr/include
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CLANG_RESOURCE_DIR}/include ${SYSROOT_DIR}/usr/include
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/libc/include ${SYSROOT_DIR}/usr/include
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/libc/arch/${MICROKERNEL_ARCH}/include
            ${SYSROOT_DIR}/usr/include
    DEPENDS ${PUBLIC_HEADERS}
    COMMENT "Stage 1: installing ${MICROKERNEL_ARCH} headers into sysroot"
)

#------------------------------------------------------------------------------
# Stage 2: cross-compile libc + crt0 against the sysroot. The full userland
# (libc.so, ld.so, servers) needs MICROKERNEL_BUILD_USERLAND; the static libc.a
# and crt0.o stage also builds for architectures with
# MICROKERNEL_STATIC_LIBC_SUPPORTED (arm64, ADR_0024).
#------------------------------------------------------------------------------
if(MICROKERNEL_BUILD_USERLAND OR MICROKERNEL_STATIC_LIBC_SUPPORTED)
set(USER_CFLAGS
    -ffreestanding
    -nostdlib
    -nostdinc
    -fno-builtin
    -fno-stack-protector
    -fno-pic
    -fno-pie
    -fno-asynchronous-unwind-tables
    ${MICROKERNEL_USER_ARCH_CFLAGS}
    -Wall
    -Wextra
    -Werror
)
# CMake dedups identical "-isystem" tokens; add include dirs per-target instead.

file(GLOB LIBC_SRCS CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/libc/src/*.c
    ${CMAKE_SOURCE_DIR}/libc/arch/${MICROKERNEL_ARCH}/*.c)
if(MICROKERNEL_COVERAGE)
    foreach(src IN LISTS LIBC_SRCS)
        get_filename_component(fname "${src}" NAME)
        if(fname STREQUAL "cov_runtime.c")
            set_source_files_properties("${src}" PROPERTIES
                COMPILE_OPTIONS "-DMICROKERNEL_COVERAGE=1")
        else()
            set_source_files_properties("${src}" PROPERTIES
                COMPILE_OPTIONS "${COV_INSTR_FLAGS}")
        endif()
    endforeach()
endif()
add_library(c STATIC ${LIBC_SRCS} ${MICROKERNEL_LIBC_ASM_SRCS})
target_compile_options(c PRIVATE ${USER_CFLAGS})
target_include_directories(c SYSTEM PRIVATE
    ${SYSROOT_DIR}/usr/include
    ${CLANG_RESOURCE_DIR}/include
)
set_target_properties(c PROPERTIES
    ARCHIVE_OUTPUT_NAME "c"
    ARCHIVE_OUTPUT_DIRECTORY ${SYSROOT_DIR}/usr/lib
    SUFFIX ".a"
)
add_dependencies(c install_headers)

add_custom_command(
    OUTPUT ${SYSROOT_DIR}/usr/lib/crt0.o
    COMMAND ${CMAKE_COMMAND} -E make_directory ${SYSROOT_DIR}/usr/lib
    COMMAND ${CMAKE_C_COMPILER} ${USER_CFLAGS}
            -target ${MICROKERNEL_TARGET_TRIPLE}
            -isystem ${SYSROOT_DIR}/usr/include
            -c ${MICROKERNEL_CRT0_SRC}
            -o ${SYSROOT_DIR}/usr/lib/crt0.o
    DEPENDS ${MICROKERNEL_CRT0_SRC} install_headers
    COMMENT "Stage 2: compiling crt0.o (${MICROKERNEL_ARCH})"
    VERBATIM
)
add_custom_target(crt0 DEPENDS ${SYSROOT_DIR}/usr/lib/crt0.o)
add_dependencies(c crt0)
endif() # MICROKERNEL_BUILD_USERLAND OR MICROKERNEL_STATIC_LIBC_SUPPORTED

# The dynamic loader stage (libc.so and ld.so) also builds for architectures
# with MICROKERNEL_DYNLOADER_SUPPORTED (arm64) ahead of the full userland.
if(MICROKERNEL_BUILD_USERLAND OR MICROKERNEL_DYNLOADER_SUPPORTED)
#------------------------------------------------------------------------------
# Stage 2: shared libc.so (-fPIC) alongside static libc.a. Dynamic Ring 3
# executables link against libc.so and load /boot/ld.so; static executables keep
# linking libc.a. In coverage builds the instrumented libc.a objects carry the
# profile runtime, so libc.so stays linkable with the same source-file
# properties (cov_runtime.c provides the freestanding stubs). Arm64 links the
# bare-metal compiler-rt builtins archive so fp128 and 128-bit integer helpers
# resolve inside the shared library.
#------------------------------------------------------------------------------
set(LIBC_SO_OUT ${CMAKE_BINARY_DIR}/libc.so)
add_library(libcso_obj OBJECT ${LIBC_SRCS} ${MICROKERNEL_LIBC_ASM_SRCS})
set(LIBCSO_CFLAGS ${USER_CFLAGS})
list(REMOVE_ITEM LIBCSO_CFLAGS -fno-pic -fno-pie)
list(APPEND LIBCSO_CFLAGS -fPIC)
target_compile_options(libcso_obj PRIVATE ${LIBCSO_CFLAGS})
target_include_directories(libcso_obj SYSTEM PRIVATE
    ${SYSROOT_DIR}/usr/include
    ${CLANG_RESOURCE_DIR}/include
)
add_dependencies(libcso_obj install_headers)

add_custom_command(
    OUTPUT ${LIBC_SO_OUT}
    COMMAND ${CMAKE_LINKER} -shared -soname libc.so
            -z separate-code
            --hash-style=both
            --build-id=none
            ${MICROKERNEL_USER_SO_LINK_FLAGS}
            $<TARGET_OBJECTS:libcso_obj>
            ${MICROKERNEL_BUILTINS_LIB}
            -o ${LIBC_SO_OUT}
    DEPENDS libcso_obj $<TARGET_OBJECTS:libcso_obj>
    COMMENT "Stage 2: linking shared libc.so"
    VERBATIM
    COMMAND_EXPAND_LISTS
)
add_custom_target(libcso ALL DEPENDS ${LIBC_SO_OUT})
add_custom_command(
    OUTPUT ${SYSROOT_DIR}/usr/lib/libc.so
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${LIBC_SO_OUT} ${SYSROOT_DIR}/usr/lib/libc.so
    DEPENDS ${LIBC_SO_OUT}
    COMMENT "Stage 2: installing libc.so into the sysroot"
    VERBATIM
)
add_custom_target(libcso_install DEPENDS ${SYSROOT_DIR}/usr/lib/libc.so)
add_dependencies(libcso libcso_install)
set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
    "libc.so=${LIBC_SO_OUT}")
set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_DEPS libcso)

if(MICROKERNEL_BUILD_USERLAND)
# Group A out-of-tree ports (WDR_0012). zlib, OpenSSL, tzcode, tar, and openssh
# build for x86-64 and arm64 (ADR_0024).
include(cmake/zlib.cmake)
include(cmake/openssl.cmake)
include(cmake/tzcode.cmake)
include(cmake/tar.cmake)
include(cmake/openssh.cmake)

#------------------------------------------------------------------------------
# Stage 3: Ring 3 servers and test applications
#------------------------------------------------------------------------------
set(CMAKE_C_LINK_EXECUTABLE
    "${CMAKE_LINKER} <LINK_FLAGS> <OBJECTS> <LINK_LIBRARIES> -o <TARGET>")
endif() # MICROKERNEL_BUILD_USERLAND (Group A ports)
endif() # MICROKERNEL_BUILD_USERLAND OR MICROKERNEL_DYNLOADER_SUPPORTED

#------------------------------------------------------------------------------
# Stage 3: static Ring 3 executable helper (used by x86-64 userland targets and
# by the arm64 static libc test executables)
#------------------------------------------------------------------------------
function(microkernel_add_user_executable name)
    set(boot_name "${name}")
    set(srcs ${ARGN})
    list(GET srcs 0 first_arg)
    if(first_arg STREQUAL "BOOT_NAME")
        list(GET srcs 1 boot_name)
        list(SUBLIST srcs 2 -1 srcs)
    endif()
    add_executable(${name} ${srcs})
    target_compile_options(${name} PRIVATE ${USER_CFLAGS})
    if(MICROKERNEL_COVERAGE)
        target_compile_options(${name} PRIVATE ${COV_INSTR_FLAGS})
    endif()
    target_include_directories(${name} SYSTEM PRIVATE
        ${SYSROOT_DIR}/usr/include
        ${CLANG_RESOURCE_DIR}/include
    )
    target_link_options(${name} PRIVATE
        -static
        --no-pie
        -T ${MICROKERNEL_USER_LINKER_SCRIPT}
        -z noseparate-code
        --build-id=none
        ${SYSROOT_DIR}/usr/lib/crt0.o
    )
    if(MICROKERNEL_USER_MAX_PAGE_SIZE)
        target_link_options(${name} PRIVATE
            -zmax-page-size=${MICROKERNEL_USER_MAX_PAGE_SIZE})
    endif()
    set_target_properties(${name} PROPERTIES LINK_DEPENDS
        ${MICROKERNEL_USER_LINKER_SCRIPT})
    target_link_libraries(${name} PRIVATE c)
    if(MICROKERNEL_USER_LINK_BUILTINS)
        target_link_libraries(${name} PRIVATE "${MICROKERNEL_BUILTINS_LIB}")
    endif()
    add_dependencies(${name} c)
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
        "${boot_name}=$<TARGET_FILE:${name}>")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_DEPS ${name})
endfunction()

# The shared library, dynamic executable, and ld.so stages also build for
# architectures with MICROKERNEL_DYNLOADER_SUPPORTED (arm64).
if(MICROKERNEL_BUILD_USERLAND OR MICROKERNEL_DYNLOADER_SUPPORTED)

function(microkernel_add_user_shared_library name)
    set(boot_name "${name}")
    set(srcs ${ARGN})
    list(GET srcs 0 first_arg)
    if(first_arg STREQUAL "BOOT_NAME")
        list(GET srcs 1 boot_name)
        list(SUBLIST srcs 2 -1 srcs)
    endif()
    set(obj_target "${name}_obj")
    add_library(${obj_target} OBJECT ${srcs})
    set(pic_cflags ${USER_CFLAGS})
    list(REMOVE_ITEM pic_cflags -fno-pic -fno-pie)
    list(APPEND pic_cflags -fPIC)
    target_compile_options(${obj_target} PRIVATE ${pic_cflags})
    target_include_directories(${obj_target} SYSTEM PRIVATE
        ${SYSROOT_DIR}/usr/include
        ${CLANG_RESOURCE_DIR}/include
    )
    add_dependencies(${obj_target} install_headers)
    set(out_so "${CMAKE_CURRENT_BINARY_DIR}/${boot_name}")
    add_custom_command(
        OUTPUT "${out_so}"
        COMMAND ${CMAKE_LINKER}
                -shared
                -soname ${boot_name}
                -z separate-code
                --hash-style=both
                --build-id=none
                ${MICROKERNEL_USER_SO_LINK_FLAGS}
                $<TARGET_OBJECTS:${obj_target}>
                -o "${out_so}"
        DEPENDS ${obj_target} $<TARGET_OBJECTS:${obj_target}>
        COMMENT "Stage 3: linking Ring 3 shared object ${boot_name}"
        VERBATIM
        COMMAND_EXPAND_LISTS
    )
    add_custom_target(${name} ALL DEPENDS "${out_so}")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
        "${boot_name}=${out_so}")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_DEPS ${name})
endfunction()

# Dynamic Ring 3 executables: ET_DYN PIE with PT_INTERP=/boot/ld.so linked
# against the shared libc.so through the user-dyn.ld script. Dynamic executables
# never carry coverage instrumentation: the profile runtime lives in static
# libc.a only.
function(microkernel_add_user_dynamic_executable name)
    set(boot_name "${name}")
    set(srcs ${ARGN})
    list(GET srcs 0 first_arg)
    if(first_arg STREQUAL "BOOT_NAME")
        list(GET srcs 1 boot_name)
        list(SUBLIST srcs 2 -1 srcs)
    endif()
    add_executable(${name} ${srcs})
    set(dyn_cflags ${USER_CFLAGS})
    list(REMOVE_ITEM dyn_cflags -fno-pic -fno-pie)
    list(APPEND dyn_cflags -fPIC)
    target_compile_options(${name} PRIVATE ${dyn_cflags})
    target_include_directories(${name} SYSTEM PRIVATE
        ${SYSROOT_DIR}/usr/include
        ${CLANG_RESOURCE_DIR}/include
    )
    target_link_options(${name} PRIVATE
        -pie
        --dynamic-linker=/boot/ld.so
        --export-dynamic
        -T ${MICROKERNEL_USER_DYN_LINKER_SCRIPT}
        --build-id=none
        ${SYSROOT_DIR}/usr/lib/crt0.o
    )
    if(MICROKERNEL_USER_MAX_PAGE_SIZE)
        target_link_options(${name} PRIVATE
            -zmax-page-size=${MICROKERNEL_USER_MAX_PAGE_SIZE})
    endif()
    set_target_properties(${name} PROPERTIES LINK_DEPENDS
        ${MICROKERNEL_USER_DYN_LINKER_SCRIPT})
    target_link_libraries(${name} PRIVATE ${LIBC_SO_OUT})
    add_dependencies(${name} libcso crt0)
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
        "${boot_name}=$<TARGET_FILE:${name}>")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_DEPS ${name})
endfunction()

#------------------------------------------------------------------------------
# Stage 2: freestanding Ring 3 dynamic linker (ld.so)
#------------------------------------------------------------------------------
set(LDSO_DIR ${CMAKE_SOURCE_DIR}/libc/ldso)
add_library(ldso_obj OBJECT ${LDSO_DIR}/ldso.c)
set(LDSO_CFLAGS ${USER_CFLAGS})
list(REMOVE_ITEM LDSO_CFLAGS -fno-pic -fno-pie)
list(APPEND LDSO_CFLAGS -fPIC -fvisibility=hidden)
target_compile_options(ldso_obj PRIVATE ${LDSO_CFLAGS})
target_include_directories(ldso_obj SYSTEM PRIVATE
    ${SYSROOT_DIR}/usr/include
    ${CLANG_RESOURCE_DIR}/include
)
add_dependencies(ldso_obj install_headers)

set(LDSO_START_O ${CMAKE_BINARY_DIR}/ldso_start.o)
add_custom_command(
    OUTPUT ${LDSO_START_O}
    COMMAND ${CMAKE_C_COMPILER} ${USER_CFLAGS}
            -target ${MICROKERNEL_TARGET_TRIPLE}
            -c ${MICROKERNEL_LDSO_START_SRC} -o ${LDSO_START_O}
    DEPENDS ${MICROKERNEL_LDSO_START_SRC}
    COMMENT "Stage 2: compiling ld.so entry (${MICROKERNEL_ARCH})"
    VERBATIM
)

set(LDSO_OUT ${CMAKE_BINARY_DIR}/ld.so)
add_custom_command(
    OUTPUT ${LDSO_OUT}
    COMMAND ${CMAKE_LINKER} -shared -e _start
            -z separate-code
            --hash-style=both
            --build-id=none
            ${MICROKERNEL_USER_SO_LINK_FLAGS}
            ${LDSO_START_O} $<TARGET_OBJECTS:ldso_obj>
            -o ${LDSO_OUT}
    DEPENDS ${LDSO_START_O} ldso_obj $<TARGET_OBJECTS:ldso_obj>
    COMMENT "Stage 2: linking Ring 3 dynamic linker ld.so"
    VERBATIM
    COMMAND_EXPAND_LISTS
)
add_custom_target(ldso ALL DEPENDS ${LDSO_OUT})
set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
    "ld.so=${LDSO_OUT}")
# /usr/bin/ldd is the ld.so image itself; the bootfs entry "ldd" carries the
# same file so execve("ldd") and execve("/boot/ldd") run the ldd trace mode.
set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
    "ldd=${LDSO_OUT}")
set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_DEPS ldso)

#------------------------------------------------------------------------------
# arm64 EL0 bring-up: the freestanding svc #0 test binary joins the shared
# boot.tar bootfs packing in the userland stage below. The explicit flags keep
# it uninstrumented in coverage builds, and the arm64 boot halts without it.
#------------------------------------------------------------------------------
if(MICROKERNEL_ARCH STREQUAL "arm64")
    add_executable(el0test EXCLUDE_FROM_ALL
        ${CMAKE_SOURCE_DIR}/tests/boot/arch/arm64/test_el0.c
    )
    target_compile_options(el0test PRIVATE
        -ffreestanding
        -nostdlib
        -fno-builtin
        -fno-stack-protector
        -fno-pic
        -fno-pie
        -fno-asynchronous-unwind-tables
        ${MICROKERNEL_USER_ARCH_CFLAGS}
        -Wall
        -Wextra
        -Werror
    )
    target_link_options(el0test PRIVATE
        -nostdlib
        -static
        --no-pie
        --build-id=none
        -e _start
        --image-base=0x400000
        -zmax-page-size=4096
        -zseparate-loadable-segments
    )
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
        "el0test=$<TARGET_FILE:el0test>")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_DEPS el0test)
endif()

if(MICROKERNEL_BUILD_USERLAND)
add_subdirectory(servers/sysproc)
add_subdirectory(servers/pipeserv)
add_subdirectory(servers/vfsserv)
add_subdirectory(servers/ttyserv)
add_subdirectory(servers/sockserv)
add_subdirectory(servers/ipcserv)
add_subdirectory(servers/rtcdrv)
add_subdirectory(servers/usbserv)
add_subdirectory(bin)
# netserv builds on both architectures: x86-64 uses the virtio-net PCI backend
# and arm64 uses the BCM2711 DWC2 usb-net backend. blkdrv builds on both
# architectures: x86-64 uses the virtio-blk PCI backend and arm64 uses the
# BCM2711 EMMC2/SDHCI backend.
add_subdirectory(servers/netserv)
add_subdirectory(servers/blkdrv)
add_subdirectory(tests/ipccli)
add_subdirectory(tests/sigtest)
add_subdirectory(tests/proctest)
add_subdirectory(tests/drvtest)
add_subdirectory(tests/timetest)
add_subdirectory(tests/pthreadtest)
add_subdirectory(tests/forkpipetest)
add_subdirectory(tests/aiotest)
add_subdirectory(tests/canceltest)
add_subdirectory(tests/libctest)
add_subdirectory(tests/heaptest)
add_subdirectory(tests/vfstest)
add_subdirectory(tests/shmtest)
add_subdirectory(tests/ttytest)
add_subdirectory(tests/stdiotest)
add_subdirectory(tests/socktest)
add_subdirectory(tests/shtest)
add_subdirectory(tests/utilstest)
add_subdirectory(tests/jobtest)
add_subdirectory(tests/simdtest)
add_subdirectory(tests/mathtest)
add_subdirectory(tests/usbtest)
add_subdirectory(tests/sshtest)
add_subdirectory(tests/dlsoctest)
add_subdirectory(tests/dynlibctest)
add_subdirectory(tests/lddtest)
add_subdirectory(tests/stresstest)
# The zlib, OpenSSL, tzcode, and tar sysroot port tests run on x86-64 and arm64.
add_subdirectory(tests/zlibtest)
add_subdirectory(tests/openssltest)
add_subdirectory(tests/tztest)
add_subdirectory(tests/tartest)
# The network test runs on both architectures with its server. The blktest and
# ext2test storage tests run on both architectures. smptest runs on both
# architectures: x86-64 boots -smp 2 and the arm64 raspi4b boot starts 4
# Cortex-A72 cores.
add_subdirectory(tests/nettest)
add_subdirectory(tests/blktest)
add_subdirectory(tests/ext2test)
add_subdirectory(tests/smptest)

#------------------------------------------------------------------------------
# boot.tar (ustar archive of Ring 3 servers/apps)
#------------------------------------------------------------------------------
get_property(MICROKERNEL_BOOT_MODULES GLOBAL PROPERTY MICROKERNEL_BOOT_MODULES)
get_property(MICROKERNEL_BOOT_DEPS GLOBAL PROPERTY MICROKERNEL_BOOT_DEPS)
add_custom_command(
    OUTPUT ${CMAKE_BINARY_DIR}/boot.tar
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/mk_boot_tar.py
            --output ${CMAKE_BINARY_DIR}/boot.tar ${MICROKERNEL_BOOT_MODULES}
    DEPENDS ${CMAKE_SOURCE_DIR}/scripts/mk_boot_tar.py ${MICROKERNEL_BOOT_DEPS}
    COMMENT "Stage 3: packing boot.tar (ustar bootfs)"
    VERBATIM
)
add_custom_target(boot_tar ALL DEPENDS ${CMAKE_BINARY_DIR}/boot.tar)
endif() # MICROKERNEL_BUILD_USERLAND (servers, bin, ports, tests, boot.tar)
endif() # MICROKERNEL_BUILD_USERLAND OR MICROKERNEL_DYNLOADER_SUPPORTED

#------------------------------------------------------------------------------
# Stage 4: Ring 0 kernel
#------------------------------------------------------------------------------
set(KERNEL_CFLAGS
    -ffreestanding
    -nostdlib
    -nostdinc
    -fno-builtin
    -fno-stack-protector
    -fno-pic
    -fno-pie
    -fno-asynchronous-unwind-tables
    ${MICROKERNEL_KERNEL_ARCH_CFLAGS}
    -Wall
    -Wextra
    -Werror
    -isystem ${SYSROOT_DIR}/usr/include
)

file(GLOB KERNEL_CORE_SRCS CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/kernel/lib/*.c
    ${CMAKE_SOURCE_DIR}/kernel/arch/${MICROKERNEL_ARCH}/*.c
)
set(KERNEL_PROD_MAIN
    "${CMAKE_SOURCE_DIR}/kernel/arch/${MICROKERNEL_ARCH}/main.c")
list(REMOVE_ITEM KERNEL_CORE_SRCS "${KERNEL_PROD_MAIN}")
if(MICROKERNEL_BUILD_USERLAND)
    file(GLOB KERNEL_CORE_GLOB CONFIGURE_DEPENDS
        ${CMAKE_SOURCE_DIR}/kernel/core/*.c)
    list(APPEND KERNEL_CORE_SRCS ${KERNEL_CORE_GLOB})
else()
    # Kernel-only builds link the portable core modules listed in
    # cmake/arch/<arch>.cmake until the architecture userland port operates.
    list(APPEND KERNEL_CORE_SRCS ${MICROKERNEL_KERNEL_CORE_SRCS})
    if(MICROKERNEL_COVERAGE)
        list(APPEND KERNEL_CORE_SRCS ${CMAKE_SOURCE_DIR}/kernel/core/cov.c)
    endif()
endif()
file(GLOB KERNEL_TEST_SRCS CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/tests/kernel/arch/${MICROKERNEL_ARCH}/*.c
)
if(MICROKERNEL_COVERAGE)
    set(KERNEL_COV_SRCS
        ${KERNEL_CORE_SRCS}
        ${KERNEL_PROD_MAIN}
        ${KERNEL_TEST_SRCS}
    )
    foreach(src IN LISTS KERNEL_COV_SRCS)
        get_filename_component(fname "${src}" NAME)
        if(fname STREQUAL "cov.c")
            if(MICROKERNEL_BUILD_USERLAND)
                set_source_files_properties("${src}" PROPERTIES
                    COMPILE_OPTIONS "-DMICROKERNEL_COVERAGE=1")
            else()
                set_source_files_properties("${src}" PROPERTIES
                    COMPILE_OPTIONS
                    "-DMICROKERNEL_COVERAGE=1;-DMICROKERNEL_COV_KERNEL_ONLY=1")
            endif()
        else()
            set_source_files_properties("${src}" PROPERTIES
                COMPILE_OPTIONS "${COV_INSTR_FLAGS}")
        endif()
    endforeach()
endif()

set(MICROKERNEL_FORMAL_BUILD_DIR "${CMAKE_SOURCE_DIR}/build/formal" CACHE PATH
    "Out-of-source Lean 4 formal build directory")

set(KERNEL_COMMON_INCLUDES
    ${CMAKE_SOURCE_DIR}/kernel
    ${CMAKE_SOURCE_DIR}/kernel/include
    ${CMAKE_SOURCE_DIR}/kernel/arch/${MICROKERNEL_ARCH}
    ${CMAKE_SOURCE_DIR}/libc/include
    ${CMAKE_SOURCE_DIR}/libc/arch/${MICROKERNEL_ARCH}/include
)
set(KERNEL_COMMON_LINK_OPTIONS
    -static
    --no-pie
    -T ${MICROKERNEL_KERNEL_LINKER_SCRIPT}
    --build-id=none
    -z max-page-size=0x1000
)

# Shared unmodified Ring 0 object files linked identically into both production
# kernel.elf and verification kernel-test.elf (ADR_0066).
add_library(kernel_objs OBJECT
    ${KERNEL_CORE_SRCS}
    ${MICROKERNEL_KERNEL_ASM_SRCS}
)
target_compile_options(kernel_objs PRIVATE ${KERNEL_CFLAGS})
target_include_directories(kernel_objs PRIVATE ${KERNEL_COMMON_INCLUDES})
add_dependencies(kernel_objs install_headers)

add_executable(kernel.elf
    $<TARGET_OBJECTS:kernel_objs>
    ${KERNEL_PROD_MAIN}
)
target_compile_options(kernel.elf PRIVATE ${KERNEL_CFLAGS})
target_include_directories(kernel.elf PRIVATE ${KERNEL_COMMON_INCLUDES})
target_link_options(kernel.elf PRIVATE ${KERNEL_COMMON_LINK_OPTIONS})
set_target_properties(kernel.elf PROPERTIES
    LINK_DEPENDS ${MICROKERNEL_KERNEL_LINKER_SCRIPT}
)
add_dependencies(kernel.elf install_headers)
# Kernel-only coverage builds have no Ring 3 stresstest driver, so the arm64
# boot self-test emits the kernel profile and the completion marker itself.
if(MICROKERNEL_COVERAGE AND NOT MICROKERNEL_BUILD_USERLAND)
    target_compile_definitions(kernel.elf PRIVATE MICROKERNEL_COV_KERNEL_ONLY=1)
endif()

add_executable(kernel-test.elf
    $<TARGET_OBJECTS:kernel_objs>
    ${KERNEL_TEST_SRCS}
)
target_compile_options(kernel-test.elf PRIVATE ${KERNEL_CFLAGS})
target_include_directories(kernel-test.elf PRIVATE
    ${KERNEL_COMMON_INCLUDES}
    ${CMAKE_SOURCE_DIR}/tests/kernel/include
    ${MICROKERNEL_FORMAL_BUILD_DIR}/vectors
)
target_link_options(kernel-test.elf PRIVATE ${KERNEL_COMMON_LINK_OPTIONS})
set_target_properties(kernel-test.elf PROPERTIES
    LINK_DEPENDS ${MICROKERNEL_KERNEL_LINKER_SCRIPT}
)
add_dependencies(kernel-test.elf install_headers)

#------------------------------------------------------------------------------
# Stage 4: bootable ISO via grub-mkrescue
#------------------------------------------------------------------------------
if(MICROKERNEL_BUILD_USERLAND AND MICROKERNEL_ARCH STREQUAL "x86-64")
add_custom_target(iso ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/iso/boot/grub
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_SOURCE_DIR}/iso/boot/grub/grub.cfg
            ${CMAKE_BINARY_DIR}/iso/boot/grub/grub.cfg
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_BINARY_DIR}/kernel.elf
            ${CMAKE_BINARY_DIR}/iso/boot/kernel.elf
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_BINARY_DIR}/boot.tar
            ${CMAKE_BINARY_DIR}/iso/boot/boot.tar
    COMMAND grub-mkrescue -o ${CMAKE_BINARY_DIR}/microkernel.iso
            ${CMAKE_BINARY_DIR}/iso
    DEPENDS kernel.elf boot_tar
    COMMENT "Stage 4: building production bootable ISO"
    VERBATIM
)
add_custom_target(iso_test ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory
            ${CMAKE_BINARY_DIR}/iso-test/boot/grub
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_SOURCE_DIR}/iso/boot/grub/grub.cfg
            ${CMAKE_BINARY_DIR}/iso-test/boot/grub/grub.cfg
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_BINARY_DIR}/kernel-test.elf
            ${CMAKE_BINARY_DIR}/iso-test/boot/kernel.elf
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_BINARY_DIR}/boot.tar
            ${CMAKE_BINARY_DIR}/iso-test/boot/boot.tar
    COMMAND grub-mkrescue -o ${CMAKE_BINARY_DIR}/microkernel-test.iso
            ${CMAKE_BINARY_DIR}/iso-test
    DEPENDS kernel-test.elf boot_tar
    COMMENT "Stage 4: building Ring 0 verification bootable ISO"
    VERBATIM
)
endif() # MICROKERNEL_BUILD_USERLAND AND x86-64

#------------------------------------------------------------------------------
# Documentation, traceability, and CTest registration
#------------------------------------------------------------------------------
enable_testing()
if(MICROKERNEL_BUILD_DOCS AND NOT MICROKERNEL_COVERAGE)
    add_subdirectory(docs)
endif()

if(MICROKERNEL_BUILD_USERLAND)

add_test(
    NAME posix.headers
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/posix/test_headers.py"
        --cc "${CMAKE_C_COMPILER}"
        --target "${MICROKERNEL_TARGET_TRIPLE}"
        --clang-include "${CLANG_RESOURCE_DIR}/include"
        --sysroot "${SYSROOT_DIR}/usr/include"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    posix.headers
    PROPERTIES LABELS "posix;libc"
)

add_test(
    NAME posix.symbol_diff
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/posix/test_symbol_diff.py"
        --cc "${CMAKE_C_COMPILER}"
        --target "${MICROKERNEL_TARGET_TRIPLE}"
        --clang-include "${CLANG_RESOURCE_DIR}/include"
        --sysroot "${SYSROOT_DIR}/usr/include"
        --nm "${CMAKE_NM}"
        --libc "${SYSROOT_DIR}/usr/lib/libc.a"
        --manifest "${CMAKE_SOURCE_DIR}/tests/posix/issue8-manifest.tsv"
        --bin-cmake "${CMAKE_SOURCE_DIR}/bin/CMakeLists.txt"
        --boot-tar "${CMAKE_BINARY_DIR}/boot.tar"
        --report "${CMAKE_BINARY_DIR}/posix-symbol-diff.txt"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    posix.symbol_diff
    PROPERTIES LABELS "posix;libc"
)

add_test(
    NAME posix.async_signal_safe
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/posix/test_async_signal_safe.py"
        --objdump "${CMAKE_OBJDUMP}"
        --libc "${SYSROOT_DIR}/usr/lib/libc.a"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    posix.async_signal_safe
    PROPERTIES LABELS "posix;sig"
)

add_test(
    NAME posix.cancellation
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/posix/test_cancellation.py"
        --objdump "${CMAKE_OBJDUMP}"
        --libc "${SYSROOT_DIR}/usr/lib/libc.a"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    posix.cancellation
    PROPERTIES LABELS "posix;libc"
)
endif() # MICROKERNEL_BUILD_USERLAND

if(MICROKERNEL_BUILD_HOST_TESTS AND NOT MICROKERNEL_COVERAGE)
add_test(
    NAME coverage.unit
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/coverage/test_generate_report.py"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    coverage.unit
    PROPERTIES LABELS "docs;coverage"
)

add_test(
    NAME arch.microkernel_boundary
    COMMAND
        "${Python3_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tests/arch/test_microkernel_boundary.py"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    arch.microkernel_boundary
    PROPERTIES LABELS "arch;docs"
)

#------------------------------------------------------------------------------
# Helper for host-side C unit tests. Because the top-level toolchain targets
# freestanding ELF with a bare ld.lld rule, host tests invoke clang directly for
# x86_64-pc-linux-gnu and can also run an arm64 freestanding syntax check.
#------------------------------------------------------------------------------
function(microkernel_add_host_test name)
    cmake_parse_arguments(HT "" "TEST_NAME"
        "SOURCES;INCLUDES;DEPENDS;ARM64_SYNTAX_SRCS;LABELS" ${ARGN})
    set(out_bin "${CMAKE_BINARY_DIR}/${name}.bin")
    set(inc_flags "")
    foreach(inc IN LISTS HT_INCLUDES)
        list(APPEND inc_flags "-I${inc}")
    endforeach()
    set(syntax_cmd "")
    if(HT_ARM64_SYNTAX_SRCS)
        set(syntax_cmd
            COMMAND ${CMAKE_C_COMPILER} -target aarch64-unknown-none-elf
                    -ffreestanding -nostdinc
                    -isystem ${CLANG_RESOURCE_DIR}/include
                    -Wall -Wextra -Werror -fsyntax-only
                    ${inc_flags} ${HT_ARM64_SYNTAX_SRCS})
    endif()
    add_custom_command(
        OUTPUT "${out_bin}"
        ${syntax_cmd}
        COMMAND ${CMAKE_C_COMPILER} -target x86_64-pc-linux-gnu -O2
                -Wall -Wextra -Werror ${inc_flags} ${HT_SOURCES} -o "${out_bin}"
        DEPENDS ${HT_SOURCES} ${HT_DEPENDS}
        COMMENT "Building host-side unit test ${name}"
        VERBATIM
    )
    add_custom_target(${name} ALL DEPENDS "${out_bin}")
    if(NOT HT_TEST_NAME)
        set(HT_TEST_NAME "${name}")
    endif()
    add_test(NAME "${HT_TEST_NAME}" COMMAND "${out_bin}")
    if(HT_LABELS)
        set_tests_properties("${HT_TEST_NAME}" PROPERTIES LABELS "${HT_LABELS}")
    endif()
endfunction()

microkernel_add_host_test(usb_host_test
    TEST_NAME usb.host
    INCLUDES "${CMAKE_SOURCE_DIR}/servers/usbserv"
    SOURCES
        "${CMAKE_SOURCE_DIR}/tests/usbtest/test_usb.c"
        "${CMAKE_SOURCE_DIR}/servers/usbserv/usb_ch9.c"
        "${CMAKE_SOURCE_DIR}/servers/usbserv/usb_cdc.c"
        "${CMAKE_SOURCE_DIR}/servers/usbserv/usb_ring.c"
        "${CMAKE_SOURCE_DIR}/servers/usbserv/dwc2.c"
    ARM64_SYNTAX_SRCS
        "${CMAKE_SOURCE_DIR}/servers/usbserv/usb_ch9.c"
        "${CMAKE_SOURCE_DIR}/servers/usbserv/usb_cdc.c"
        "${CMAKE_SOURCE_DIR}/servers/usbserv/usb_ring.c"
        "${CMAKE_SOURCE_DIR}/servers/usbserv/dwc2.c"
    DEPENDS
        "${CMAKE_SOURCE_DIR}/servers/usbserv/dwc2.h"
        "${CMAKE_SOURCE_DIR}/servers/usbserv/dwc2_regs.h"
        "${CMAKE_SOURCE_DIR}/servers/usbserv/usb.h"
    LABELS "usb"
)
add_test(
    NAME hil.runner
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/hil/test_hil.py"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
set_tests_properties(
    hil.runner
    PROPERTIES LABELS "hil"
)
endif() # MICROKERNEL_BUILD_HOST_TESTS AND NOT MICROKERNEL_COVERAGE

if(MICROKERNEL_ARCH STREQUAL "x86-64" AND MICROKERNEL_BUILD_USERLAND
   AND NOT MICROKERNEL_COVERAGE)
    add_test(
        NAME boot.x86_64_v3
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_x86_64_v3.py"
            --iso "${CMAKE_BINARY_DIR}/microkernel.iso"
            --kernel "${CMAKE_BINARY_DIR}/kernel.elf"
            --libc "${SYSROOT_DIR}/usr/lib/libc.a"
            --simdtest "$<TARGET_FILE:simdtest>"
            --objdump "${CMAKE_OBJDUMP}"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        boot.x86_64_v3
        PROPERTIES LABELS "boot;arch"
    )
    add_test(
        NAME ipc.blk_persist
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_blk_persist.py"
            --iso "${CMAKE_BINARY_DIR}/microkernel.iso"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.blk_persist
        PROPERTIES LABELS "ipc;blk"
    )
    add_test(
        NAME ipc.vfs_persist
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_ext2_persist.py"
            --iso "${CMAKE_BINARY_DIR}/microkernel.iso"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.vfs_persist
        PROPERTIES LABELS "ipc;vfs"
    )
    add_test(
        NAME proc.smp_cores
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_smp_cores.py"
            --iso "${CMAKE_BINARY_DIR}/microkernel.iso"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        proc.smp_cores
        PROPERTIES LABELS "proc;smp"
    )
    add_test(
        NAME ipc.net_hostfwd
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_net_hostfwd.py"
            --build-dir "${CMAKE_BINARY_DIR}"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.net_hostfwd
        PROPERTIES LABELS "ipc;net"
    )
    add_test(
        NAME ipc.sshd_e2e
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_sshd_e2e.py"
            --build-dir "${CMAKE_BINARY_DIR}"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.sshd_e2e
        PROPERTIES LABELS "ipc;net;ssh"
    )
endif()

if(MICROKERNEL_BUILD_OPENSSH AND MICROKERNEL_BUILD_USERLAND
   AND NOT MICROKERNEL_COVERAGE)
    add_test(
        NAME ipc.openssh_abi
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_openssh.py"
            --sysroot "${SYSROOT_DIR}"
            --boot-tar "${CMAKE_BINARY_DIR}/boot.tar"
            --elf-machine "${MICROKERNEL_ELF_MACHINE_NAME}"
            --readelf llvm-readelf
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.openssh_abi
        PROPERTIES LABELS "ipc;ssh"
    )
endif()

if(MICROKERNEL_ARCH STREQUAL "arm64" AND MICROKERNEL_BUILD_USERLAND
   AND MICROKERNEL_BUILD_OPENSSH AND NOT MICROKERNEL_COVERAGE)
    add_test(
        NAME ipc.sshd_e2e_arm64
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_sshd_e2e.py"
            --build-dir "${CMAKE_BINARY_DIR}"
            --arch arm64
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.sshd_e2e_arm64
        PROPERTIES LABELS "ipc;net;ssh" TIMEOUT 1200
    )
endif()

if(MICROKERNEL_BUILD_ZLIB AND MICROKERNEL_BUILD_USERLAND
   AND NOT MICROKERNEL_COVERAGE)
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

if(MICROKERNEL_BUILD_OPENSSL AND MICROKERNEL_BUILD_USERLAND
   AND NOT MICROKERNEL_COVERAGE)
    add_test(
        NAME libc.openssl
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_openssl.py"
            --sysroot "${SYSROOT_DIR}"
            --boot-tar "${CMAKE_BINARY_DIR}/boot.tar"
            --elf-machine "${MICROKERNEL_ELF_MACHINE_NAME}"
            --readelf llvm-readelf
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        libc.openssl
        PROPERTIES LABELS "libc"
    )
endif()

if(MICROKERNEL_BUILD_TZCODE AND MICROKERNEL_BUILD_USERLAND
   AND NOT MICROKERNEL_COVERAGE)
    add_test(
        NAME libc.tzcode
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_tzcode.py"
            --sysroot "${SYSROOT_DIR}"
            --boot-tar "${CMAKE_BINARY_DIR}/boot.tar"
            --elf-machine "${MICROKERNEL_ELF_MACHINE_NAME}"
            --readelf llvm-readelf
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        libc.tzcode
        PROPERTIES LABELS "libc"
    )
endif()

if(MICROKERNEL_BUILD_TAR AND MICROKERNEL_BUILD_USERLAND
   AND NOT MICROKERNEL_COVERAGE)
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

if(MICROKERNEL_ARCH STREQUAL "arm64" AND MICROKERNEL_BUILD_USERLAND
   AND NOT MICROKERNEL_COVERAGE)
    add_test(
        NAME ipc.net_hostfwd_arm64
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_net_hostfwd_arm64.py"
            --build-dir "${CMAKE_BINARY_DIR}"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.net_hostfwd_arm64
        PROPERTIES LABELS "ipc;net" TIMEOUT 600
    )
endif()

if(MICROKERNEL_ARCH STREQUAL "arm64" AND MICROKERNEL_BUILD_USERLAND
   AND NOT MICROKERNEL_COVERAGE)
    add_test(
        NAME boot.arm64
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_arm64_boot.py"
            --kernel "${CMAKE_BINARY_DIR}/kernel-test.elf"
            --qemu qemu-system-aarch64
            --timeout 1400
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        boot.arm64
        PROPERTIES LABELS "boot;arch" TIMEOUT 1500
    )
    add_test(
        NAME proc.smp_cores
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_arm64_boot.py"
            --kernel "${CMAKE_BINARY_DIR}/kernel.elf"
            --qemu qemu-system-aarch64
            --timeout 360
            --expect
            "\\[microkernel\\] Microkernel \\(arm64, ARM64\\) booting"
            --expect "\\[OK\\] arm64 PM watchdog armed"
            --expect
            "\\[sched\\] 256-level SMP bitmap scheduler ready \\(fpu=528"
            --expect "\\[OK\\] SMP online: 4 CPUs ready"
            --expect "\\[OK\\] SMP SysStats reports 4 online CPUs"
            --expect "\\[OK\\] SMP multi-core atomic ping-pong"
            --expect "\\[OK\\] SMP concurrent futex, mutex, condvar, and sem"
            --expect "\\[OK\\] SMP concurrent PMM, VMM, TLB shootdown, and COW"
            --expect "\\[OK\\] SMP concurrent IPC and XSAVE/FMA isolation"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        proc.smp_cores
        PROPERTIES LABELS "proc;smp" TIMEOUT 420
    )
    add_test(
        NAME ipc.blk_persist
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_blk_persist.py"
            --arch arm64
            --kernel "${CMAKE_BINARY_DIR}/kernel.elf"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.blk_persist
        PROPERTIES LABELS "ipc;blk" TIMEOUT 1200
    )
    add_test(
        NAME ipc.vfs_persist
        COMMAND
            "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/boot/test_ext2_persist.py"
            --arch arm64
            --kernel "${CMAKE_BINARY_DIR}/kernel.elf"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
    set_tests_properties(
        ipc.vfs_persist
        PROPERTIES LABELS "ipc;vfs" TIMEOUT 1200
    )
endif()
