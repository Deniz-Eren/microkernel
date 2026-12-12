##
# @file     CMakeLists.txt
# @brief    Install rules and CPack Debian SDK packaging for microkernel-dev
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

# need:: COMP_LIBC_0042

set(MICROKERNEL_SDK_PREFIX "lib/microkernel/${MICROKERNEL_ARCH}")
set(MICROKERNEL_SDK_SYSROOT "${MICROKERNEL_SDK_PREFIX}/sysroot")
set(MICROKERNEL_SDK_INCDIR "${MICROKERNEL_SDK_SYSROOT}/usr/include")
set(MICROKERNEL_SDK_LIBDIR "${MICROKERNEL_SDK_SYSROOT}/usr/lib")
set(MICROKERNEL_SDK_CMAKEDIR "${MICROKERNEL_SDK_PREFIX}/cmake/Microkernel")
set(MICROKERNEL_SDK_DOCDIR "share/doc/microkernel-dev-${MICROKERNEL_ARCH}")
set(MICROKERNEL_SDK_PKGCONFIGDIR "share/pkgconfig")

set(MICROKERNEL_SDK_ARCH_CFLAGS_LIST "")
set(MICROKERNEL_SDK_ARCH_CFLAGS_SH "")
set(MICROKERNEL_SDK_ARCH_CFLAGS_PC "")
foreach(_f IN LISTS MICROKERNEL_USER_ARCH_CFLAGS)
    string(REPLACE "\"" "\\\"" _f_cmake "${_f}")
    string(APPEND MICROKERNEL_SDK_ARCH_CFLAGS_LIST "    \"${_f_cmake}\"\n")
    string(APPEND MICROKERNEL_SDK_ARCH_CFLAGS_SH " '${_f}'")
    if(NOT _f MATCHES "^-DMICROKERNEL_ARCH=")
        string(APPEND MICROKERNEL_SDK_ARCH_CFLAGS_PC " ${_f}")
    endif()
endforeach()
string(STRIP "${MICROKERNEL_SDK_ARCH_CFLAGS_SH}" MICROKERNEL_SDK_ARCH_CFLAGS_SH)
string(STRIP "${MICROKERNEL_SDK_ARCH_CFLAGS_PC}" MICROKERNEL_SDK_ARCH_CFLAGS_PC)

if(MICROKERNEL_ARCH STREQUAL "arm64")
    set(MICROKERNEL_SDK_PROCESSOR "aarch64")
else()
    set(MICROKERNEL_SDK_PROCESSOR "x86_64")
endif()

if(MICROKERNEL_USER_MAX_PAGE_SIZE)
    set(MICROKERNEL_SDK_PAGE_SIZE_FLAG
        "-zmax-page-size=${MICROKERNEL_USER_MAX_PAGE_SIZE}"
    )
else()
    set(MICROKERNEL_SDK_PAGE_SIZE_FLAG "")
endif()

if(MICROKERNEL_USER_LINK_BUILTINS AND MICROKERNEL_BUILTINS_LIB)
    get_filename_component(MICROKERNEL_SDK_BUILTINS_NAME
        "${MICROKERNEL_BUILTINS_LIB}" NAME
    )
    set(MICROKERNEL_SDK_PC_BUILTINS
        " \${libdir}/${MICROKERNEL_SDK_BUILTINS_NAME}"
    )
    set(_bpath "usr/${MICROKERNEL_SDK_LIBDIR}/${MICROKERNEL_SDK_BUILTINS_NAME}")
    set(MICROKERNEL_SDK_BUILTINS_COPYRIGHT
        "\nFiles: ${_bpath}\n"
    )
    string(APPEND MICROKERNEL_SDK_BUILTINS_COPYRIGHT
        "Copyright: The LLVM Project Authors\n"
        "License: Apache-2.0 WITH LLVM-exception\n"
        " Licensed under the Apache License v2.0 with LLVM Exceptions.\n"
        " See https://llvm.org/LICENSE.txt for license information.\n"
    )
else()
    set(MICROKERNEL_SDK_BUILTINS_NAME "")
    set(MICROKERNEL_SDK_PC_BUILTINS "")
    set(MICROKERNEL_SDK_BUILTINS_COPYRIGHT "")
endif()

