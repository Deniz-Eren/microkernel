##
# @file     CMakeLists.txt
# @brief    Stage 1 headers and Stage 2 libc.a, crt0.o, libc.so, and ld.so
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

#------------------------------------------------------------------------------
# Stage 1: install public UAPI and libc headers into the sysroot (ADR_0067).
# Clang freestanding compiler headers stay out of the sysroot and are passed
# explicitly via -isystem at compile time so the SDK stays compiler-neutral.
#------------------------------------------------------------------------------
file(GLOB_RECURSE PUBLIC_HEADERS CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/include/sys/*.h
    ${CMAKE_SOURCE_DIR}/include/arch/${MICROKERNEL_ARCH}/sys/arch/*.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/*.h
    ${CMAKE_CURRENT_SOURCE_DIR}/arch/${MICROKERNEL_ARCH}/include/*.h
)
add_custom_target(install_headers
    COMMAND ${CMAKE_COMMAND} -E make_directory ${SYSROOT_DIR}/usr/include/sys
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/include/sys ${SYSROOT_DIR}/usr/include/sys
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/include/arch/${MICROKERNEL_ARCH}/sys
            ${SYSROOT_DIR}/usr/include/sys
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/include ${SYSROOT_DIR}/usr/include
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/arch/${MICROKERNEL_ARCH}/include
            ${SYSROOT_DIR}/usr/include
    DEPENDS ${PUBLIC_HEADERS}
    COMMENT "Stage 1: installing ${MICROKERNEL_ARCH} UAPI and libc headers"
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
        SUFFIX ".a.${PROJECT_VERSION}"
    )
    set(_libc_a_full "libc.a.${PROJECT_VERSION}")
    set(_libc_a_minor
        "libc.a.${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")
    set(_libc_a_major "libc.a.${PROJECT_VERSION_MAJOR}")
    add_custom_command(TARGET c POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E rm -f
                "${SYSROOT_DIR}/usr/lib/${_libc_a_minor}"
                "${SYSROOT_DIR}/usr/lib/${_libc_a_major}"
                "${SYSROOT_DIR}/usr/lib/libc.a"
        COMMAND ${CMAKE_COMMAND} -E create_symlink "${_libc_a_full}"
                "${SYSROOT_DIR}/usr/lib/${_libc_a_minor}"
        COMMAND ${CMAKE_COMMAND} -E create_symlink "${_libc_a_minor}"
                "${SYSROOT_DIR}/usr/lib/${_libc_a_major}"
        COMMAND ${CMAKE_COMMAND} -E create_symlink "${_libc_a_major}"
                "${SYSROOT_DIR}/usr/lib/libc.a"
        COMMENT "Stage 2: creating versioned libc.a symlink chain"
        VERBATIM
    )
    add_dependencies(c install_headers)

    add_custom_command(
        OUTPUT ${SYSROOT_DIR}/usr/lib/crt0.o
        COMMAND ${CMAKE_COMMAND} -E make_directory ${SYSROOT_DIR}/usr/lib
        COMMAND ${CMAKE_C_COMPILER} ${USER_CFLAGS}
                -target ${MICROKERNEL_TARGET_TRIPLE}
                -isystem ${SYSROOT_DIR}/usr/include
                -isystem ${CLANG_RESOURCE_DIR}/include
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
        COMMAND ${CMAKE_LINKER} -shared -soname ${LIBC_SONAME}
                -z separate-code
                --hash-style=both
                --build-id=none
                ${MICROKERNEL_USER_SO_LINK_FLAGS}
                $<TARGET_OBJECTS:libcso_obj>
                ${MICROKERNEL_BUILTINS_LIB}
                -o ${LIBC_SO_OUT}
        DEPENDS libcso_obj $<TARGET_OBJECTS:libcso_obj>
        COMMENT "Stage 2: linking shared libc.so.${PROJECT_VERSION}"
        VERBATIM
        COMMAND_EXPAND_LISTS
    )
    microkernel_create_versioned_lib_symlinks(
        "${CMAKE_BINARY_DIR}" "libc.so" "${PROJECT_VERSION}" _libc_build_links
    )
    add_custom_target(libcso ALL DEPENDS ${LIBC_SO_OUT} ${_libc_build_links})
    set(_libc_sys_so "${SYSROOT_DIR}/usr/lib/libc.so.${PROJECT_VERSION}")
    add_custom_command(
        OUTPUT "${_libc_sys_so}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${SYSROOT_DIR}/usr/lib"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${LIBC_SO_OUT} "${_libc_sys_so}"
        DEPENDS ${LIBC_SO_OUT}
        COMMENT "Stage 2: installing libc.so.${PROJECT_VERSION} into sysroot"
        VERBATIM
    )
    microkernel_create_versioned_lib_symlinks(
        "${SYSROOT_DIR}/usr/lib" "libc.so" "${PROJECT_VERSION}" _libc_sys_links
    )
    add_custom_target(libcso_install
        DEPENDS "${_libc_sys_so}" ${_libc_sys_links}
    )
    add_dependencies(libcso libcso_install)
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
        "${LIBC_SONAME}=${LIBC_SO_OUT}")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_DEPS libcso)

    add_subdirectory(ldso)
endif()
