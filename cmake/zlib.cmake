##
# @file     zlib.cmake
# @brief    Download and cross-compile zlib into the Ring 3 sysroot
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

# need:: COMP_LIBC_0029 COMP_LIBC_0033

option(MICROKERNEL_BUILD_ZLIB
    "Download and cross-compile zlib into the Ring 3 sysroot" ON)

if(MICROKERNEL_BUILD_ZLIB)
    include(FetchContent)

    set(MICROKERNEL_ZLIB_VERSION "1.3.1")
    string(CONCAT MICROKERNEL_ZLIB_DEFAULT_URL
        "https://github.com/madler/zlib/releases/download/"
        "v${MICROKERNEL_ZLIB_VERSION}/zlib-${MICROKERNEL_ZLIB_VERSION}.tar.gz")
    set(MICROKERNEL_ZLIB_URL
        "${MICROKERNEL_ZLIB_DEFAULT_URL}"
        CACHE STRING "zlib release archive URL")
    string(CONCAT MICROKERNEL_ZLIB_DEFAULT_SHA256
        "9a93b2b7dfdac77ceba5a558a580e746"
        "67dd6fede4585b91eefb60f03b72df23")
    set(MICROKERNEL_ZLIB_SHA256
        "${MICROKERNEL_ZLIB_DEFAULT_SHA256}"
        CACHE STRING "zlib release archive SHA-256")

    FetchContent_Declare(
        zlib
        URL "${MICROKERNEL_ZLIB_URL}"
        URL_HASH "SHA256=${MICROKERNEL_ZLIB_SHA256}"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_GetProperties(zlib)
    if(NOT zlib_POPULATED)
        FetchContent_Populate(zlib)
    endif()

    set(ZLIB_SRC "${zlib_SOURCE_DIR}")
    set(ZLIB_GEN "${CMAKE_BINARY_DIR}/zlib")
    file(MAKE_DIRECTORY "${ZLIB_GEN}")

    set(Z_PREFIX OFF)
    set(Z_HAVE_UNISTD_H ON)
    configure_file(
        "${ZLIB_SRC}/zconf.h.cmakein"
        "${ZLIB_GEN}/zconf.h"
        @ONLY
    )

    add_custom_target(install_zlib_headers
        COMMAND ${CMAKE_COMMAND} -E make_directory ${SYSROOT_DIR}/usr/include
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${ZLIB_SRC}/zlib.h" "${SYSROOT_DIR}/usr/include/zlib.h"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${ZLIB_GEN}/zconf.h" "${SYSROOT_DIR}/usr/include/zconf.h"
        DEPENDS install_headers "${ZLIB_SRC}/zlib.h" "${ZLIB_GEN}/zconf.h"
        COMMENT "Stage 2: installing zlib headers into sysroot"
    )

    set(ZLIB_CFLAGS
        -ffreestanding
        -nostdlib
        -nostdinc
        -fno-builtin
        -fno-stack-protector
        -fno-pic
        -fno-pie
        -fno-asynchronous-unwind-tables
        ${MICROKERNEL_USER_ARCH_CFLAGS}
        -std=gnu17
        -w
        -D_GNU_SOURCE
        -D_DEFAULT_SOURCE
        -DHAVE_UNISTD_H=1
        -DHAVE_STDARG_H=1
        -DZ_HAVE_UNISTD_H=1
        -D_LARGEFILE64_SOURCE=0
    )

    set(ZLIB_SRCS
        adler32.c
        compress.c
        crc32.c
        deflate.c
        gzclose.c
        gzlib.c
        gzread.c
        gzwrite.c
        infback.c
        inffast.c
        inflate.c
        inftrees.c
        trees.c
        uncompr.c
        zutil.c
    )
    list(TRANSFORM ZLIB_SRCS PREPEND "${ZLIB_SRC}/")

    add_library(z STATIC ${ZLIB_SRCS})
    target_compile_options(z PRIVATE ${ZLIB_CFLAGS})
    target_include_directories(z SYSTEM PRIVATE
        "${ZLIB_GEN}"
        "${ZLIB_SRC}"
        "${SYSROOT_DIR}/usr/include"
        "${CLANG_RESOURCE_DIR}/include"
    )
    set_target_properties(z PROPERTIES
        ARCHIVE_OUTPUT_NAME "z"
        ARCHIVE_OUTPUT_DIRECTORY ${SYSROOT_DIR}/usr/lib
        SUFFIX ".a.${MICROKERNEL_ZLIB_VERSION}"
    )
    string(REPLACE "." ";" _z_ver "${MICROKERNEL_ZLIB_VERSION}")
    list(GET _z_ver 0 _z_maj)
    list(GET _z_ver 1 _z_min)
    set(_z_a_full "libz.a.${MICROKERNEL_ZLIB_VERSION}")
    set(_z_a_minor "libz.a.${_z_maj}.${_z_min}")
    set(_z_a_major "libz.a.${_z_maj}")
    add_custom_command(TARGET z POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E rm -f
                "${SYSROOT_DIR}/usr/lib/${_z_a_minor}"
                "${SYSROOT_DIR}/usr/lib/${_z_a_major}"
                "${SYSROOT_DIR}/usr/lib/libz.a"
        COMMAND ${CMAKE_COMMAND} -E create_symlink "${_z_a_full}"
                "${SYSROOT_DIR}/usr/lib/${_z_a_minor}"
        COMMAND ${CMAKE_COMMAND} -E create_symlink "${_z_a_minor}"
                "${SYSROOT_DIR}/usr/lib/${_z_a_major}"
        COMMAND ${CMAKE_COMMAND} -E create_symlink "${_z_a_major}"
                "${SYSROOT_DIR}/usr/lib/libz.a"
        COMMENT "Stage 2: creating versioned libz.a symlink chain"
        VERBATIM
    )
    target_link_libraries(z INTERFACE c)
    add_dependencies(z install_zlib_headers c)

    #--------------------------------------------------------------------------
    # Shared libz.so.1.3.1 (-fPIC, SONAME libz.so.1) beside static libz.a.
    #--------------------------------------------------------------------------
    set(ZLIB_SO_OUT "${CMAKE_BINARY_DIR}/libz.so.${MICROKERNEL_ZLIB_VERSION}")
    add_library(z_pic OBJECT ${ZLIB_SRCS})
    set(ZLIB_SO_CFLAGS ${ZLIB_CFLAGS})
    list(REMOVE_ITEM ZLIB_SO_CFLAGS -fno-pic -fno-pie)
    list(APPEND ZLIB_SO_CFLAGS -fPIC)
    target_compile_options(z_pic PRIVATE ${ZLIB_SO_CFLAGS})
    target_include_directories(z_pic SYSTEM PRIVATE
        "${ZLIB_GEN}"
        "${ZLIB_SRC}"
        "${SYSROOT_DIR}/usr/include"
        "${CLANG_RESOURCE_DIR}/include"
    )
    add_dependencies(z_pic install_zlib_headers)

    add_custom_command(
        OUTPUT ${ZLIB_SO_OUT}
        COMMAND ${CMAKE_LINKER} -shared -soname libz.so.1
                -z separate-code
                --hash-style=both
                --build-id=none
                ${MICROKERNEL_USER_SO_LINK_FLAGS}
                $<TARGET_OBJECTS:z_pic>
                ${LIBC_SO_OUT}
                -o ${ZLIB_SO_OUT}
        DEPENDS z_pic libcso
        COMMENT "Stage 2: linking shared libz.so.1"
        VERBATIM
        COMMAND_EXPAND_LISTS
    )
    microkernel_create_versioned_lib_symlinks(
        "${CMAKE_BINARY_DIR}" "libz.so" "${MICROKERNEL_ZLIB_VERSION}"
        _zlib_build_links
    )
    add_custom_target(zlibso ALL DEPENDS ${ZLIB_SO_OUT} ${_zlib_build_links})
    set(_zlib_sys_so
        "${SYSROOT_DIR}/usr/lib/libz.so.${MICROKERNEL_ZLIB_VERSION}"
    )
    add_custom_command(
        OUTPUT "${_zlib_sys_so}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${SYSROOT_DIR}/usr/lib"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${ZLIB_SO_OUT} "${_zlib_sys_so}"
        DEPENDS ${ZLIB_SO_OUT}
        COMMENT "Stage 2: installing libz.so.${MICROKERNEL_ZLIB_VERSION}"
        VERBATIM
    )
    microkernel_create_versioned_lib_symlinks(
        "${SYSROOT_DIR}/usr/lib" "libz.so" "${MICROKERNEL_ZLIB_VERSION}"
        _zlib_sys_links
    )
    add_custom_target(zlibso_install
        DEPENDS "${_zlib_sys_so}" ${_zlib_sys_links}
    )
    add_dependencies(zlibso z zlibso_install)
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
        "libz.so.${_z_maj}=${ZLIB_SO_OUT}")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_DEPS zlibso)
endif()