set(SDK_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}")
file(MAKE_DIRECTORY "${SDK_GEN_DIR}")

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/MicrokernelToolchain.cmake.in"
    "${SDK_GEN_DIR}/MicrokernelToolchain.cmake"
    @ONLY
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/MicrokernelConfig.cmake.in"
    "${SDK_GEN_DIR}/MicrokernelConfig.cmake"
    @ONLY
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/MicrokernelConfigVersion.cmake.in"
    "${SDK_GEN_DIR}/MicrokernelConfigVersion.cmake"
    @ONLY
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/microkernel-cc.in"
    "${SDK_GEN_DIR}/microkernel-${MICROKERNEL_ARCH}-cc"
    @ONLY
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/microkernel.pc.in"
    "${SDK_GEN_DIR}/microkernel-${MICROKERNEL_ARCH}.pc"
    @ONLY
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/copyright.in"
    "${SDK_GEN_DIR}/copyright"
    @ONLY
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/copyright-ports.in"
    "${SDK_GEN_DIR}/copyright-ports"
    @ONLY
)

#------------------------------------------------------------------------------
# Core SDK component (microkernel-dev-<arch>): UAPI + libc headers, versioned
# libc.a/libc.so + symlinks, crt0.o, linker scripts, arm64 builtins, CMake
# toolchain/config, compiler wrapper, pkg-config, example server, and manual.
#------------------------------------------------------------------------------
install(
    DIRECTORY "${CMAKE_SOURCE_DIR}/include/sys"
    DESTINATION "${MICROKERNEL_SDK_INCDIR}"
    COMPONENT dev
    FILES_MATCHING PATTERN "*.h"
)
install(
    DIRECTORY "${CMAKE_SOURCE_DIR}/include/arch/${MICROKERNEL_ARCH}/sys"
    DESTINATION "${MICROKERNEL_SDK_INCDIR}"
    COMPONENT dev
    FILES_MATCHING PATTERN "*.h"
)
install(
    DIRECTORY "${CMAKE_SOURCE_DIR}/libc/include/"
    DESTINATION "${MICROKERNEL_SDK_INCDIR}"
    COMPONENT dev
    FILES_MATCHING PATTERN "*.h"
)
install(
    DIRECTORY "${CMAKE_SOURCE_DIR}/libc/arch/${MICROKERNEL_ARCH}/include/"
    DESTINATION "${MICROKERNEL_SDK_INCDIR}"
    COMPONENT dev
    FILES_MATCHING PATTERN "*.h"
)

set(_pmaj "${PROJECT_VERSION_MAJOR}")
set(_pmin "${PROJECT_VERSION_MINOR}")
set(_sdk_libc_a_full "${SYSROOT_DIR}/usr/lib/libc.a.${PROJECT_VERSION}")
set(_sdk_libc_a_min "${SYSROOT_DIR}/usr/lib/libc.a.${_pmaj}.${_pmin}")
set(_sdk_libc_a_maj "${SYSROOT_DIR}/usr/lib/libc.a.${_pmaj}")
set(_sdk_libc_so_full "${SYSROOT_DIR}/usr/lib/libc.so.${PROJECT_VERSION}")
set(_sdk_libc_so_min "${SYSROOT_DIR}/usr/lib/libc.so.${_pmaj}.${_pmin}")
set(_sdk_libc_so_maj "${SYSROOT_DIR}/usr/lib/libc.so.${_pmaj}")

install(
    FILES
        "${SYSROOT_DIR}/usr/lib/crt0.o"
        "${_sdk_libc_a_full}"
        "${_sdk_libc_a_min}"
        "${_sdk_libc_a_maj}"
        "${SYSROOT_DIR}/usr/lib/libc.a"
        "${_sdk_libc_so_full}"
        "${_sdk_libc_so_min}"
        "${_sdk_libc_so_maj}"
        "${SYSROOT_DIR}/usr/lib/libc.so"
        "${MICROKERNEL_USER_LINKER_SCRIPT}"
        "${MICROKERNEL_USER_DYN_LINKER_SCRIPT}"
    DESTINATION "${MICROKERNEL_SDK_LIBDIR}"
    COMPONENT dev
)

if(MICROKERNEL_USER_LINK_BUILTINS AND MICROKERNEL_BUILTINS_LIB)
    install(
        FILES "${MICROKERNEL_BUILTINS_LIB}"
        DESTINATION "${MICROKERNEL_SDK_LIBDIR}"
        COMPONENT dev
    )
endif()

install(
    FILES
        "${SDK_GEN_DIR}/MicrokernelToolchain.cmake"
        "${SDK_GEN_DIR}/MicrokernelConfig.cmake"
        "${SDK_GEN_DIR}/MicrokernelConfigVersion.cmake"
    DESTINATION "${MICROKERNEL_SDK_CMAKEDIR}"
    COMPONENT dev
)

install(
    PROGRAMS "${SDK_GEN_DIR}/microkernel-${MICROKERNEL_ARCH}-cc"
    DESTINATION "bin"
    COMPONENT dev
)

