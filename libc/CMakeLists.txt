##
# @file     CMakeLists.txt
# @brief    Stage 1 headers and Stage 2 libc.a, crt0.o, libc.so, and ld.so
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

#------------------------------------------------------------------------------
# Stage 1: install public headers into the sysroot
#------------------------------------------------------------------------------
file(GLOB_RECURSE PUBLIC_HEADERS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/include/*.h
    ${CMAKE_CURRENT_SOURCE_DIR}/arch/${MICROKERNEL_ARCH}/include/*.h
)
# Freestanding compiler headers (stdint.h, stddef.h, stdarg.h, ...) are vendored
# into the sysroot so every component compiles against it uniformly.
add_custom_target(install_headers
    COMMAND ${CMAKE_COMMAND} -E make_directory ${SYSROOT_DIR}/usr/include
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CLANG_RESOURCE_DIR}/include ${SYSROOT_DIR}/usr/include
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/include ${SYSROOT_DIR}/usr/include
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/arch/${MICROKERNEL_ARCH}/include
            ${SYSROOT_DIR}/usr/include
    DEPENDS ${PUBLIC_HEADERS}
    COMMENT "Stage 1: installing ${MICROKERNEL_ARCH} headers into sysroot"
)

#------------------------------------------------------------------------------
# Stage 2: cross-compile static libc.a + crt0.o against the sysroot
#------------------------------------------------------------------------------
if(MICROKERNEL_BUILD_USERLAND OR MICROKERNEL_STATIC_LIBC_SUPPORTED)
    file(GLOB LIBC_SRCS CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c
        ${CMAKE_CURRENT_SOURCE_DIR}/arch/${MICROKERNEL_ARCH}/*.c
    )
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
endif()

#------------------------------------------------------------------------------
# Stage 2: shared libc.so (-fPIC) and freestanding dynamic linker (/boot/ld.so)
#------------------------------------------------------------------------------
if(MICROKERNEL_BUILD_USERLAND OR MICROKERNEL_DYNLOADER_SUPPORTED)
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

    add_subdirectory(ldso)
endif()
