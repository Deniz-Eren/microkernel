##
# @file     CMakeLists.txt
# @brief    Stage 2 freestanding Ring 3 dynamic linker (ld.so and ldd)
#
# @copyright
# Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
# SPDX-License-Identifier: MIT
#

add_library(ldso_obj OBJECT ${CMAKE_CURRENT_SOURCE_DIR}/ldso.c)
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