install(
    FILES "${SDK_GEN_DIR}/microkernel-${MICROKERNEL_ARCH}.pc"
    DESTINATION "${MICROKERNEL_SDK_PKGCONFIGDIR}"
    COMPONENT dev
)

install(
    FILES "${SDK_GEN_DIR}/copyright"
    DESTINATION "${MICROKERNEL_SDK_DOCDIR}"
    COMPONENT dev
)

install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/examples"
    DESTINATION "${MICROKERNEL_SDK_DOCDIR}"
    COMPONENT dev
)

install(
    DIRECTORY "${CMAKE_SOURCE_DIR}/docs/manual"
    DESTINATION "${MICROKERNEL_SDK_DOCDIR}"
    COMPONENT dev
)

install(
    DIRECTORY "${CMAKE_SOURCE_DIR}/build/docs/manual-html/"
    DESTINATION "${MICROKERNEL_SDK_DOCDIR}/manual-html"
    COMPONENT dev
    OPTIONAL
)

#------------------------------------------------------------------------------
# Optional ports SDK component (microkernel-ports-dev-<arch>): zlib and OpenSSL
#------------------------------------------------------------------------------
set(_sdk_components dev)

if(MICROKERNEL_BUILD_ZLIB OR MICROKERNEL_BUILD_OPENSSL)
    list(APPEND _sdk_components ports)
    install(
        FILES "${SDK_GEN_DIR}/copyright-ports"
        DESTINATION "share/doc/microkernel-ports-dev-${MICROKERNEL_ARCH}"
        RENAME "copyright"
        COMPONENT ports
    )
endif()

if(MICROKERNEL_BUILD_ZLIB)
    string(REPLACE "." ";" _zv "${MICROKERNEL_ZLIB_VERSION}")
    list(GET _zv 0 _zmaj)
    list(GET _zv 1 _zmin)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/microkernel-zlib.pc.in"
        "${SDK_GEN_DIR}/microkernel-${MICROKERNEL_ARCH}-zlib.pc"
        @ONLY
    )
    install(
        FILES
            "${ZLIB_SRC}/zlib.h"
            "${ZLIB_GEN}/zconf.h"
        DESTINATION "${MICROKERNEL_SDK_INCDIR}"
        COMPONENT ports
    )
    install(
        FILES
            "${SYSROOT_DIR}/usr/lib/libz.a.${MICROKERNEL_ZLIB_VERSION}"
            "${SYSROOT_DIR}/usr/lib/libz.a.${_zmaj}.${_zmin}"
            "${SYSROOT_DIR}/usr/lib/libz.a.${_zmaj}"
            "${SYSROOT_DIR}/usr/lib/libz.a"
            "${SYSROOT_DIR}/usr/lib/libz.so.${MICROKERNEL_ZLIB_VERSION}"
            "${SYSROOT_DIR}/usr/lib/libz.so.${_zmaj}.${_zmin}"
            "${SYSROOT_DIR}/usr/lib/libz.so.${_zmaj}"
            "${SYSROOT_DIR}/usr/lib/libz.so"
        DESTINATION "${MICROKERNEL_SDK_LIBDIR}"
        COMPONENT ports
    )
    install(
        FILES "${SDK_GEN_DIR}/microkernel-${MICROKERNEL_ARCH}-zlib.pc"
        DESTINATION "${MICROKERNEL_SDK_PKGCONFIGDIR}"
        COMPONENT ports
    )
endif()

