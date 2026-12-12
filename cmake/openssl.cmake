##
# @file     openssl.cmake
# @brief    Download and cross-compile OpenSSL into the Ring 3 sysroot
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

# need:: COMP_LIBC_0030 COMP_LIBC_0034

option(MICROKERNEL_BUILD_OPENSSL
    "Download and cross-compile OpenSSL into the Ring 3 sysroot" ON)

if(MICROKERNEL_BUILD_OPENSSL)
    include(FetchContent)

    set(MICROKERNEL_OPENSSL_VERSION "3.0.15")
    string(CONCAT MICROKERNEL_OPENSSL_DEFAULT_URL
        "https://github.com/openssl/openssl/releases/download/"
        "openssl-${MICROKERNEL_OPENSSL_VERSION}/"
        "openssl-${MICROKERNEL_OPENSSL_VERSION}.tar.gz")
    set(MICROKERNEL_OPENSSL_URL
        "${MICROKERNEL_OPENSSL_DEFAULT_URL}"
        CACHE STRING "OpenSSL release archive URL")
    string(CONCAT MICROKERNEL_OPENSSL_DEFAULT_SHA256
        "23c666d0edf20f14249b3d8f0368acae"
        "e9ab585b09e1de82107c66e1f3ec9533")
    set(MICROKERNEL_OPENSSL_SHA256
        "${MICROKERNEL_OPENSSL_DEFAULT_SHA256}"
        CACHE STRING "OpenSSL release archive SHA-256")

    FetchContent_Declare(
        openssl
        URL "${MICROKERNEL_OPENSSL_URL}"
        URL_HASH "SHA256=${MICROKERNEL_OPENSSL_SHA256}"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_GetProperties(openssl)
    if(NOT openssl_POPULATED)
        FetchContent_Populate(openssl)
    endif()

    if(MICROKERNEL_ARCH STREQUAL "arm64")
        set(OPENSSL_CONF_TARGET "microkernel-aarch64")
        set(OPENSSL_CONF_TARGET_PIC "microkernel-aarch64-pic")
        set(OPENSSL_CLANG_TRIPLE "aarch64-unknown-none-elf")
        set(OPENSSL_CLANG_ARCH_FLAGS "-march=armv8-a")
    else()
        set(OPENSSL_CONF_TARGET "microkernel-x86_64")
        set(OPENSSL_CONF_TARGET_PIC "microkernel-x86_64-pic")
        set(OPENSSL_CLANG_TRIPLE "x86_64-unknown-none-elf")
        set(OPENSSL_CLANG_ARCH_FLAGS "-march=x86-64-v3 -mno-red-zone")
    endif()

    set(OPENSSL_SRC "${openssl_SOURCE_DIR}")
    set(OPENSSL_BLD "${CMAKE_BINARY_DIR}/openssl-build")
    set(OPENSSL_PIC_BLD "${OPENSSL_BLD}/pic")
    set(OPENSSL_TARGET_CONF "${CMAKE_SOURCE_DIR}/cmake/openssl_target.conf")
    set(OPENSSL_COMPAT_DIR "${CMAKE_SOURCE_DIR}/cmake/openssl_compat")
    set(OPENSSL_BUILD_SCRIPT "${CMAKE_SOURCE_DIR}/cmake/build_openssl.sh")
    string(REPLACE "." ";" _ossl_ver "${MICROKERNEL_OPENSSL_VERSION}")
    list(GET _ossl_ver 0 _ossl_maj)
    set(OPENSSL_LIBCRYPTO
        "${SYSROOT_DIR}/usr/lib/libcrypto.a.${MICROKERNEL_OPENSSL_VERSION}"
    )
    set(OPENSSL_LIBSSL
        "${SYSROOT_DIR}/usr/lib/libssl.a.${MICROKERNEL_OPENSSL_VERSION}"
    )
    set(OPENSSL_LIBCRYPTO_PIC "${OPENSSL_PIC_BLD}/libcrypto.a")
    set(OPENSSL_LIBSSL_PIC "${OPENSSL_PIC_BLD}/libssl.a")
    set(OPENSSL_LIBCRYPTO_SO
        "${OPENSSL_BLD}/libcrypto.so.${MICROKERNEL_OPENSSL_VERSION}"
    )
    set(OPENSSL_LIBSSL_SO
        "${OPENSSL_BLD}/libssl.so.${MICROKERNEL_OPENSSL_VERSION}"
    )
    set(OPENSSL_HDR_STAMP "${OPENSSL_BLD}/install.stamp")

    add_custom_command(
        OUTPUT "${OPENSSL_LIBCRYPTO}" "${OPENSSL_LIBSSL}" "${OPENSSL_HDR_STAMP}"
        COMMAND bash "${OPENSSL_BUILD_SCRIPT}"
                "${OPENSSL_SRC}"
                "${OPENSSL_BLD}"
                "${OPENSSL_TARGET_CONF}"
                "${OPENSSL_COMPAT_DIR}"
                "${SYSROOT_DIR}"
                "${CLANG_RESOURCE_DIR}"
                "${OPENSSL_HDR_STAMP}"
                "${OPENSSL_CONF_TARGET}"
                "${OPENSSL_CONF_TARGET_PIC}"
                "${OPENSSL_CLANG_TRIPLE}"
                "${OPENSSL_CLANG_ARCH_FLAGS}"
                "${MICROKERNEL_OPENSSL_VERSION}"
        DEPENDS install_headers
                "${OPENSSL_TARGET_CONF}"
                "${OPENSSL_BUILD_SCRIPT}"
                "${OPENSSL_COMPAT_DIR}/memory.h"
                "${OPENSSL_COMPAT_DIR}/microkernel_compat.c"
        COMMENT "Stage 2: building OpenSSL ${MICROKERNEL_OPENSSL_VERSION}"
        VERBATIM
    )

    microkernel_create_versioned_lib_symlinks(
        "${SYSROOT_DIR}/usr/lib" "libcrypto.a" "${MICROKERNEL_OPENSSL_VERSION}"
        _ossl_crypto_a_links
    )
    microkernel_create_versioned_lib_symlinks(
        "${SYSROOT_DIR}/usr/lib" "libssl.a" "${MICROKERNEL_OPENSSL_VERSION}"
        _ossl_ssl_a_links
    )
    add_custom_target(openssl_sysroot ALL
        DEPENDS "${OPENSSL_LIBCRYPTO}" "${OPENSSL_LIBSSL}"
                ${_ossl_crypto_a_links} ${_ossl_ssl_a_links}
                "${OPENSSL_HDR_STAMP}"
    )

    #--------------------------------------------------------------------------
    # Shared libcrypto.so.3 and libssl.so.3 (-fPIC) beside the static archives.
    # Undefined libc references stay undefined at link time and resolve at load
    # time from libc.so through /boot/ld.so (ADR_0059); linking against libc.so
    # records DT_NEEDED libc.so, and linking against libcrypto.so.3 records
    # DT_NEEDED libcrypto.so.3 for libssl.so.3.
    #--------------------------------------------------------------------------
    add_custom_command(
        OUTPUT "${OPENSSL_LIBCRYPTO_SO}"
        COMMAND ${CMAKE_LINKER} -shared -soname libcrypto.so.3
                -z separate-code
                --hash-style=both
                --build-id=none
                ${MICROKERNEL_USER_SO_LINK_FLAGS}
                --whole-archive "${OPENSSL_LIBCRYPTO_PIC}" --no-whole-archive
                ${LIBC_SO_OUT}
                -o "${OPENSSL_LIBCRYPTO_SO}"
        DEPENDS "${OPENSSL_HDR_STAMP}" libcso
        COMMENT "Stage 2: linking shared libcrypto.so.3"
        VERBATIM
    )
    add_custom_command(
        OUTPUT "${OPENSSL_LIBSSL_SO}"
        COMMAND ${CMAKE_LINKER} -shared -soname libssl.so.3
                -z separate-code
                --hash-style=both
                --build-id=none
                ${MICROKERNEL_USER_SO_LINK_FLAGS}
                --whole-archive "${OPENSSL_LIBSSL_PIC}" --no-whole-archive
                "${OPENSSL_LIBCRYPTO_SO}" ${LIBC_SO_OUT}
                -o "${OPENSSL_LIBSSL_SO}"
        DEPENDS "${OPENSSL_HDR_STAMP}" "${OPENSSL_LIBCRYPTO_SO}"
        COMMENT "Stage 2: linking shared libssl.so.3"
        VERBATIM
    )
    microkernel_create_versioned_lib_symlinks(
        "${OPENSSL_BLD}" "libcrypto.so" "${MICROKERNEL_OPENSSL_VERSION}"
        _ossl_crypto_bld_links
    )
    microkernel_create_versioned_lib_symlinks(
        "${OPENSSL_BLD}" "libssl.so" "${MICROKERNEL_OPENSSL_VERSION}"
        _ossl_ssl_bld_links
    )
    add_custom_target(opensslso ALL
        DEPENDS "${OPENSSL_LIBCRYPTO_SO}" "${OPENSSL_LIBSSL_SO}"
                ${_ossl_crypto_bld_links} ${_ossl_ssl_bld_links}
    )
    set(_ossl_sys_crypto
        "${SYSROOT_DIR}/usr/lib/libcrypto.so.${MICROKERNEL_OPENSSL_VERSION}"
    )
    set(_ossl_sys_ssl
        "${SYSROOT_DIR}/usr/lib/libssl.so.${MICROKERNEL_OPENSSL_VERSION}"
    )
    add_custom_command(
        OUTPUT "${_ossl_sys_crypto}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${SYSROOT_DIR}/usr/lib"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${OPENSSL_LIBCRYPTO_SO}" "${_ossl_sys_crypto}"
        DEPENDS "${OPENSSL_LIBCRYPTO_SO}"
        COMMENT
            "Stage 2: installing libcrypto.so.${MICROKERNEL_OPENSSL_VERSION}"
        VERBATIM
    )
    add_custom_command(
        OUTPUT "${_ossl_sys_ssl}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${SYSROOT_DIR}/usr/lib"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${OPENSSL_LIBSSL_SO}" "${_ossl_sys_ssl}"
        DEPENDS "${OPENSSL_LIBSSL_SO}"
        COMMENT "Stage 2: installing libssl.so.${MICROKERNEL_OPENSSL_VERSION}"
        VERBATIM
    )
    microkernel_create_versioned_lib_symlinks(
        "${SYSROOT_DIR}/usr/lib" "libcrypto.so" "${MICROKERNEL_OPENSSL_VERSION}"
        _ossl_crypto_sys_links
    )
    microkernel_create_versioned_lib_symlinks(
        "${SYSROOT_DIR}/usr/lib" "libssl.so" "${MICROKERNEL_OPENSSL_VERSION}"
        _ossl_ssl_sys_links
    )
    add_custom_target(opensslso_install
        DEPENDS "${_ossl_sys_crypto}" "${_ossl_sys_ssl}"
                ${_ossl_crypto_sys_links} ${_ossl_ssl_sys_links}
    )
    add_dependencies(opensslso opensslso_install)
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
        "libcrypto.so.${_ossl_maj}=${OPENSSL_LIBCRYPTO_SO}")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_MODULES
        "libssl.so.${_ossl_maj}=${OPENSSL_LIBSSL_SO}")
    set_property(GLOBAL APPEND PROPERTY MICROKERNEL_BOOT_DEPS opensslso)

    add_library(crypto STATIC IMPORTED GLOBAL)
    set_target_properties(crypto PROPERTIES
        IMPORTED_LOCATION "${OPENSSL_LIBCRYPTO}"
    )
    add_dependencies(crypto openssl_sysroot c)
    target_link_libraries(crypto INTERFACE c)

    add_library(ssl STATIC IMPORTED GLOBAL)
    set_target_properties(ssl PROPERTIES
        IMPORTED_LOCATION "${OPENSSL_LIBSSL}"
    )
    add_dependencies(ssl openssl_sysroot crypto c)
    target_link_libraries(ssl INTERFACE crypto c)
endif()