if(MICROKERNEL_BUILD_OPENSSL)
    string(REPLACE "." ";" _ov "${MICROKERNEL_OPENSSL_VERSION}")
    list(GET _ov 0 _omaj)
    list(GET _ov 1 _omin)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/microkernel-openssl.pc.in"
        "${SDK_GEN_DIR}/microkernel-${MICROKERNEL_ARCH}-openssl.pc"
        @ONLY
    )
    install(
        DIRECTORY "${SYSROOT_DIR}/usr/include/openssl"
        DESTINATION "${MICROKERNEL_SDK_INCDIR}"
        COMPONENT ports
        FILES_MATCHING PATTERN "*.h"
    )
    install(
        FILES
            "${SYSROOT_DIR}/usr/lib/libcrypto.a.${MICROKERNEL_OPENSSL_VERSION}"
            "${SYSROOT_DIR}/usr/lib/libcrypto.a.${_omaj}.${_omin}"
            "${SYSROOT_DIR}/usr/lib/libcrypto.a.${_omaj}"
            "${SYSROOT_DIR}/usr/lib/libcrypto.a"
            "${SYSROOT_DIR}/usr/lib/libcrypto.so.${MICROKERNEL_OPENSSL_VERSION}"
            "${SYSROOT_DIR}/usr/lib/libcrypto.so.${_omaj}.${_omin}"
            "${SYSROOT_DIR}/usr/lib/libcrypto.so.${_omaj}"
            "${SYSROOT_DIR}/usr/lib/libcrypto.so"
            "${SYSROOT_DIR}/usr/lib/libssl.a.${MICROKERNEL_OPENSSL_VERSION}"
            "${SYSROOT_DIR}/usr/lib/libssl.a.${_omaj}.${_omin}"
            "${SYSROOT_DIR}/usr/lib/libssl.a.${_omaj}"
            "${SYSROOT_DIR}/usr/lib/libssl.a"
            "${SYSROOT_DIR}/usr/lib/libssl.so.${MICROKERNEL_OPENSSL_VERSION}"
            "${SYSROOT_DIR}/usr/lib/libssl.so.${_omaj}.${_omin}"
            "${SYSROOT_DIR}/usr/lib/libssl.so.${_omaj}"
            "${SYSROOT_DIR}/usr/lib/libssl.so"
        DESTINATION "${MICROKERNEL_SDK_LIBDIR}"
        COMPONENT ports
    )
    install(
        FILES "${SDK_GEN_DIR}/microkernel-${MICROKERNEL_ARCH}-openssl.pc"
        DESTINATION "${MICROKERNEL_SDK_PKGCONFIGDIR}"
        COMPONENT ports
    )
endif()

#------------------------------------------------------------------------------
# CPack Debian (.deb) configuration: Architecture: all per-target packages
#------------------------------------------------------------------------------
set(CPACK_GENERATOR "DEB" PARENT_SCOPE)
set(CPACK_PACKAGE_NAME "microkernel" PARENT_SCOPE)
set(CPACK_PACKAGE_VENDOR "microkernel" PARENT_SCOPE)
set(CPACK_PACKAGE_VERSION_MAJOR "${PROJECT_VERSION_MAJOR}" PARENT_SCOPE)
set(CPACK_PACKAGE_VERSION_MINOR "${PROJECT_VERSION_MINOR}" PARENT_SCOPE)
set(CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION_PATCH}" PARENT_SCOPE)
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}" PARENT_SCOPE)
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr" PARENT_SCOPE)
set(CPACK_DEB_COMPONENT_INSTALL ON PARENT_SCOPE)
set(CPACK_COMPONENTS_ALL ${_sdk_components} PARENT_SCOPE)
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "all" PARENT_SCOPE)
set(CPACK_DEBIAN_FILE_NAME "DEB-DEFAULT" PARENT_SCOPE)
set(CPACK_DEBIAN_PACKAGE_MAINTAINER
    "Deniz Eren <deniz.eren@outlook.com>" PARENT_SCOPE
)
set(CPACK_DEBIAN_PACKAGE_SECTION "devel" PARENT_SCOPE)
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional" PARENT_SCOPE)

set(CPACK_DEBIAN_DEV_PACKAGE_NAME
    "microkernel-dev-${MICROKERNEL_ARCH}" PARENT_SCOPE
)
set(CPACK_DEBIAN_DEV_DESCRIPTION
    "Microkernel Ring 3 SDK (${MICROKERNEL_ARCH})
Standalone headers, libc, linker scripts, CMake toolchain, compiler wrapper,
example Ring 3 IPC server, and user manual for building out-of-tree Ring 3
servers and user-space programs targeting microkernel (${MICROKERNEL_ARCH})."
    PARENT_SCOPE
)
set(CPACK_DEBIAN_DEV_PACKAGE_DEPENDS "clang, lld, llvm" PARENT_SCOPE)
set(CPACK_DEBIAN_DEV_PACKAGE_RECOMMENDS
    "cmake, ninja-build, pkg-config" PARENT_SCOPE
)

set(CPACK_DEBIAN_PORTS_PACKAGE_NAME
    "microkernel-ports-dev-${MICROKERNEL_ARCH}" PARENT_SCOPE
)
set(CPACK_DEBIAN_PORTS_DESCRIPTION
    "Microkernel Ring 3 sysroot port libraries (${MICROKERNEL_ARCH})
Cross-compiled zlib and OpenSSL headers, versioned static and shared libraries,
and pkg-config files for microkernel (${MICROKERNEL_ARCH}) Ring 3 programs."
    PARENT_SCOPE
)
set(CPACK_DEBIAN_PORTS_PACKAGE_DEPENDS
    "microkernel-dev-${MICROKERNEL_ARCH} (= ${PROJECT_VERSION})" PARENT_SCOPE
)
